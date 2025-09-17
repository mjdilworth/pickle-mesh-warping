#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "../src/keystone/perspective_transform.h"

void test_perspective_transformation() {
    // Define a simple test case for perspective transformation
    float input_points[4][2] = {
        {0.0f, 0.0f}, // Top-left
        {1.0f, 0.0f}, // Top-right
        {1.0f, 1.0f}, // Bottom-right
        {0.0f, 1.0f}  // Bottom-left
    };

    float expected_output[4][2] = {
        {0.1f, 0.1f}, // Expected transformed points
        {0.9f, 0.1f},
        {0.8f, 0.9f},
        {0.2f, 0.9f}
    };

    float output_points[4][2];
    perspective_transform(input_points, output_points);

    // Check if the output points match the expected output
    for (int i = 0; i < 4; i++) {
        assert(fabs(output_points[i][0] - expected_output[i][0]) < 0.01);
        assert(fabs(output_points[i][1] - expected_output[i][1]) < 0.01);
    }

    printf("Perspective transformation test passed.\n");
}

int main() {
    test_perspective_transformation();
    return 0;
}