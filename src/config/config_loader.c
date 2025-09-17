// Keep the config API consistent with config_loader.h
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config_loader.h"

static void trim_newline(char *s) {
    size_t n = strlen(s);
    if (n && (s[n-1] == '\n' || s[n-1] == '\r')) s[n-1] = '\0';
}

bool load_mesh_warp_config(const char *filename, mesh_warp_config_t *config) {
    if (!config) return false;
    load_default_config(config);
    FILE *file = fopen(filename, "r");
    if (!file) {
        return false;
    }

    char line[256];
    while (fgets(line, sizeof(line), file)) {
        trim_newline(line);
        if (strncmp(line, "mesh_size=", 10) == 0) {
            config->mesh_size = atoi(line + 10);
        } else if (strncmp(line, "perspective_pins=", 18) == 0) {
            // Expect four 0/1 values separated by commas
            int a=0,b=0,c=0,d=0;
            if (sscanf(line + 18, "%d,%d,%d,%d", &a, &b, &c, &d) == 4) {
                config->perspective_pins[0] = a; config->perspective_pins[1] = b;
                config->perspective_pins[2] = c; config->perspective_pins[3] = d;
            }
        } else if (strncmp(line, "mesh_points=", 12) == 0) {
            // Expect up to 16 pairs: x:y comma-separated (simple parser)
            const char *p = line + 12;
            int i = 0;
            while (*p && i < 16) {
                float x=0.f, y=0.f; char sep;
                if (sscanf(p, "%f:%f%c", &x, &y, &sep) >= 2) {
                    config->mesh_points[i][0] = x;
                    config->mesh_points[i][1] = y;
                    ++i;
                }
                const char *comma = strchr(p, ',');
                if (!comma) break; else p = comma + 1;
            }
        }
    }
    fclose(file);
    return true;
}

bool save_mesh_warp_config(const char *filename, const mesh_warp_config_t *config) {
    if (!config || !filename) return false;
    FILE *file = fopen(filename, "w");
    if (!file) return false;
    fprintf(file, "mesh_size=%d\n", config->mesh_size);
    fprintf(file, "perspective_pins=%d,%d,%d,%d\n",
            config->perspective_pins[0], config->perspective_pins[1],
            config->perspective_pins[2], config->perspective_pins[3]);
    fprintf(file, "mesh_points=");
    for (int i = 0; i < 16; ++i) {
        fprintf(file, "%f:%f", config->mesh_points[i][0], config->mesh_points[i][1]);
        if (i != 15) fputc(',', file);
    }
    fputc('\n', file);
    fclose(file);
    return true;
}

void load_default_config(mesh_warp_config_t *config) {
    if (!config) return;
    config->mesh_size = 4;
    for (int i = 0; i < 4; ++i) config->perspective_pins[i] = false;
    // Default to unit square grid points for 4x4 (store 16 sequential points)
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            int idx = i * 4 + j;
            config->mesh_points[idx][0] = (float)j / 3.0f;
            config->mesh_points[idx][1] = (float)i / 3.0f;
        }
    }
}