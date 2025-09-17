#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include "perspective_transform.h"

// Function to apply perspective transformation to a set of points
void apply_perspective_transform(float *points, int num_points, float *matrix) {
    for (int i = 0; i < num_points; i++) {
        float x = points[i * 2];
        float y = points[i * 2 + 1];
        
        // Apply the perspective transformation matrix
        float new_x = matrix[0] * x + matrix[2] * y + matrix[4];
        float new_y = matrix[1] * x + matrix[3] * y + matrix[5];
        float w = matrix[6] * x + matrix[7] * y + 1.0f;

        // Normalize the coordinates
        points[i * 2] = new_x / w;
        points[i * 2 + 1] = new_y / w;
    }
}

// Function to set up the perspective transformation matrix based on corner points
void setup_perspective_matrix(float *matrix, float *corners) {
    // Assuming corners are in the order: top-left, top-right, bottom-right, bottom-left
    float width = corners[2] - corners[0];
    float height = corners[5] - corners[1];

    // Set up the perspective transformation matrix
    matrix[0] = width;   // Scale X
    matrix[1] = 0.0f;    // Shear Y
    matrix[2] = 0.0f;    // Shear X
    matrix[3] = height;  // Scale Y
    matrix[4] = corners[0]; // Translate X
    matrix[5] = corners[1]; // Translate Y
    matrix[6] = 0.0f;    // Perspective X
    matrix[7] = 0.0f;    // Perspective Y
}

// Function to adjust perspective pins
void adjust_perspective_pins(float *corners, int corner_index, float x_delta, float y_delta) {
    if (corner_index < 0 || corner_index > 3) {
        fprintf(stderr, "Invalid corner index: %d\n", corner_index);
        return;
    }
    
    corners[corner_index * 2] += x_delta; // Adjust X coordinate
    corners[corner_index * 2 + 1] += y_delta; // Adjust Y coordinate
}