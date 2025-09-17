#ifndef KEYSTONE_CORRECTION_H
#define KEYSTONE_CORRECTION_H

#include <stdbool.h>

// Structure to hold keystone correction parameters
typedef struct {
    float points[4][2];      // Normalized corner coordinates [0.0-1.0]
    int active_corner;       // Which corner is currently being adjusted (-1 = none)
    bool enabled;            // Whether keystone correction is enabled
    float matrix[16];        // The transformation matrix for rendering
    bool mesh_enabled;       // Whether to use mesh-based warping instead of simple 4-point
    int mesh_size;           // Mesh grid size (e.g., 4 = 4x4 grid)
    float **mesh_points;     // Dynamic mesh control points [mesh_size][mesh_size][2]
    int active_mesh_point[2];// Active mesh point coordinates (x,y) or (-1,-1) for none
    bool perspective_pins[4];// Whether each corner is pinned (fixed) during adjustments
} keystone_t;

// Function declarations (operate on a keystone_t instance)
void keystone_init(keystone_t *keystone);
void keystone_update_matrix(keystone_t *keystone);
void keystone_adjust_corner(keystone_t *keystone, int corner, float x_delta, float y_delta);
void keystone_toggle_pin(keystone_t *keystone, int corner);
void keystone_adjust_mesh_point(keystone_t *keystone, int row, int col, float x_delta, float y_delta);
bool keystone_handle_key(char key);
bool keystone_save_config(const keystone_t *keystone, const char* path);
bool keystone_load_config(keystone_t *keystone, const char* path);
void cleanup_mesh_resources(void);

#endif // KEYSTONE_CORRECTION_H