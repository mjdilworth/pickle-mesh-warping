#ifndef RENDERER_H
#define RENDERER_H

#include <stdbool.h>
#include <stdint.h>

// Simple GLES2 texture renderer with mesh warping

typedef struct {
    int width;
    int height;
    // GL handles
    unsigned int program_rgba;
    unsigned int program_yuv;
    unsigned int texture;   // RGBA path
    unsigned int texY, texUV; // NV12 path
    unsigned int vao; // optional
    unsigned int vbo;
    unsigned int ebo;
    // mesh control points (4x4 grid)
    float mesh_points[16][2];
    // mode flag
    bool use_yuv;
} renderer_t;

bool renderer_init(renderer_t *r, int width, int height);
void renderer_set_mesh(renderer_t *r, const float points[16][2]);
void renderer_upload_frame_rgba(renderer_t *r, const uint8_t *rgba, int stride);
void renderer_upload_frame_nv12(renderer_t *r,
                                const uint8_t *y, int y_stride,
                                const uint8_t *uv, int uv_stride);
void renderer_draw(renderer_t *r);
void renderer_destroy(renderer_t *r);

#endif // RENDERER_H
