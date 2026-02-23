#ifndef _SYSCALL_CODES_H
#define _SYSCALL_CODES_H


#define SYS_RENDER_FRAME    1
#define SYS_GET_SENSOR_DATA 2
#define SYS_IOCTL 3


// Event types for kernel and drivers
typedef enum {
    EVENT_SENSOR_DATA_READY,
    EVENT_HCI_GESTURE_DETECTED,
    EVENT_TIMER_TICK,
    EVENT_AMBIENT_LIGHT_DATA_READY,
    EVENT_INTERPRETED_HCI_GESTURE
    // Add more as needed
} event_type_t;

// IOCTL commands
#define IOCTL_SET_DISPLAY_HUE 2
#define IOCTL_UPDATE_HOLO_VIEW 3
#define IOCTL_AMBIENT_SENSOR_START 10
#define IOCTL_AMBIENT_SENSOR_STOP 11
#define IOCTL_HCI_SENSOR_START 20
#define IOCTL_HCI_SENSOR_STOP 21

#endif // _SYSCALL_CODES_H

// --- System Call Numbers ---
#define SYS_RENDER_FRAME 1
#define SYS_GET_SENSOR_DATA 2
#define SYS_IOCTL 3

// --- Driver IOCTL Commands ---
// Display Driver (Driver ID 2)
#define IOCTL_SET_DISPLAY_HUE 2
#define IOCTL_UPDATE_HOLO_VIEW 3 // Placeholder for UI Manager use

// Ambient Sensor Driver (Driver ID 3)
#define IOCTL_AMBIENT_SENSOR_START 10
#define IOCTL_AMBIENT_SENSOR_STOP 11

// HCI Sensor Driver (Driver ID 4)
#define IOCTL_HCI_SENSOR_START 20
#define IOCTL_HCI_SENSOR_STOP 21

// --- Kernel Event Types ---
typedef enum {
    EVENT_SENSOR_DATA_READY,
    EVENT_HCI_GESTURE_DETECTED,
    EVENT_TIMER_TICK,
    EVENT_AMBIENT_LIGHT_DATA_READY, // Used by Ambient Sensor Driver
    EVENT_INTERPRETED_HCI_GESTURE,  // Used by HCI AI and UI Manager
} event_type_t;