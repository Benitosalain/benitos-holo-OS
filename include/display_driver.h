#ifndef _DISPLAY_DRIVER_H
#define _DISPLAY_DRIVER_H

typedef struct {
    unsigned char* pixel_data; // Pointer to raw volumetric data (intensity + density)
    int width;
    int height;
    int depth;
    float hue_value; // Monochromatic hue selected by Chameleon AI
} holo_frame_t;

int display_init();
int display_render_frame(const holo_frame_t* frame);
int display_set_properties(float brightness, float hue);

#endif // _DISPLAY_DRIVER_H