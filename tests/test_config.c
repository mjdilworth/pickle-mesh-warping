#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config_loader.h"

void test_load_config() {
    const char *config_path = "path/to/config.json"; // Update with actual path
    config_t *config = load_config(config_path);
    
    if (config == NULL) {
        fprintf(stderr, "Failed to load config from %s\n", config_path);
        exit(EXIT_FAILURE);
    }

    // Validate loaded configuration
    // Example: Check if a specific setting exists
    if (config_get_value(config, "mesh_size") == NULL) {
        fprintf(stderr, "mesh_size not found in config\n");
        free_config(config);
        exit(EXIT_FAILURE);
    }

    // Clean up
    free_config(config);
}

void test_save_config() {
    const char *config_path = "path/to/save_config.json"; // Update with actual path
    config_t *config = create_config();

    // Set some values in the config
    config_set_value(config, "mesh_size", "4");
    config_set_value(config, "perspective_enabled", "true");

    // Save the configuration
    if (!save_config(config, config_path)) {
        fprintf(stderr, "Failed to save config to %s\n", config_path);
        free_config(config);
        exit(EXIT_FAILURE);
    }

    // Clean up
    free_config(config);
}

int main() {
    test_load_config();
    test_save_config();
    return 0;
}