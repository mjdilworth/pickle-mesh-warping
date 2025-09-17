#ifndef CONFIG_LOADER_H
#define CONFIG_LOADER_H

#include <stdbool.h>

// Structure to hold mesh warping configuration
typedef struct {
    int mesh_size;          // Size of the mesh grid (e.g., 4 for a 4x4 grid)
    float mesh_points[16][2]; // Array to hold the mesh points (x, y coordinates)
    bool perspective_pins[4]; // Array to indicate if each corner is pinned for perspective correction
} mesh_warp_config_t;

// Function to load mesh warping configuration from a file
bool load_mesh_warp_config(const char *filename, mesh_warp_config_t *config);

// Function to save mesh warping configuration to a file
bool save_mesh_warp_config(const char *filename, const mesh_warp_config_t *config);

// Function to load default configuration settings
void load_default_config(mesh_warp_config_t *config);

#endif // CONFIG_LOADER_H