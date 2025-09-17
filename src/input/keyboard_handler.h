#ifndef KEYBOARD_HANDLER_H
#define KEYBOARD_HANDLER_H

#include <stdbool.h>

// Function to initialize keyboard input handling
void init_keyboard_handler(void);

// Function to process keyboard input
void process_keyboard_input(void);

// Function to check if a specific key is pressed
bool is_key_pressed(int key);

// Function to handle key events for mesh warping
void handle_mesh_warping_keys(int key);

// Function to handle key events for perspective pinning
void handle_perspective_pinning_keys(int key);

// Function to cleanup keyboard input handling resources
void cleanup_keyboard_handler(void);

#endif // KEYBOARD_HANDLER_H