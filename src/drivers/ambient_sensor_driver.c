// --- Add this new function to ambient_sensor_driver.c ---
int ambient_sensor_read() {
    printf("[Ambient Sensor Driver] Reading data and posting event...\n");
    static float ambient_light_reading = 0.5f;
    ambient_light_reading += 0.05f;
    if (ambient_light_reading > 0.9f) ambient_light_reading = 0.1f;
    event_t ev = {
        .type = EVENT_AMBIENT_LIGHT_DATA_READY,
        .data = &ambient_light_reading
    };
    kernel_post_event(&ev);
    return 0;
}
#include "ambient_sensor_driver.h"
#include "../kernel/kernel.h"
#include <stdio.h>


int ambient_sensor_init() {
    printf("[Ambient Sensor Driver] Initialized.\n");
    return 0;
}

int ambient_sensor_ioctl(int cmd, void* arg) {
    if (cmd == IOCTL_AMBIENT_SENSOR_START) {
        printf("[Ambient Sensor Driver] Start sensing. Simulating first read...\n");
        return ambient_sensor_read();
    } else if (cmd == IOCTL_AMBIENT_SENSOR_STOP) {
        printf("[Ambient Sensor Driver] Stop sensing.\n");
        return 0;
    }
    printf("[Ambient Sensor Driver] Unknown ioctl cmd %d\n", cmd);
    return -1;
}

void ambient_sensor_driver_entry() {
    driver_info_t info = { .driver_id = 3, .name = "AmbientSensor", .init_func = ambient_sensor_init, .ioctl_func = ambient_sensor_ioctl };
    register_driver(&info);
}
