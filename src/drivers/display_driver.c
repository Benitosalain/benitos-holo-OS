#include "display_driver.h"
#include "../kernel/kernel.h"
#include <stdio.h>

#define IOCTL_SET_DISPLAY_HUE 2

int display_init() {
    printf("[Display Driver] Initialized.\n");
    return 0;
}

int display_render_frame(const holo_frame_t* frame) {
    printf("[Display Driver] Rendering frame: %dx%dx%d, hue=%.1fnm\n",
        frame->width, frame->height, frame->depth, frame->hue_value);
    // Simulate rendering...
    return 0;
}

int display_set_properties(float brightness, float hue) {
    printf("[Display Driver] Set brightness: %.2f, hue: %.1f\n", brightness, hue);
    return 0;
}

int display_ioctl(int cmd, void* arg) {
    if (cmd == IOCTL_SET_DISPLAY_HUE) {
        float* hue = (float*)arg;
        return display_set_properties(1.0f, *hue);
    }
    printf("[Display Driver] Unknown ioctl cmd %d\n", cmd);
    return -1;
}

void display_driver_entry() {
    driver_info_t info = { .driver_id = 2, .name = "Display", .init_func = display_init, .ioctl_func = display_ioctl };
    register_driver(&info);
}