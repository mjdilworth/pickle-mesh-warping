#ifndef MESH_WARP_H
#define MESH_WARP_H

#include <stdbool.h>

typedef struct {
    float points[4][2]; // Normalized corner coordinates [0.0-1.0]
    bool perspective_pins[4]; // Whether each corner is pinned (fixed) during adjustments
    int mesh_size; // Mesh grid size (e.g., 4 = 4x4 grid)
    float **mesh_points; // Dynamic mesh control points [mesh_size][mesh_size][2]
} mesh_warp_t;

// Function to initialize the mesh warp structure
bool mesh_warp_init(mesh_warp_t *warp, int mesh_size);

// Function to set mesh points based on the current perspective
void mesh_warp_set_points(mesh_warp_t *warp, float points[4][2]);

// Function to adjust a specific mesh point
void mesh_warp_adjust_point(mesh_warp_t *warp, int row, int col, float x_delta, float y_delta);

// Function to toggle pinning status of a corner
void mesh_warp_toggle_pin(mesh_warp_t *warp, int corner);

// Function to cleanup resources used by the mesh warp structure
void mesh_warp_cleanup(mesh_warp_t *warp);

#endif // MESH_WARP_H