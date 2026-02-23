#ifndef _SENSOR_DRIVER_H
#define _SENSOR_DRIVER_H

typedef struct {
    unsigned char* depth_map;
    unsigned char* ir_map;
    int width;
    int height;
    long long timestamp;
} sensor_data_t;

int sensor_init();
int sensor_get_data(sensor_data_t* data_buffer);
int sensor_capture_start();
int sensor_capture_stop();

#endif // _SENSOR_DRIVER_H