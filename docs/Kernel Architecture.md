# Benitos Kernel - Modular Architecture

## Overview

The Benitos kernel is organized into a modular, hierarchical architecture where each subsystem is independently implemented and coordinated through a central kernel coordinator.

## Architecture Diagram

```
┌────────────────────────────────────────────────────────────┐
│                     KERNEL COORDINATOR                      │
│                    (core/kernel.c/.h)                       │
│  - Initialization & coordination of all subsystems          │
│  - Health monitoring and diagnostics                        │
│  - Module lifecycle management                              │
└───────────┬─────────────────────────────────────────────────┘
            │
    ┌───────┴───────────┬──────────────────┬──────────────┬──────────────┐
    │                   │                  │              │              │
    ▼                   ▼                  ▼              ▼              ▼
┌──────────┐    ┌──────────────┐    ┌──────────────┐ ┌────────────┐ ┌──────────────┐
│    MM    │    │     IPC      │    │  SCHEDULER   │ │  SPATIAL   │ │   SECURITY   │
│ MODULE   │    │   MODULE     │    │   MODULE     │ │  MODULE    │ │   MODULE     │
└──────────┘    └──────────────┘    └──────────────┘ └────────────┘ └──────────────┘
     │                │                     │              │              │
     ├─ kmalloc       ├─ Queues             ├─ Scheduler  ├─ Graph      ├─ Monitor
     ├─ kfree         ├─ Semaphores         ├─ AI Daemon  ├─ Objects    ├─ Access Control
     └─ Memory Mgmt   └─ Message Passing    └─ Context    └─ Queries    └─ Threat Detection
                                              Switch

    ┌────────────────────────┐
    │   DRIVERS MODULE       │
    ├────────────────────────┤
    ├─ Driver Registration   │
    ├─ Driver Lifecycle      │
    └─ Device Management     │
```

## Module Directory Structure

```
src/kernel/
├── core/
│   ├── kernel.h          # Main kernel coordinator
│   └── kernel.c          # Kernel implementation
├── mm/
│   ├── mm.h              # Memory management
│   └── mm.c              # Memory allocation/deallocation
├── ipc/
│   ├── ipc.h             # Inter-process communication
│   └── ipc.c             # Message queues & semaphores
├── scheduler/
│   ├── scheduler.h       # Task scheduler (existing)
│   ├── scheduler.c       # Scheduler implementation (existing)
│   ├── ai_daemon.h       # AI daemon (existing)
│   ├── ai_daemon.c       # AI implementation (existing)
│   ├── scheduler_module.h# Module coordinator
│   └── scheduler_module.c# Module implementation
├── spatial/
│   ├── spatial.h         # Spatial definitions (existing)
│   ├── space_graph.c     # Space graph (existing)
│   ├── object_manager.c  # Object manager (existing)
│   ├── spatial_module.h  # Module coordinator
│   └── spatial_module.c  # Module implementation
├── security/
│   ├── security_monitor.h     # Security monitor (existing)
│   ├── security_monitor.c     # Monitor implementation (existing)
│   ├── security_module.h      # Module coordinator
│   └── security_module.c      # Module implementation
└── drivers/
    ├── drivers_module.h  # Driver management
    └── drivers_module.c  # Driver coordination
```

## Module Descriptions

### Core Module (`core/kernel.c`)

**Responsibility:** Kernel initialization, coordination, and status management

**Key Functions:**
- `kernel_init()` - Initialize all subsystems
- `kernel_start()` - Start kernel operations
- `kernel_shutdown()` - Graceful shutdown
- `kernel_destroy()` - Cleanup and destroy
- `kernel_dump_all_stats()` - Diagnostic reporting

**Features:**
- Hierarchical initialization (MM → IPC → Scheduler → Spatial → Security → Drivers)
- Automatic cleanup on initialization failure
- Health check and diagnostic utilities

### MM Module (`mm/mm.c`)

**Responsibility:** Memory allocation and management

**Key Functions:**
- `mm_module_init()` - Initialize memory management
- `kmalloc()` - Allocate kernel memory
- `kfree()` - Free kernel memory
- `mm_get_stats()` - Get memory statistics

**Features:**
- 4MB default heap size (configurable)
- Block-based allocation tracking
- Memory statistics and usage reporting

### IPC Module (`ipc/ipc.c`)

**Responsibility:** Inter-process communication and synchronization

**Key Functions:**
- `ipc_queue_create()` - Create message queue
- `ipc_send_message()` - Send message to queue
- `ipc_receive_message()` - Receive message
- `ipc_semaphore_create()` - Create semaphore
- `ipc_semaphore_wait()` - P operation (decrement)
- `ipc_semaphore_signal()` - V operation (increment)
- `ipc_broadcast_message()` - Send to all queues

**Features:**
- Up to 32 message queues
- Up to 64 semaphores
- Queue size tracking
- Waiter counting for semaphores

### Scheduler Module (`scheduler/scheduler_module.c`)

**Responsibility:** Task scheduling and AI-driven optimization

**Sub-components:**
- **Scheduler** (`scheduler.h/c`) - Priority-based task scheduler
- **AI Daemon** (`ai_daemon.h/c`) - Machine learning optimization

**Key Functions:**
- `scheduler_module_init()` - Initialize scheduler and AI
- `scheduler_module_enable_ai()` - Enable AI optimization
- `scheduler_create_task()` - Create new task
- `scheduler_set_priority()` - Change task priority
- `scheduler_next_task()` - Select next task to run

**Features:**
- 32 priority levels (0-31)
- Context switch tracking
- Preemption support
- AI-driven optimization decisions
- CPU utilization monitoring

### Spatial Module (`spatial/spatial_module.c`)

**Responsibility:** Spatial awareness and object management

**Sub-components:**
- **Space Graph** (`space_graph.c`) - Hierarchical spatial indexing
- **Object Manager** (`object_manager.c`) - Object lifecycle

**Key Functions:**
- `spatial_module_init()` - Initialize spatial system
- `object_manager_create_object()` - Create spatial object
- `object_manager_query_nearby()` - Find nearby objects
- `spatial_get_relation()` - Determine object relationship

**Features:**
- 3D coordinate system
- Octree-like spatial indexing
- Distance calculation (Manhattan metric)
- Spatial relationship detection (ADJACENT, OVERLAPPING, CONTAINED, DISTANT)

### Security Module (`security/security_module.c`)

**Responsibility:** Security monitoring and threat detection

**Sub-components:**
- **Security Monitor** (`security_monitor.h/c`) - Main monitoring engine

**Key Functions:**
- `security_module_init()` - Initialize security monitoring
- `security_add_rule()` - Add access control policy
- `security_check_access()` - Enforce access control
- `security_detect_threat()` - Match threat signatures
- `security_detect_anomaly()` - Detect behavioral anomalies

**Features:**
- Access control policies (ALLOW, DENY, AUDIT, ALERT)
- Threat signature database
- Anomaly detection (Z-score based)
- Process behavior profiling
- Risk scoring (0-100)

### Drivers Module (`drivers/drivers_module.c`)

**Responsibility:** Driver registration and management

**Key Functions:**
- `drivers_module_register_driver()` - Register new driver
- `drivers_module_init_all()` - Initialize all drivers
- `drivers_module_cleanup_all()` - Cleanup all drivers
- `drivers_module_get_driver()` - Query driver by ID

**Features:**
- Support for multiple driver types
- Dynamic driver registration
- Lifecycle management (init/cleanup)
- Driver statistics and reporting

## Initialization Sequence

```
1. kernel_init()
   ├─ mm_module_init()        (Memory management)
   ├─ ipc_module_init()       (IPC/Message queues)
   ├─ scheduler_module_init() (Scheduler + AI)
   ├─ spatial_module_init()   (Spatial system)
   ├─ security_module_init()  (Security monitoring)
   └─ drivers_module_init()   (Driver framework)

2. kernel_start()
   ├─ scheduler_module_start()
   ├─ security_module_enable()
   └─ drivers_module_init_all()

3. kernel_shutdown()
   ├─ scheduler_module_stop()
   ├─ security_module_disable()
   └─ drivers_module_cleanup_all()

4. kernel_destroy()
   └─ Cleanup all modules in reverse order
```

## Design Principles

### 1. **Modularity**
- Each subsystem is independently developed and tested
- Clear module boundaries with well-defined interfaces
- Minimal inter-module coupling

### 2. **Hierarchical Organization**
- Core kernel coordinates all modules
- Modules can coordinate with other modules through get_* accessors
- Initialization order respects dependencies (MM first, Drivers last)

### 3. **Consistent API Pattern**
All modules follow this pattern:

```c
module_t *module_init(...);           // Initialize
int module_destroy(module_t *mod);    // Cleanup
int module_enable(module_t *mod);     // Start operations
int module_disable(module_t *mod);    // Stop operations
void module_dump_stats(module_t *mod);// Diagnostics
```

### 4. **Error Handling**
- Return -1 or NULL on failure
- NULL checks on all inputs
- Cascading cleanup on initialization failure
- Health check utilities for debugging

### 5. **Resource Management**
- All modules allocate resources during init
- Proper cleanup prevents memory leaks
- Statistics tracking for monitoring

## Usage Example

```c
#include "src/kernel/core/kernel.h"

int main() {
    /* Initialize kernel */
    kernel_t *kernel = kernel_init();
    if (!kernel) {
        printf("Kernel initialization failed\n");
        return 1;
    }
    
    /* Start kernel operations */
    if (kernel_start(kernel) != 0) {
        printf("Failed to start kernel\n");
        kernel_destroy(kernel);
        return 1;
    }
    
    /* Access individual modules */
    scheduler_module_t *sched = kernel_get_scheduler(kernel);
    spatial_module_t *spatial = kernel_get_spatial(kernel);
    security_module_t *sec = kernel_get_security(kernel);
    
    /* Create a task */
    uint32_t pid = scheduler_create_task(
        scheduler_module_get_scheduler(sched), 
        10  /* priority */
    );
    
    /* Create spatial object */
    uint32_t obj_id = object_manager_create_object(
        spatial_module_get_objects(spatial),
        SPATIAL_OBJ_SENSOR,
        (spatial_coord_t){100, 100, 0}
    );
    
    /* Add security rule */
    security_rule_t rule = {
        .type = AC_TYPE_SYSCALL,
        .policy = SEC_POLICY_ALLOW
    };
    security_add_rule(
        security_module_get_monitor(sec),
        &rule
    );
    
    /* Get diagnostics */
    kernel_dump_all_stats(kernel);
    
    /* Shutdown */
    kernel_shutdown(kernel);
    kernel_destroy(kernel);
    
    return 0;
}
```

## Compilation

```bash
# Compile all modules
gcc -c -Wall -std=c99 src/kernel/core/kernel.c
gcc -c -Wall -std=c99 src/kernel/mm/mm.c
gcc -c -Wall -std=c99 src/kernel/ipc/ipc.c
gcc -c -Wall -std=c99 src/kernel/scheduler/scheduler_module.c
gcc -c -Wall -std=c99 src/kernel/scheduler/scheduler.c
gcc -c -Wall -std=c99 src/kernel/scheduler/ai_daemon.c
gcc -c -Wall -std=c99 src/kernel/spatial/spatial_module.c
gcc -c -Wall -std=c99 src/kernel/spatial/space_graph.c
gcc -c -Wall -std=c99 src/kernel/spatial/object_manager.c
gcc -c -Wall -std=c99 src/kernel/security/security_module.c
gcc -c -Wall -std=c99 src/kernel/security/security_monitor.c
gcc -c -Wall -std=c99 src/kernel/drivers/drivers_module.c

# Link
gcc -o benitos_kernel *.o
```

## Benefits of Modular Architecture

1. **Maintainability** - Each module can be developed, tested, and debugged independently
2. **Scalability** - Easy to add new subsystems
3. **Flexibility** - Modules can be enabled/disabled dynamically
4. **Testability** - Unit tests per module
5. **Code Reuse** - Modules can be used in different kernel configurations
6. **Clear Responsibility** - No module overlap or confusion
7. **Documentation** - Each module is self-documented
8. **Performance** - Minimal overhead from coordination

## Future Enhancements

1. **Virtual Filesystem Module** - File abstraction layer
2. **Network Module** - Networking stack
3. **Power Management Module** - Power states and optimization
4. **Virtualization Module** - VM support
5. **Debugging Module** - Kernel debugger and profiler
6. **Logging Module** - Centralized kernel logging
7. **Clock Module** - Timekeeping and timer management
