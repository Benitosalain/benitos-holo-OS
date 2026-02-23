#include "sensor_driver.h"
#include "../kernel/kernel.h"
#include "../mm/memory.h"
#include <stdio.h>

#define AI_TASK_ID 0

int sensor_init() {
    printf("[Sensor Driver] Initialized.\n");
    return 0;
}

int sensor_get_data(sensor_data_t* data_buffer) {
    printf("[Sensor Driver] Getting sensor data...\n");
    // Use shared memory for sensor data
    void* shared_buf = allocate_shared_memory(sizeof(sensor_data_t), 1, AI_TASK_ID);
    sensor_data_t* shared_data = (sensor_data_t*)shared_buf;
    shared_data->width = 640;
    shared_data->height = 480;
    shared_data->timestamp = 123456789;

    ipc_message_t msg = {
        .type = SYS_GET_SENSOR_DATA,
        .data_ptr = shared_data,
        .data_size = sizeof(sensor_data_t),
        .sender_id = 1,
        .receiver_id = AI_TASK_ID
    };
    ipc_send_message(AI_TASK_ID, &msg);

    event_t ev = { .type = EVENT_SENSOR_DATA_READY, .data = shared_data };
    kernel_post_event(&ev);

    return 0;
}

int sensor_capture_start() {
    printf("[Sensor Driver] Capture started.\n");
    return 0;
}

int sensor_capture_stop() {
    printf("[Sensor Driver] Capture stopped.\n");
    return 0;
}

int sensor_ioctl(int cmd, void* arg) {
    printf("[Sensor Driver] ioctl called with cmd %d\n", cmd);
    return 0;
}

void sensor_driver_entry() {
    driver_info_t info = { .driver_id = 1, .name = "Sensor", .init_func = sensor_init, .ioctl_func = sensor_ioctl };
    register_driver(&info);
}