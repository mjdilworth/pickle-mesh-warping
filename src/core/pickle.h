#ifndef PICKLE_H
#define PICKLE_H

#include <stdbool.h>
#include <stdint.h>

// Core types and structures
typedef struct {
    int width;
    int height;
    // Additional fields as needed
} video_context_t;

// Function declarations
bool initialize_video_player(video_context_t *ctx);
void render_frame(video_context_t *ctx);
void cleanup_video_player(video_context_t *ctx);

// Mesh warping and perspective pinning functions
void apply_mesh_warping(video_context_t *ctx, float *mesh_points, int mesh_size);
void set_perspective_pinning(video_context_t *ctx, bool enable, float *pin_positions);

#endif // PICKLE_H