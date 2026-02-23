#include "hci_sensor_driver.h"
#include "../kernel/kernel.h"
#include <stdio.h>

// Simulate gesture event posting
char* hci_sensor_read() {
    printf("[HCI Sensor Driver] Reading data and posting event...\n");
    static char gesture_data[10] = "zoom_in";
    if (strcmp(gesture_data, "zoom_in") == 0) {
        strcpy(gesture_data, "swipe_left");
    } else {
        strcpy(gesture_data, "zoom_in");
    }
    event_t ev = {
        .type = EVENT_HCI_GESTURE_DETECTED,
        .data = gesture_data
    };
    kernel_post_event(&ev);
    return gesture_data;
}

int hci_sensor_init() {
    printf("[HCI Sensor Driver] Initialized.\n");
    return 0;
}

int hci_sensor_ioctl(int cmd, void* arg) {
    if (cmd == IOCTL_HCI_SENSOR_START) {
        printf("[HCI Sensor Driver] Start sensing. Simulating first read...\n");
        hci_sensor_read();
        return 0;
    } else if (cmd == IOCTL_HCI_SENSOR_STOP) {
        printf("[HCI Sensor Driver] Stop sensing.\n");
        return 0;
    }
    printf("[HCI Sensor Driver] Unknown ioctl cmd %d\n", cmd);
    return -1;
}

void hci_sensor_driver_entry() {
    driver_info_t info = { .driver_id = 4, .name = "HCISensor", .init_func = hci_sensor_init, .ioctl_func = hci_sensor_ioctl };
    register_driver(&info);
}
