#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mesh_interpolation.h"

// Function to perform bilinear interpolation on a mesh grid
void bilinear_interpolate(float x, float y, float *top_left, float *top_right, float *bottom_left, float *bottom_right, float *result) {
    float x1 = top_left[0];
    float x2 = top_right[0];
    float y1 = top_left[1];
    float y2 = bottom_left[1];

    // Calculate the weights
    float x_weight = (x - x1) / (x2 - x1);
    float y_weight = (y - y1) / (y2 - y1);

    // Perform bilinear interpolation
    result[0] = (1 - x_weight) * (1 - y_weight) * top_left[2] +
                x_weight * (1 - y_weight) * top_right[2] +
                (1 - x_weight) * y_weight * bottom_left[2] +
                x_weight * y_weight * bottom_right[2];
}

// Function to interpolate between mesh points
void interpolate_mesh(float *mesh_points, int mesh_width, int mesh_height, float x, float y, float *result) {
    // Calculate the grid cell coordinates
    int x0 = (int)x;
    int y0 = (int)y;
    int x1 = x0 + 1;
    int y1 = y0 + 1;

    // Ensure we are within bounds
    if (x0 < 0 || x1 >= mesh_width || y0 < 0 || y1 >= mesh_height) {
        fprintf(stderr, "Interpolation coordinates out of bounds\n");
        return;
    }

    // Get the four corner points
    float *top_left = &mesh_points[(y0 * mesh_width + x0) * 3];
    float *top_right = &mesh_points[(y0 * mesh_width + x1) * 3];
    float *bottom_left = &mesh_points[(y1 * mesh_width + x0) * 3];
    float *bottom_right = &mesh_points[(y1 * mesh_width + x1) * 3];

    // Perform bilinear interpolation
    bilinear_interpolate(x, y, top_left, top_right, bottom_left, bottom_right, result);
}

// Function to apply perspective pinning to a mesh
void apply_perspective_pinning(float *mesh_points, int mesh_width, int mesh_height, float *pins, int pin_count) {
    for (int i = 0; i < pin_count; i++) {
        int pin_index = (int)pins[i * 2];
        float pin_x = pins[i * 2 + 1];
        float pin_y = pins[i * 2 + 2];

        // Ensure pin index is within bounds
        if (pin_index < 0 || pin_index >= mesh_width * mesh_height) {
            fprintf(stderr, "Pin index out of bounds\n");
            continue;
        }

        // Update the mesh point with the pin position
        mesh_points[pin_index * 3] = pin_x;
        mesh_points[pin_index * 3 + 1] = pin_y;
    }
}