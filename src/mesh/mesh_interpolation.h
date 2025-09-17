#ifndef MESH_INTERPOLATION_H
#define MESH_INTERPOLATION_H

#include <stdbool.h>

// Perform bilinear interpolation of a 2D grid point (matches C implementation)
void bilinear_interpolate(float x, float y,
                          float *top_left, float *top_right,
                          float *bottom_left, float *bottom_right,
                          float *result);

// Interpolate within a flattened mesh array (x,y,z per point)
void interpolate_mesh(float *mesh_points, int mesh_width, int mesh_height,
                      float x, float y, float *result);

// Apply perspective pinning to specific indices
void apply_perspective_pinning(float *mesh_points, int mesh_width, int mesh_height,
                               float *pins, int pin_count);

#endif // MESH_INTERPOLATION_H