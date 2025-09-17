#ifndef VIDEO_PLAYER_H
#define VIDEO_PLAYER_H

#include <stdbool.h>
#include <stdint.h>
#include <signal.h>

typedef struct {
    int width;
    int height;
    // FFmpeg context pointers (opaque here)
    void *fmt;
    void *dec;
    void *sws;
    int video_stream;
} video_player_t;

bool video_open(video_player_t *vp, const char *path);
bool video_read_frame_rgba(video_player_t *vp, uint8_t **out_rgba, int *out_stride);
// Prefer this on RPi4 for performance: returns NV12 planes if available or converted
bool video_read_frame_nv12(video_player_t *vp,
                           const uint8_t **out_y, int *out_y_stride,
                           const uint8_t **out_uv, int *out_uv_stride);
// Fast path: returns Y, U, V planes directly if decoded as yuv420p (no conversion)
bool video_read_frame_yuv420(video_player_t *vp,
                             const uint8_t **out_y, int *out_y_stride,
                             const uint8_t **out_u, int *out_u_stride,
                             const uint8_t **out_v, int *out_v_stride);
void video_close(video_player_t *vp);

// Link an external stop flag so the decoder can abort blocking I/O
// Pass the address of a volatile sig_atomic_t that becomes non-zero when stopping
void video_set_external_stop(video_player_t *vp, volatile sig_atomic_t *stop_flag);

#endif // VIDEO_PLAYER_H
