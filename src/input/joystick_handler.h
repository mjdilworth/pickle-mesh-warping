#ifndef JOYSTICK_HANDLER_H
#define JOYSTICK_HANDLER_H

#include <stdbool.h>

// Joystick event structure
typedef struct {
    int button; // Button index
    int value;  // Button state (pressed/released)
} joystick_event_t;

// Function to initialize joystick handling
bool init_joystick(void);

// Function to cleanup joystick resources
void cleanup_joystick(void);

// Function to handle joystick events
void handle_joystick_event(joystick_event_t *event);

// Function to check if joystick is connected
bool is_joystick_connected(void);

// Function to get the name of the connected joystick
const char* get_joystick_name(void);

#endif // JOYSTICK_HANDLER_H