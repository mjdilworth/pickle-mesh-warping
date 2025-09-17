#include <stdio.h>
#include <string.h>
#include <linux/joystick.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdbool.h>
#include <sys/ioctl.h>
#include "joystick_handler.h"

static int joystick_fd = -1;
static char joystick_name[128];

bool init_joystick(void) {
    const char *device = "/dev/input/js0";
    joystick_fd = open(device, O_RDONLY | O_NONBLOCK);
    if (joystick_fd < 0) {
        // Not fatal for headless environments
        return false;
    }
    if (ioctl(joystick_fd, JSIOCGNAME(sizeof(joystick_name)), joystick_name) < 0) {
        strncpy(joystick_name, "Unknown Joystick", sizeof(joystick_name));
        joystick_name[sizeof(joystick_name)-1] = '\0';
    }
    return true;
}

void cleanup_joystick(void) {
    if (joystick_fd >= 0) {
        close(joystick_fd);
        joystick_fd = -1;
    }
}

void handle_joystick_event(joystick_event_t *event) {
    if (!event || joystick_fd < 0) return;
    struct js_event js;
    // Read one event if available
    ssize_t n = read(joystick_fd, &js, sizeof(js));
    if (n == (ssize_t)sizeof(js)) {
        if ((js.type & ~JS_EVENT_INIT) == JS_EVENT_BUTTON) {
            event->button = js.number;
            event->value = js.value;
        }
    }
}

bool is_joystick_connected(void) {
    return joystick_fd >= 0;
}

const char* get_joystick_name(void) {
    return joystick_name[0] ? joystick_name : "Unknown Joystick";
}