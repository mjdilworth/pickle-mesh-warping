#ifndef PERSPECTIVE_TRANSFORM_H
#define PERSPECTIVE_TRANSFORM_H

#include <stdbool.h>

// Functions implemented in perspective_transform.c
void apply_perspective_transform(float *points, int num_points, float *matrix);
void setup_perspective_matrix(float *matrix, float *corners);
void adjust_perspective_pins(float *corners, int corner_index, float x_delta, float y_delta);

#endif // PERSPECTIVE_TRANSFORM_H