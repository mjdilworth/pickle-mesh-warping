#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "mesh_warp.h"
#include "mesh_interpolation.h"

void test_mesh_warp_creation() {
    int grid_size = 4;
    mesh_t *mesh = create_mesh(grid_size);
    assert(mesh != NULL);
    assert(mesh->size == grid_size);
    free_mesh(mesh);
}

void test_mesh_warp_manipulation() {
    int grid_size = 4;
    mesh_t *mesh = create_mesh(grid_size);
    assert(mesh != NULL);

    // Manipulate mesh points
    for (int i = 0; i < grid_size; i++) {
        for (int j = 0; j < grid_size; j++) {
            mesh->points[i][j].x += 0.1f; // Example manipulation
            mesh->points[i][j].y += 0.1f;
        }
    }

    // Verify manipulation
    for (int i = 0; i < grid_size; i++) {
        for (int j = 0; j < grid_size; j++) {
            assert(mesh->points[i][j].x > 0.0f);
            assert(mesh->points[i][j].y > 0.0f);
        }
    }

    free_mesh(mesh);
}

void test_mesh_interpolation() {
    int grid_size = 4;
    mesh_t *mesh = create_mesh(grid_size);
    assert(mesh != NULL);

    // Set up control points for interpolation
    set_control_points(mesh);

    // Perform interpolation
    interpolate_mesh(mesh);

    // Verify interpolation results
    for (int i = 0; i < grid_size; i++) {
        for (int j = 0; j < grid_size; j++) {
            assert(mesh->points[i][j].x >= 0.0f);
            assert(mesh->points[i][j].y >= 0.0f);
        }
    }

    free_mesh(mesh);
}

int main() {
    test_mesh_warp_creation();
    test_mesh_warp_manipulation();
    test_mesh_interpolation();

    printf("All mesh tests passed!\n");
    return 0;
}