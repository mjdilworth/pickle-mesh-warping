#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <signal.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengles2.h>
#include "../render/renderer.h"
#include "../video/video_player.h"

// Global stop flag set by signal handlers
static volatile sig_atomic_t g_stop = 0;
static void handle_signal(int sig) {
    fprintf(stderr, "\n[DEBUG] Signal %d caught, setting stop flag\n", sig);
    g_stop = 1;
    // Force a harder quit for SIGINT after first try
    static int sigint_count = 0;
    if (sig == SIGINT && ++sigint_count >= 2) {
        fprintf(stderr, "[DEBUG] Multiple SIGINT, forcing exit\n");
        exit(1);
    }
}

// Timer callback to check stop flag periodically and push a quit event
static Uint32 quit_check_timer(Uint32 interval, void *param) {
    (void)param;
    if (g_stop) {
        fprintf(stderr, "[DEBUG] Timer detected g_stop, pushing SDL_QUIT\n");
        SDL_Event quitEvent;
        quitEvent.type = SDL_QUIT;
        SDL_PushEvent(&quitEvent);
    }
    return interval; // keep calling
}

// Fill renderer's 4x4 mesh from four corner pins using bilinear interpolation
static void fill_mesh_from_corners(renderer_t *r, float c[4][2]) {
    float (*mp)[2] = r->mesh_points;
    for (int j=0;j<4;++j){
        float v=(float)j/3.f;
        for (int i=0;i<4;++i){
            float u=(float)i/3.f;
            float w00=(1-u)*(1-v), w10=u*(1-v), w11=u*v, w01=(1-u)*v;
            mp[j*4+i][0]=w00*c[0][0]+w10*c[1][0]+w11*c[2][0]+w01*c[3][0];
            mp[j*4+i][1]=w00*c[0][1]+w10*c[1][1]+w11*c[2][1]+w01*c[3][1];
        }
    }
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <video-file>\n", argv[0]);
        return 1;
    }

    // Setup signal handlers so Ctrl+C / SIGTERM exits cleanly
    struct sigaction sa; sa.sa_handler = handle_signal; sigemptyset(&sa.sa_mask); sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    SDL_SetHint("SDL_VIDEODRIVER", "KMSDRM");
    SDL_SetHint("SDL_RENDER_VSYNC", "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    
    fprintf(stderr, "[DEBUG] SDL initialized with videodriver: %s\n", SDL_GetCurrentVideoDriver());
    
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);

    // On RPi4, SDL with KMSDRM will create a fullscreen window without X.
    SDL_Window *win = SDL_CreateWindow("Pickle Mesh Warping", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                      1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP);
    if (!win) { fprintf(stderr, "CreateWindow failed: %s\n", SDL_GetError()); return 1; }
    
    fprintf(stderr, "[DEBUG] Window created\n");
    
    SDL_GLContext gl = SDL_GL_CreateContext(win);
    if (!gl) { fprintf(stderr, "CreateContext failed: %s\n", SDL_GetError()); return 1; }
    
    fprintf(stderr, "[DEBUG] GL context created\n");
    
    SDL_GL_SetSwapInterval(1); // vsync

    video_player_t vp; 
    if (!video_open(&vp, argv[1])) { 
        fprintf(stderr, "failed to open video: %s\n", argv[1]); 
        return 1; 
    }
    fprintf(stderr, "[DEBUG] Video opened successfully: %dx%d\n", vp.width, vp.height);
    
    // Ensure decoder can abort blocking I/O when stopping
    video_set_external_stop(&vp, &g_stop);
    
    renderer_t rnd; 
    if (!renderer_init(&rnd, vp.width, vp.height)) { 
        fprintf(stderr, "renderer init failed\n"); 
        return 1; 
    }
    fprintf(stderr, "[DEBUG] Renderer initialized\n");

    bool running = true; SDL_Event e;
    // Simple corner control: select corner 0..3 and nudge with arrow keys
    int active_corner = 0; float corners[4][2] = {
        {0.f,0.f},{1.f,0.f},{1.f,1.f},{0.f,1.f}
    };
    fill_mesh_from_corners(&rnd, corners);
    fprintf(stderr, "Controls: 1-4 select corner, arrows to move, Esc/Q to quit.\n");
    
    // Create a timer to periodically check if we should quit
    Uint32 timer_id = SDL_AddTimer(500, quit_check_timer, NULL);
    
    uint8_t *rgba = NULL; int stride = 0;
    const uint8_t *y = NULL, *uv = NULL; int y_stride = 0, uv_stride = 0;
    const uint8_t *u = NULL, *v = NULL; int u_stride = 0, v_stride = 0;
    while (running && !g_stop) {
        // Handle events at a higher priority - break loop first, decode later
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                fprintf(stderr, "[DEBUG] SDL_QUIT event received\n");
                running = false;
            }
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_CLOSE) {
                fprintf(stderr, "[DEBUG] Window close event received\n");
                running = false;
            }
            if (e.type == SDL_KEYDOWN) {
                fprintf(stderr, "[DEBUG] Key pressed: %d\n", e.key.keysym.sym);
                switch (e.key.keysym.sym) {
                    case SDLK_1: active_corner = 0; break;
                    case SDLK_2: active_corner = 1; break;
                    case SDLK_3: active_corner = 2; break;
                    case SDLK_4: active_corner = 3; break;
                    case SDLK_LEFT:  corners[active_corner][0] -= 0.01f; break;
                    case SDLK_RIGHT: corners[active_corner][0] += 0.01f; break;
                    case SDLK_UP:    corners[active_corner][1] -= 0.01f; break;
                    case SDLK_DOWN:  corners[active_corner][1] += 0.01f; break;
                    case SDLK_ESCAPE:
                    case SDLK_q: 
                        fprintf(stderr, "[DEBUG] Quit key pressed\n");
                        running = false; 
                        break;
                }
                // clamp corners to [0,1]
                for (int i=0;i<4;++i){
                    if (corners[i][0] < 0.f) corners[i][0]=0.f;
                    if (corners[i][0] > 1.f) corners[i][0]=1.f;
                    if (corners[i][1] < 0.f) corners[i][1]=0.f;
                    if (corners[i][1] > 1.f) corners[i][1]=1.f;
                }
                fill_mesh_from_corners(&rnd, corners);
            }
        }
        // If quit was requested during event handling, break before any blocking I/O
        if (!running || g_stop) break;

        int got_frame = 0;
        
        // Try all decoding paths in sequence until one works
        // 1. Try NV12 directly (common on RPi with v4l2m2m decoder)
        if (!got_frame && video_read_frame_nv12(&vp, &y, &y_stride, &uv, &uv_stride)) {
            fprintf(stderr, "[DEBUG] Got NV12 frame\n");
            got_frame = 1;
            renderer_upload_frame_nv12(&rnd, y, y_stride, uv, uv_stride);
        }
        
        // 2. Try YUV420P path 
        if (!got_frame && video_read_frame_yuv420(&vp, &y, &y_stride, &u, &u_stride, &v, &v_stride)) {
            fprintf(stderr, "[DEBUG] Got YUV420P frame\n");
            got_frame = 1;
            
            // Convert U/V planes to interleaved UV on the fly (cheap) for NV12 shader
            // Temporary buffer for interleaving could be avoided with a YUV420 shader; keeping simple here
            static uint8_t *uvbuf = NULL; static int uvsize = 0;
            int w2 = rnd.width/2, h2 = rnd.height/2; int need = w2*h2*2;
            if (uvsize < need) { free(uvbuf); uvbuf = (uint8_t*)malloc(need); uvsize = need; }
            for (int j=0;j<h2;++j){
                const uint8_t *up = u + j*u_stride;
                const uint8_t *vp_ = v + j*v_stride;
                uint8_t *dst = uvbuf + j*(w2*2);
                for (int i=0;i<w2;++i){ dst[i*2+0]=up[i]; dst[i*2+1]=vp_[i]; }
            }
            renderer_upload_frame_nv12(&rnd, y, y_stride, uvbuf, w2*2);
        } 
        
        // 3. Fallback to RGBA path (most compatible but slower)
        if (!got_frame && video_read_frame_rgba(&vp, &rgba, &stride)) {
            fprintf(stderr, "[DEBUG] Got RGBA frame\n");
            got_frame = 1;
            renderer_upload_frame_rgba(&rnd, rgba, stride);
        } 
        
        // No more frames
        if (!got_frame) { 
            fprintf(stderr, "[DEBUG] No more frames\n");
            running = false; 
            break; 
        }
        
        if (got_frame) {
            fprintf(stderr, "[DEBUG] Drawing frame\n");
            renderer_draw(&rnd);
            SDL_GL_SwapWindow(win);
        }
    }

    renderer_destroy(&rnd);
    video_close(&vp);
    SDL_RemoveTimer(timer_id);
    SDL_GL_DeleteContext(gl);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
