#include "video_player.h"
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

struct VP {
    AVFormatContext *fmt;
    AVCodecContext *dec;
    struct SwsContext *sws;
    int vs;
    AVFrame *f;        // decoded frame
    AVFrame *rgba;     // converted frame
    AVFrame *nv12;     // converted NV12
    AVPacket *pkt;
    uint8_t *buf;
    int stride;
    volatile sig_atomic_t *external_stop;
};

// Simple allocation helper that aborts on failure
static void *xmalloc(size_t n) { 
    void *p = malloc(n); 
    if (!p) abort(); 
    return p; 
}

// Add a function to prime the decoder with packets but not extract frames
static void prime_decoder(struct VP *vp) {
    if (!vp || !vp->fmt || !vp->dec) return;
    
    fprintf(stderr, "[DEBUG] Priming decoder with initial packets\n");
    
    // Send up to 10 packets to prime the decoder
    int packets_sent = 0;
    const int MAX_PRIME_PACKETS = 10;
    
    while (packets_sent < MAX_PRIME_PACKETS) {
        int ret = av_read_frame(vp->fmt, vp->pkt);
        if (ret < 0) break;  // End of file or error
        
        if (vp->pkt->stream_index == vp->vs) {
            ret = avcodec_send_packet(vp->dec, vp->pkt);
            fprintf(stderr, "[DEBUG] Prime packet %d, send result: %d\n", packets_sent, ret);
            packets_sent++;
        }
        
        av_packet_unref(vp->pkt);
    }
    
    // Seek back to start
    fprintf(stderr, "[DEBUG] Seeking back to start after priming\n");
    av_seek_frame(vp->fmt, vp->vs, 0, AVSEEK_FLAG_BACKWARD);
    avcodec_flush_buffers(vp->dec);
}

static int io_interrupt_cb(void *opaque) {
    struct VP *vp = (struct VP*)opaque;
    static int call_count = 0;
    static int last_time = 0;
    int now = (int)time(NULL);
    
    // Print debug every 1 sec to show we're alive during blocking I/O
    if (now != last_time) {
        fprintf(stderr, "[DEBUG] FFmpeg interrupt check %d (stop=%d)\n", 
                ++call_count, (vp && vp->external_stop && *vp->external_stop) ? 1 : 0);
        last_time = now;
    }
    
    // Return 1 to interrupt if stop flag is set OR we've been waiting too long (5 sec timeout)
    if (vp && vp->external_stop && *vp->external_stop) {
        fprintf(stderr, "[DEBUG] Interrupting FFmpeg due to stop flag\n");
        return 1;
    }
    
    // Hard timeout if we've been checking for 5+ seconds
    static int first_check_time = 0;
    if (first_check_time == 0) first_check_time = now;
    if (now - first_check_time > 5) {
        fprintf(stderr, "[DEBUG] Interrupting FFmpeg after 5 sec timeout\n");
        return 1;
    }
    
    return 0;
}

bool video_open(video_player_t *vp_, const char *path) {
    if (!vp_ || !path) return false;
    struct VP *vp = (struct VP*)xmalloc(sizeof *vp); memset(vp,0,sizeof *vp);
    memset(vp_,0,sizeof *vp_);
    
    fprintf(stderr, "[DEBUG] Opening video file: %s\n", path);
    int ret = avformat_open_input(&vp->fmt, path, NULL, NULL);
    if (ret < 0) {
        char errbuf[128];
        av_strerror(ret, errbuf, sizeof(errbuf));
        fprintf(stderr, "[DEBUG] avformat_open_input failed: %s\n", errbuf);
        free(vp);
        return false;
    }
    
    // Set interrupt callback for blocking demux I/O
    if (vp->fmt) {
        vp->fmt->interrupt_callback.callback = io_interrupt_cb;
        vp->fmt->interrupt_callback.opaque = vp;
    }
    
    ret = avformat_find_stream_info(vp->fmt, NULL);
    if (ret < 0) {
        char errbuf[128];
        av_strerror(ret, errbuf, sizeof(errbuf));
        fprintf(stderr, "[DEBUG] avformat_find_stream_info failed: %s\n", errbuf);
        avformat_close_input(&vp->fmt);
        free(vp);
        return false;
    }
    
    int vs = av_find_best_stream(vp->fmt, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    if (vs < 0) {
        fprintf(stderr, "[DEBUG] av_find_best_stream failed to find video stream\n");
        avformat_close_input(&vp->fmt);
        free(vp);
        return false;
    }
    vp->vs = vs;
    
    AVStream *st = vp->fmt->streams[vs];
    fprintf(stderr, "[DEBUG] Found video stream: index=%d, codec=%d, resolution=%dx%d\n", 
            vs, st->codecpar->codec_id, st->codecpar->width, st->codecpar->height);
    
    const AVCodec *codec = avcodec_find_decoder(st->codecpar->codec_id);
    if (!codec) {
        fprintf(stderr, "[DEBUG] avcodec_find_decoder failed\n");
        avformat_close_input(&vp->fmt);
        free(vp);
        return false;
    }
    
    fprintf(stderr, "[DEBUG] Using decoder: %s\n", codec->name);
    vp->dec = avcodec_alloc_context3(codec);
    if (!vp->dec) {
        fprintf(stderr, "[DEBUG] avcodec_alloc_context3 failed\n");
        avformat_close_input(&vp->fmt);
        free(vp);
        return false;
    }
    
    ret = avcodec_parameters_to_context(vp->dec, st->codecpar);
    if (ret < 0) {
        char errbuf[128];
        av_strerror(ret, errbuf, sizeof(errbuf));
        fprintf(stderr, "[DEBUG] avcodec_parameters_to_context failed: %s\n", errbuf);
        avcodec_free_context(&vp->dec);
        avformat_close_input(&vp->fmt);
        free(vp);
        return false;
    }
    // Try hardware-accelerated V4L2 M2M when available (RPi4)
    const AVCodec *v4l2 = avcodec_find_decoder_by_name("h264_v4l2m2m");
    if (v4l2 && st->codecpar->codec_id == AV_CODEC_ID_H264) {
        fprintf(stderr, "[DEBUG] Found h264_v4l2m2m hardware decoder, but will use software decoder for reliability\n");
        // Uncomment below to use hardware acceleration when working
        /*
        avcodec_free_context(&vp->dec);
        vp->dec = avcodec_alloc_context3(v4l2);
        if (!vp->dec) {
            fprintf(stderr, "[DEBUG] Failed to allocate v4l2m2m context\n");
            avformat_close_input(&vp->fmt);
            free(vp);
            return false;
        }
        ret = avcodec_parameters_to_context(vp->dec, st->codecpar);
        if (ret < 0) {
            char errbuf[128];
            av_strerror(ret, errbuf, sizeof(errbuf));
            fprintf(stderr, "[DEBUG] avcodec_parameters_to_context for v4l2m2m failed: %s\n", errbuf);
            avcodec_free_context(&vp->dec);
            avformat_close_input(&vp->fmt);
            free(vp);
            return false;
        }
        */
    }
    
    ret = avcodec_open2(vp->dec, vp->dec->codec, NULL);
    if (ret < 0) {
        char errbuf[128];
        av_strerror(ret, errbuf, sizeof(errbuf));
        fprintf(stderr, "[DEBUG] avcodec_open2 failed: %s\n", errbuf);
        avcodec_free_context(&vp->dec);
        avformat_close_input(&vp->fmt);
        free(vp);
        return false;
    }
    
    fprintf(stderr, "[DEBUG] Decoder opened successfully: %s, pix_fmt=%d\n", 
            vp->dec->codec->name, vp->dec->pix_fmt);
    
    vp->f = av_frame_alloc();
    vp->rgba = av_frame_alloc();
    vp->nv12 = av_frame_alloc();
    vp->pkt = av_packet_alloc();
    vp_->width = vp->dec->width; vp_->height = vp->dec->height;
    vp_->fmt = vp; vp_->dec = vp->dec; vp_->video_stream = vs; vp_->sws = NULL;
    // Delay swscale creation until needed for a specific output format.
    vp->sws = NULL;
    vp->buf = NULL;
    vp->stride = 0;
    vp->external_stop = NULL;
    
    fprintf(stderr, "[DEBUG] Video file opened: %dx%d\n", vp_->width, vp_->height);
    
    // Prime the decoder with initial packets to help hardware decoders like v4l2m2m
    prime_decoder(vp);
    
    return true;
}

bool video_read_frame_rgba(video_player_t *vp_, uint8_t **out_rgba, int *out_stride) {
    if (!vp_) return false;
    struct VP *vp = (struct VP*)vp_->fmt;
    
    static int frame_count = 0;
    fprintf(stderr, "[DEBUG] Trying to read frame #%d (RGBA)\n", ++frame_count);
    
    // Try to drain any pending frames first
    int r = avcodec_receive_frame(vp->dec, vp->f);
    if (r == 0) {
        fprintf(stderr, "[DEBUG] Got cached frame from decoder (format=%d)\n", vp->f->format);
        goto convert_frame;
    }
    
    // Process packets until we get a frame
    while (av_read_frame(vp->fmt, vp->pkt) >= 0) {
        if (vp->pkt->stream_index == vp->vs) {
            int send_ret = avcodec_send_packet(vp->dec, vp->pkt);
            fprintf(stderr, "[DEBUG] avcodec_send_packet result: %d\n", send_ret);
            
            if (send_ret == 0) {
                r = avcodec_receive_frame(vp->dec, vp->f);
                fprintf(stderr, "[DEBUG] avcodec_receive_frame result: %d, format: %d\n", r, vp->f->format);
                
                if (r == 0) {
                    // Successfully got a frame
                    av_packet_unref(vp->pkt);
                    goto convert_frame;
                } else if (r == AVERROR(EAGAIN)) {
                    // Need more packets, continue loop
                    av_packet_unref(vp->pkt);
                    continue;
                } else {
                    // Actual error
                    char errbuf[128];
                    av_strerror(r, errbuf, sizeof(errbuf));
                    fprintf(stderr, "[DEBUG] avcodec_receive_frame error: %s\n", errbuf);
                    av_packet_unref(vp->pkt);
                    return false;
                }
            }
        }
        av_packet_unref(vp->pkt);
    }
    
    // End of stream, try to flush decoder
    fprintf(stderr, "[DEBUG] End of stream, flushing decoder\n");
    avcodec_send_packet(vp->dec, NULL);
    r = avcodec_receive_frame(vp->dec, vp->f);
    if (r != 0) {
        return false;
    }
    
convert_frame:
    // Now we have a valid frame in vp->f, convert it to RGBA
    if (!vp->sws) {
        fprintf(stderr, "[DEBUG] Creating swscale context for format %d to RGBA\n", vp->f->format);
        vp->sws = sws_getContext(vp->dec->width, vp->dec->height, vp->f->format,
                                  vp->dec->width, vp->dec->height, AV_PIX_FMT_RGBA,
                                  SWS_BILINEAR, NULL, NULL, NULL);
        if (!vp->sws) {
            fprintf(stderr, "[DEBUG] Failed to create swscale context\n");
            return false;
        }
        
        int numBytes = av_image_get_buffer_size(AV_PIX_FMT_RGBA, vp->dec->width, vp->dec->height, 1);
        vp->buf = (uint8_t*)av_malloc(numBytes);
        av_image_fill_arrays(vp->rgba->data, vp->rgba->linesize, vp->buf, AV_PIX_FMT_RGBA,
                             vp->dec->width, vp->dec->height, 1);
        vp->stride = vp->rgba->linesize[0];
    }
    
    fprintf(stderr, "[DEBUG] Converting frame to RGBA\n");
    sws_scale(vp->sws, (const uint8_t* const*)vp->f->data, vp->f->linesize,
              0, vp->dec->height, vp->rgba->data, vp->rgba->linesize);
    *out_rgba = vp->rgba->data[0];
    *out_stride = vp->stride;
    fprintf(stderr, "[DEBUG] RGBA frame ready: %p, stride=%d\n", *out_rgba, *out_stride);
    return true;
}

void video_set_external_stop(video_player_t *vp_, volatile sig_atomic_t *stop_flag) {
    if (!vp_) return;
    struct VP *vp = (struct VP*)vp_->fmt;
    if (!vp) return;
    vp->external_stop = stop_flag;
    if (vp->fmt) {
        vp->fmt->interrupt_callback.callback = io_interrupt_cb;
        vp->fmt->interrupt_callback.opaque = vp;
    }
}

void video_close(video_player_t *vp_) {
    if (!vp_) return;
    struct VP *vp = (struct VP*)vp_->fmt;
    if (!vp) return;
    avcodec_flush_buffers(vp->dec);
    avcodec_free_context(&vp->dec);
    if (vp->sws) sws_freeContext(vp->sws);
    if (vp->rgba) av_frame_free(&vp->rgba);
    if (vp->nv12) av_frame_free(&vp->nv12);
    if (vp->f) av_frame_free(&vp->f);
    if (vp->pkt) av_packet_free(&vp->pkt);
    if (vp->buf) av_free(vp->buf);
    if (vp->fmt) avformat_close_input(&vp->fmt);
    free(vp);
    memset(vp_, 0, sizeof *vp_);
}

bool video_read_frame_nv12(video_player_t *vp_,
                           const uint8_t **out_y, int *out_y_stride,
                           const uint8_t **out_uv, int *out_uv_stride) {
    if (!vp_) return false;
    struct VP *vp = (struct VP*)vp_->fmt;
    
    static int frame_count = 0;
    fprintf(stderr, "[DEBUG] Trying to read frame #%d (NV12)\n", ++frame_count);
    
    // Try to drain any pending frames first
    int r = avcodec_receive_frame(vp->dec, vp->f);
    if (r == 0) {
        fprintf(stderr, "[DEBUG] Got cached frame from decoder (format=%d)\n", vp->f->format);
        goto check_format;
    }
    
    // Process packets until we get a frame
    while (av_read_frame(vp->fmt, vp->pkt) >= 0) {
        if (vp->pkt->stream_index == vp->vs) {
            int send_ret = avcodec_send_packet(vp->dec, vp->pkt);
            fprintf(stderr, "[DEBUG] avcodec_send_packet result: %d\n", send_ret);
            
            if (send_ret == 0) {
                r = avcodec_receive_frame(vp->dec, vp->f);
                fprintf(stderr, "[DEBUG] avcodec_receive_frame result: %d, format: %d (NV12=%d)\n", 
                        r, vp->f->format, AV_PIX_FMT_NV12);
                
                if (r == 0) {
                    // Successfully got a frame
                    av_packet_unref(vp->pkt);
                    goto check_format;
                } else if (r == AVERROR(EAGAIN)) {
                    // Need more packets, continue loop
                    av_packet_unref(vp->pkt);
                    continue;
                } else {
                    // Actual error
                    char errbuf[128];
                    av_strerror(r, errbuf, sizeof(errbuf));
                    fprintf(stderr, "[DEBUG] avcodec_receive_frame error: %s\n", errbuf);
                    av_packet_unref(vp->pkt);
                    return false;
                }
            }
        }
        av_packet_unref(vp->pkt);
    }
    
    // End of stream, try to flush decoder
    fprintf(stderr, "[DEBUG] End of stream, flushing decoder\n");
    avcodec_send_packet(vp->dec, NULL);
    r = avcodec_receive_frame(vp->dec, vp->f);
    if (r != 0) {
        return false;
    }
    
check_format:
    // Now we have a valid frame in vp->f, check if it's NV12 or convert it
    if (vp->f->format == AV_PIX_FMT_NV12) {
        *out_y = vp->f->data[0];
        *out_y_stride = vp->f->linesize[0];
        *out_uv = vp->f->data[1];
        *out_uv_stride = vp->f->linesize[1];
        fprintf(stderr, "[DEBUG] Direct NV12 frame: y=%p y_stride=%d, uv=%p uv_stride=%d\n",
                *out_y, *out_y_stride, *out_uv, *out_uv_stride);
        return true;
    } else {
        // Convert to NV12 lazily
        fprintf(stderr, "[DEBUG] Converting format %d to NV12\n", vp->f->format);
        struct SwsContext *s = sws_getContext(
            vp->dec->width, vp->dec->height, vp->f->format,
            vp->dec->width, vp->dec->height, AV_PIX_FMT_NV12,
            SWS_BILINEAR, NULL, NULL, NULL);
        if (!s) { 
            fprintf(stderr, "[DEBUG] Failed to create swscale context for NV12\n");
            return false; 
        }
        
        int num = av_image_get_buffer_size(AV_PIX_FMT_NV12, vp->dec->width, vp->dec->height, 1);
        uint8_t *buf = (uint8_t*)av_malloc(num);
        if (!buf) {
            fprintf(stderr, "[DEBUG] Failed to allocate buffer for NV12 conversion\n");
            sws_freeContext(s);
            return false;
        }
        
        av_image_fill_arrays(vp->nv12->data, vp->nv12->linesize, buf, AV_PIX_FMT_NV12,
                             vp->dec->width, vp->dec->height, 1);
        sws_scale(s, (const uint8_t* const*)vp->f->data, vp->f->linesize,
                  0, vp->dec->height, vp->nv12->data, vp->nv12->linesize);
        *out_y = vp->nv12->data[0];
        *out_y_stride = vp->nv12->linesize[0];
        *out_uv = vp->nv12->data[1];
        *out_uv_stride = vp->nv12->linesize[1];
        fprintf(stderr, "[DEBUG] Converted NV12 frame: y=%p y_stride=%d, uv=%p uv_stride=%d\n",
                *out_y, *out_y_stride, *out_uv, *out_uv_stride);
        sws_freeContext(s);
        return true;
    }
}

bool video_read_frame_yuv420(video_player_t *vp_,
                             const uint8_t **out_y, int *out_y_stride,
                             const uint8_t **out_u, int *out_u_stride,
                             const uint8_t **out_v, int *out_v_stride) {
    if (!vp_) return false;
    struct VP *vp = (struct VP*)vp_->fmt;
    
    static int frame_count = 0;
    fprintf(stderr, "[DEBUG] Trying to read frame #%d (yuv420p)\n", ++frame_count);
    
    // Try to drain any pending frames first
    int r = avcodec_receive_frame(vp->dec, vp->f);
    if (r == 0) {
        fprintf(stderr, "[DEBUG] Got cached frame from decoder (format=%d)\n", vp->f->format);
        goto check_format;
    }
    
    // Process packets until we get a frame
    while (av_read_frame(vp->fmt, vp->pkt) >= 0) {
        fprintf(stderr, "[DEBUG] Got packet for stream %d (looking for %d)\n", vp->pkt->stream_index, vp->vs);
        
        if (vp->pkt->stream_index == vp->vs) {
            int send_ret = avcodec_send_packet(vp->dec, vp->pkt);
            fprintf(stderr, "[DEBUG] avcodec_send_packet result: %d\n", send_ret);
            
            if (send_ret == 0) {
                r = avcodec_receive_frame(vp->dec, vp->f);
                fprintf(stderr, "[DEBUG] avcodec_receive_frame result: %d, format: %d (yuv420p=%d)\n", 
                        r, vp->f->format, AV_PIX_FMT_YUV420P);
                
                if (r == 0) {
                    // Successfully got a frame
                    av_packet_unref(vp->pkt);
                    goto check_format;
                } else if (r == AVERROR(EAGAIN)) {
                    // Need more packets, continue loop
                    av_packet_unref(vp->pkt);
                    continue;
                } else {
                    // Actual error
                    char errbuf[128];
                    av_strerror(r, errbuf, sizeof(errbuf));
                    fprintf(stderr, "[DEBUG] avcodec_receive_frame error: %s\n", errbuf);
                    av_packet_unref(vp->pkt);
                    return false;
                }
            }
        }
        av_packet_unref(vp->pkt);
    }
    
    // End of stream, try to flush decoder
    fprintf(stderr, "[DEBUG] End of stream, flushing decoder\n");
    avcodec_send_packet(vp->dec, NULL);
    r = avcodec_receive_frame(vp->dec, vp->f);
    if (r != 0) {
        return false;
    }
    
check_format:
    // Now we have a valid frame in vp->f, check if it's YUV420P
    if (vp->f->format == AV_PIX_FMT_YUV420P) {
        *out_y = vp->f->data[0]; *out_y_stride = vp->f->linesize[0];
        *out_u = vp->f->data[1]; *out_u_stride = vp->f->linesize[1];
        *out_v = vp->f->data[2]; *out_v_stride = vp->f->linesize[2];
        fprintf(stderr, "[DEBUG] Read YUV420P frame: y_stride=%d, u_stride=%d, v_stride=%d\n", 
                vp->f->linesize[0], vp->f->linesize[1], vp->f->linesize[2]);
        return true;
    }
    
    fprintf(stderr, "[DEBUG] Frame format is not YUV420P: %d\n", vp->f->format);
    return false;
}
