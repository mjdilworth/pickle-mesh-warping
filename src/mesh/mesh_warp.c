#include "mesh_warp.h"
#include <stdlib.h>
#include <string.h>

bool mesh_warp_init(mesh_warp_t *warp, int mesh_size) {
    if (!warp || mesh_size <= 0) return false;

    warp->mesh_size = mesh_size;
    // Initialize default corner points to rectangle
    warp->points[0][0] = 0.0f; warp->points[0][1] = 0.0f; // TL
    warp->points[1][0] = 1.0f; warp->points[1][1] = 0.0f; // TR
    warp->points[2][0] = 1.0f; warp->points[2][1] = 1.0f; // BR
    warp->points[3][0] = 0.0f; warp->points[3][1] = 1.0f; // BL
    for (int i = 0; i < 4; ++i) warp->perspective_pins[i] = false;

    // Allocate memory for mesh points
    warp->mesh_points = malloc(mesh_size * sizeof(float *));
    for (int i = 0; i < mesh_size; i++) {
        warp->mesh_points[i] = malloc(mesh_size * 2 * sizeof(float)); // 2 for x and y
        for (int j = 0; j < mesh_size; j++) {
            warp->mesh_points[i][j * 2] = (float)j / (mesh_size - 1); // x
            warp->mesh_points[i][j * 2 + 1] = (float)i / (mesh_size - 1); // y
        }
    }

    return true;
}

void mesh_warp_cleanup(mesh_warp_t *warp) {
    if (!warp) return;

    for (int i = 0; i < warp->mesh_size; i++) {
        free(warp->mesh_points[i]);
    }
    free(warp->mesh_points);
}

void mesh_warp_adjust_point(mesh_warp_t *warp, int row, int col, float x_delta, float y_delta) {
    if (!warp || row < 0 || row >= warp->mesh_size || col < 0 || col >= warp->mesh_size) return;

    warp->mesh_points[row][col * 2] += x_delta; // Adjust x
    warp->mesh_points[row][col * 2 + 1] += y_delta; // Adjust y
}

void mesh_warp_toggle_pin(mesh_warp_t *warp, int corner) {
    if (!warp || corner < 0 || corner > 3) return;
    warp->perspective_pins[corner] = !warp->perspective_pins[corner];
}

void mesh_warp_set_points(mesh_warp_t *warp, float points[4][2]) {
    if (!warp || !points) return;
    memcpy(warp->points, points, sizeof(warp->points));
}