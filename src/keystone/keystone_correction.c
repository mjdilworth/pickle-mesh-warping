#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include "keystone_correction.h"

// Function to initialize the keystone correction parameters
void keystone_init(keystone_t *keystone) {
    if (!keystone) return;

    // Initialize points for a rectangle covering the full screen
    keystone->points[0][0] = 0.0f; keystone->points[0][1] = 0.0f; // Top-left
    keystone->points[1][0] = 1.0f; keystone->points[1][1] = 0.0f; // Top-right
    keystone->points[2][0] = 1.0f; keystone->points[2][1] = 1.0f; // Bottom-right
    keystone->points[3][0] = 0.0f; keystone->points[3][1] = 1.0f; // Bottom-left
    keystone->active_corner = -1;
    keystone->enabled = false;
    keystone->mesh_enabled = false;
    keystone->mesh_size = 4; // Default mesh size
    keystone->mesh_points = NULL;
    keystone->active_mesh_point[0] = -1;
    keystone->active_mesh_point[1] = -1;
    for (int i = 0; i < 4; i++) {
        keystone->perspective_pins[i] = false; // No corners pinned by default
    }
}

// Function to update the transformation matrix based on current keystone parameters
void keystone_update_matrix(keystone_t *keystone) {
    if (!keystone || !keystone->enabled) return;

    // Calculate the transformation matrix based on the corner points
    float matrix[16] = {0};
    // Set up the matrix for perspective correction
    // (Implementation of matrix calculation goes here)

    // Store the calculated matrix in the keystone structure
    for (int i = 0; i < 16; i++) {
        keystone->matrix[i] = matrix[i];
    }
}

// Function to adjust a specific corner of the keystone correction
void keystone_adjust_corner(keystone_t *keystone, int corner, float x_delta, float y_delta) {
    if (!keystone || corner < 0 || corner > 3) return;

    // Adjust the specified corner point
    keystone->points[corner][0] += x_delta;
    keystone->points[corner][1] += y_delta;

    // Update the transformation matrix after adjustment
    keystone_update_matrix(keystone);
}

// Function to toggle the pinning status of a corner
void keystone_toggle_pin(keystone_t *keystone, int corner) {
    if (!keystone || corner < 0 || corner > 3) return;

    // Toggle the pinning status of the specified corner
    keystone->perspective_pins[corner] = !keystone->perspective_pins[corner];
}

// Function to handle mesh point adjustments
void keystone_adjust_mesh_point(keystone_t *keystone, int row, int col, float x_delta, float y_delta) {
    if (!keystone || !keystone->mesh_points || row < 0 || row >= keystone->mesh_size || col < 0 || col >= keystone->mesh_size) return;

    // Each row is a float* with pairs [x,y] per column
    keystone->mesh_points[row][col * 2]     += x_delta;
    keystone->mesh_points[row][col * 2 + 1] += y_delta;

    // Update the transformation matrix after adjustment
    keystone_update_matrix(keystone);
}

// Function to save the current keystone configuration to a file
bool keystone_save_config(const keystone_t *keystone, const char *path) {
    if (!keystone || !path) return false;

    FILE *file = fopen(path, "w");
    if (!file) return false;

    // Write the keystone parameters to the file
    // (Implementation of file writing goes here)

    fclose(file);
    return true;
}

// Function to load a keystone configuration from a file
bool keystone_load_config(keystone_t *keystone, const char *path) {
    if (!keystone || !path) return false;

    FILE *file = fopen(path, "r");
    if (!file) return false;

    // Read the keystone parameters from the file
    // (Implementation of file reading goes here)

    fclose(file);
    return true;
}