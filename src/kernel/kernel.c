#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "../include/syscall_codes.h"
#include "../drivers/display_driver.h"
#include "../drivers/sensor_driver.h"
#include "../drivers/ambient_sensor_driver.h"
#include "../drivers/hci_sensor_driver.h"
#include "../mm/memory.h"

// --- IPC Message Structure ---
typedef struct {
    int type;
    void* data_ptr;
    size_t data_size;
    int sender_id;
    int receiver_id;
} ipc_message_t;

// --- Message Queue Structure ---
#define MAX_TASKS 4
#define MAX_MESSAGES 8
typedef struct {
    ipc_message_t queue[MAX_MESSAGES];
    int head, tail;
} message_queue_t;

message_queue_t task_queues[MAX_TASKS];

// --- Task State ---
typedef enum { TASK_READY, TASK_RUNNING, TASK_BLOCKED } task_state_t;

// --- Task Structure ---
typedef struct {
    int task_id;
    void (*task_func)(void*);
    void* arg;
    int priority;
    const char* name;
    task_state_t state;
    void* cpu_context; // Placeholder for saved registers/stack pointer
    message_queue_t* msg_queue;
} task_t;

task_t task_list[MAX_TASKS];
int num_tasks = 0;
int current_task_idx = -1;
int next_task_id = 0;

// --- Driver Structure ---
typedef struct {
    int driver_id;
    const char* name;
    int (*init_func)(void);
    int (*ioctl_func)(int, void*);
} driver_info_t;

#define MAX_DRIVERS 4
driver_info_t driver_table[MAX_DRIVERS];
int num_drivers = 0;

// --- Event System ---
typedef enum {
    EVENT_SENSOR_DATA_READY,
    EVENT_HCI_GESTURE_DETECTED,
    EVENT_TIMER_TICK,
    EVENT_AMBIENT_LIGHT_DATA_READY,
    EVENT_HCI_EVENT_GESTURE
    // Add more as needed
} event_type_t;

typedef struct {
    event_type_t type;
    void* data;
} event_t;

#define MAX_EVENTS 16
typedef struct {
    event_t queue[MAX_EVENTS];
    int head, tail;
} event_queue_t;

event_queue_t kernel_event_queue = {0};

// --- IPC Implementation ---
int ipc_send_message(int dest_task_id, const ipc_message_t* msg) {
    message_queue_t* q = &task_queues[dest_task_id];
    int next_tail = (q->tail + 1) % MAX_MESSAGES;
    if (next_tail == q->head) {
        printf("IPC: Queue full for task %d!\n", dest_task_id);
        return -1;
    }
    q->queue[q->tail] = *msg;
    q->tail = next_tail;
    printf("IPC: Message queued for task %d.\n", dest_task_id);
    return 0;
}

int ipc_receive_message(int* sender_id, ipc_message_t* msg_buffer, int timeout_ms) {
    int tid = current_task_idx;
    message_queue_t* q = &task_queues[tid];
    if (q->head == q->tail) {
        // No message
        return -1;
    }
    *msg_buffer = q->queue[q->head];
    q->head = (q->head + 1) % MAX_MESSAGES;
    *sender_id = msg_buffer->sender_id;
    printf("IPC: Task %d received message from %d.\n", tid, *sender_id);
    return 0;
}

// --- System Call Dispatcher ---
int syscall(int sys_num, void* arg) {
    printf("Kernel: Syscall %d invoked.\n", sys_num);
    switch (sys_num) {
        case SYS_RENDER_FRAME: {
            holo_frame_t* frame = (holo_frame_t*)arg;
            return display_render_frame(frame);
        }
        case SYS_IOCTL: {
                int driver_id = ((int*)arg)[0];
                int cmd = ((int*)arg)[1];
                void* data = (void*)((int*)arg)[2];
                printf("[Kernel] Dispatching IOCTL to Driver ID %d, cmd %d...\n", driver_id, cmd);
            for (int i = 0; i < num_drivers; ++i) {
                if (driver_table[i].driver_id == driver_id) {
                    return driver_table[i].ioctl_func(cmd, data);
                }
            }
                printf("[Kernel] ERROR: IOCTL driver not found (ID %d).\n", driver_id);
            return -1;
        }
        default:
            printf("Kernel: Unknown syscall %d.\n", sys_num);
            return -1;
    }
    return 0;
}

// --- Scheduler ---
void create_task(void (*task_func)(void*), void* arg, int priority, const char* name) {
    if (num_tasks < MAX_TASKS) {
        task_list[num_tasks].task_id = next_task_id++;
        task_list[num_tasks].task_func = task_func;
        task_list[num_tasks].arg = arg;
        task_list[num_tasks].priority = priority;
        task_list[num_tasks].name = name;
        task_list[num_tasks].state = TASK_READY;
        task_list[num_tasks].cpu_context = NULL;
        task_list[num_tasks].msg_queue = &task_queues[num_tasks];
        printf("Task created: %s (ID: %d, priority %d)\n", name, task_list[num_tasks].task_id, priority);
        num_tasks++;
    } else {
        printf("Error: Max tasks reached.\n");
    }
}

void schedule_task() {
    if (num_tasks == 0) return;
    if (current_task_idx >= 0) {
        printf("Saving context for Task %d (%s)\n", task_list[current_task_idx].task_id, task_list[current_task_idx].name);
        task_list[current_task_idx].state = TASK_READY;
        // Simulate saving CPU registers/stack pointer
    }
    current_task_idx = (current_task_idx + 1) % num_tasks;
    printf("Restoring context for Task %d (%s)\n", task_list[current_task_idx].task_id, task_list[current_task_idx].name);
    task_list[current_task_idx].state = TASK_RUNNING;
    // Simulate restoring CPU registers/stack pointer
    printf("Scheduler: Switching to Task %d (%s, Priority %d)\n", task_list[current_task_idx].task_id, task_list[current_task_idx].name, task_list[current_task_idx].priority);
    task_list[current_task_idx].task_func(task_list[current_task_idx].arg);
}

int sys_task_yield() {
    printf("Task %d (%s) yielding CPU.\n", current_task_idx, task_list[current_task_idx].name);
    schedule_task();
    return 0;
}

// --- Driver Registration ---
void register_driver(driver_info_t* info) {
    if (num_drivers < MAX_DRIVERS) {
        driver_table[num_drivers++] = *info;
        printf("Driver registered: %s (ID %d)\n", info->name, info->driver_id);
    }
}

// --- Example Tasks ---
void sensor_task(void* arg) {
    static int sent = 0;
    if (!sent) {
        printf("[Sensor Task] Simulating sensor data capture...\n");
        static sensor_data_t data;
        data.width = 640;
        data.height = 480;
        data.timestamp = 123456789;
        // Send to AI task (task 0)
        ipc_message_t msg = {
            .type = SYS_GET_SENSOR_DATA,
            .data_ptr = &data,
            .data_size = sizeof(sensor_data_t),
            .sender_id = 1, // Sensor task ID
            .receiver_id = 0 // AI task ID
        };
        ipc_send_message(0, &msg);
        sent = 1;
    }
    printf("[Sensor Task] Done, yielding.\n");
    sys_task_yield();
}
// --- Kernel Main Entry ---
void kernel_main() {
    printf("[Kernel] Initializing drivers and tasks...\n");
    // Register drivers
    sensor_driver_entry();
    display_driver_entry();
    ambient_sensor_driver_entry();
    hci_sensor_driver_entry();

    // Create tasks
    create_task(sensor_task, NULL, 1, "SensorTask");
    create_task(my_first_holographic_task, NULL, 2, "HoloAITask");
    create_task(chameleon_ai_task, NULL, 1, "ChameleonAITask");
    create_task(hci_ai_task, NULL, 1, "HCIAITask");
    create_task(ui_manager_task, NULL, 1, "UIManagerTask");

    // Simulate posting demo events
    event_t gesture_event = { .type = EVENT_HCI_GESTURE_DETECTED, .data = "zoom" };
    kernel_post_event(&gesture_event);
    event_t ambient_event = { .type = EVENT_AMBIENT_LIGHT_DATA_READY, .data = NULL };
    kernel_post_event(&ambient_event);

        // --- Start new system drivers via IOCTL ---
        printf("[Kernel] Starting Ambient Sensor Driver...\n");
        int ambient_start_args[3] = {3, IOCTL_AMBIENT_SENSOR_START, 0};
        syscall(SYS_IOCTL, ambient_start_args);

        printf("[Kernel] Starting HCI Sensor Driver...\n");
        int hci_start_args[3] = {4, IOCTL_HCI_SENSOR_START, 0};
        syscall(SYS_IOCTL, hci_start_args);

    // Start scheduling
    schedule_task();
}

void my_first_holographic_task(void* arg) {
    printf("[AI Task] Running...\n");
    // Wait for sensor data via IPC
    ipc_message_t sensor_data_msg;
    int actual_sender_id;
    while (ipc_receive_message(&actual_sender_id, &sensor_data_msg, -1) != 0) {
        printf("[AI Task] No sensor data yet, yielding...\n");
        sys_task_yield();
    }
    sensor_data_t* captured_data = (sensor_data_t*)sensor_data_msg.data_ptr;
    printf("[AI Task] Received sensor data (W:%d, H:%d, TS:%lld).\n",
           captured_data->width, captured_data->height, captured_data->timestamp);

    // Simulate AI processing and send frame to display driver
    holo_frame_t output_frame;
    output_frame.width = 640;
    output_frame.height = 480;
    output_frame.depth = 128;
    output_frame.hue_value = 550.0f;
    size_t pixel_data_size = output_frame.width * output_frame.height * output_frame.depth * 2;
    output_frame.pixel_data = (unsigned char*)malloc(pixel_data_size);
    // ... (AI processing logic)
    // For now, just fill with dummy data
    memset(output_frame.pixel_data, 255, pixel_data_size);

    // Send frame to display driver via syscall
    int result = syscall(SYS_RENDER_FRAME, &output_frame);
    if (result != 0) {
        printf("[AI Task] Failed to render frame, error %d\n", result);
    } else {
        printf("[AI Task] Frame rendered successfully.\n");
    }

    free(output_frame.pixel_data);
    printf("[AI Task] Done, yielding.\n");
    sys_task_yield();
}

void chameleon_ai_task(void* arg) {
    event_t ev;
        printf("[Chameleon AI Task] Running...\n");
        while (1) {
            float ambient_light = 0.5f;
            float intensity = 1.0f;
            float hue = 620.0f + (470.0f - 620.0f) * ambient_light;
            printf("[Chameleon AI Task] Computed hue: %.1fnm\n", hue);
            int ioctl_args[3] = {2, IOCTL_SET_DISPLAY_HUE, (int)hue};
            syscall(SYS_IOCTL, ioctl_args);
            sys_task_yield();
        }
    }

    // --- AI Prototype Function Stub ---
    float chameleon_prototype(float ambient_light, float intensity) {
        float min_hue = 620.0f;
        float max_hue = 470.0f;
        return min_hue + (max_hue - min_hue) * ambient_light;
    }

    // --- Chameleon AI Task ---
    void chameleon_ai_task(void* arg) {
        event_t ev;
        printf("[Chameleon AI Task] Starting, waiting for events...\n");
        while (1) {
            if (kernel_get_event(&ev, -1) == 0 && ev.type == EVENT_AMBIENT_LIGHT_DATA_READY) {
                float* ambient_light_ptr = (float*)ev.data;
                float ambient_light = *ambient_light_ptr;
                float intensity = 1.0f;
                float hue = chameleon_prototype(ambient_light, intensity);
                printf("[Chameleon AI Task] Ambient Light %.2f, Computed hue: %.1fnm\n", ambient_light, hue);
                int ioctl_args[3] = {2, IOCTL_SET_DISPLAY_HUE, (int)&hue};
                syscall(SYS_IOCTL, ioctl_args);
            }
            sys_task_yield();
        }
    }

    // --- HCI AI Task ---
    void hci_ai_task(void* arg) {
        event_t event;
        printf("[HCI AI Task] Starting, waiting for events...\n");
        while (1) {
            if (kernel_get_event(&event, -1) == 0 && event.type == EVENT_HCI_GESTURE_DETECTED) {
                printf("[HCI AI Task] Raw gesture detected, interpreting...\n");
                char* raw_gesture = (char*)event.data;
                char* interpreted_result = (strcmp(raw_gesture, "zoom") == 0) ? "ZOOM_OUT" : "SWIPE_LEFT";
                event_t interpreted_event = { .type = EVENT_INTERPRETED_HCI_GESTURE, .data = interpreted_result };
                kernel_post_event(&interpreted_event);
                printf("[HCI AI Task] Posted interpreted gesture: %s\n", interpreted_result);
            }
            sys_task_yield();
        }
    }

    // --- UI Manager Task ---
    void ui_manager_task(void* arg) {
        event_t event;
        printf("[UI Manager Task] Starting, waiting for events...\n");
        while (1) {
            if (kernel_get_event(&event, -1) == 0 && event.type == EVENT_INTERPRETED_HCI_GESTURE) {
                char* gesture = (char*)event.data;
                printf("[UI Manager Task] Received interpreted gesture: %s, updating holographic scene...\n", gesture);
                float hue_change = 500.0f;
                if (strcmp(gesture, "ZOOM_OUT") == 0) {
                    hue_change = 450.0f;
                }
                int ioctl_args[3] = {2, IOCTL_SET_DISPLAY_HUE, (int)&hue_change};
                syscall(SYS_IOCTL, ioctl_args);
            }
            sys_task_yield();
        }
    }

    // --- HCI AI Task ---
    void hci_ai_task(void* arg) {
        printf("[HCI AI Task] Running...\n");
        event_t event;
        while (1) {
            if (kernel_get_event(&event, -1) == 0 && event.type == EVENT_HCI_GESTURE_DETECTED) {
                printf("[HCI AI Task] Gesture detected, interpreting...\n");
                event_t interpreted_event = { .type = EVENT_INTERPRETED_HCI_GESTURE, .data = event.data };
                kernel_post_event(&interpreted_event);
                printf("[HCI AI Task] Posted interpreted gesture event.\n");
            }
            sys_task_yield();
        }
    }

    // --- UI Manager Task ---
    void ui_manager_task(void* arg) {
        printf("[UI Manager Task] Running...\n");
        event_t event;
        while (1) {
            if (kernel_get_event(&event, -1) == 0 && event.type == EVENT_INTERPRETED_HCI_GESTURE) {
                printf("[UI Manager Task] Received interpreted gesture, updating display...\n");
                int ioctl_args[3] = {2, IOCTL_SET_DISPLAY_HUE, (int)600.0f}; // Example: driver_id=2, cmd, hue
                syscall(SYS_IOCTL, ioctl_args);
            }
            sys_task_yield();
        }
    }

    // --- HCI AI Task ---
    void hci_ai_task(void* arg) {
        printf("[HCI AI Task] Running...\n");
        event_t event;
        while (1) {
            if (kernel_get_event(&event, -1) == 0 && event.type == EVENT_HCI_GESTURE_DETECTED) {
                printf("[HCI AI Task] Gesture detected, interpreting...\n");
                // Conceptual: Call Python AI model or stub
                // For simulation, just echo gesture type
                event_t interpreted_event = { .type = EVENT_INTERPRETED_HCI_GESTURE, .data = event.data };
                kernel_post_event(&interpreted_event);
                printf("[HCI AI Task] Posted interpreted gesture event.\n");
            }
            sys_task_yield();
        }
    }

    // --- UI Manager Task ---
    void ui_manager_task(void* arg) {
        printf("[UI Manager Task] Running...\n");
        event_t event;
        while (1) {
            if (kernel_get_event(&event, -1) == 0 && event.type == EVENT_INTERPRETED_HCI_GESTURE) {
                printf("[UI Manager Task] Received interpreted gesture, updating display...\n");
                float hue = 600.0f; // Example value
                syscall(SYS_IOCTL, &hue); // Conceptual: update display
            }
            sys_task_yield();
        }
    }
}

// --- Interrupt Handling ---
#define MAX_IRQS 8
void (*irq_handlers[MAX_IRQS])(void) = {0};

void register_interrupt_handler(int irq_num, void (*handler)(void)) {
    if (irq_num >= 0 && irq_num < MAX_IRQS) {
        irq_handlers[irq_num] = handler;
        printf("Registered handler for IRQ %d\n", irq_num);
    }
}

// --- Kernel Event Handling ---
void kernel_post_event(event_t* event) {
    int next_tail = (kernel_event_queue.tail + 1) % MAX_EVENTS;
    if (next_tail == kernel_event_queue.head) {
        printf("Kernel Event Queue full!\n");
        return;
    }
    kernel_event_queue.queue[kernel_event_queue.tail] = *event;
    kernel_event_queue.tail = next_tail;
    printf("Kernel: Event posted (type %d)\n", event->type);
}

int kernel_get_event(event_t* event_buffer, int timeout_ms) {
    if (kernel_event_queue.head == kernel_event_queue.tail) {
        return -1; // No event
    }
    *event_buffer = kernel_event_queue.queue[kernel_event_queue.head];
    kernel_event_queue.head = (kernel_event_queue.head + 1) % MAX_EVENTS;
    return 0;
}