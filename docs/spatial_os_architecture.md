# Benitos Spatial Operating System - Architecture

## 1. Overview

**Benitos-OS** is an experimental AI-native spatial computing operating system designed for post-smartphone holographic devices. Unlike traditional operating systems built for 2D desktop or mobile paradigms, Benitos treats 3D space as a first-class kernel primitive.

### Vision Statement
> "Building the OS for holographic era computing, where spatial awareness and AI-driven optimization are core, not bolt-on features."

### Design Philosophy
- **Spatial-First**: 3D positioning and spatial relationships are kernel-level concepts
- **AI-Native**: Machine learning and adaptive behavior embedded in core scheduling and security
- **Modular Architecture**: Clear separation of concerns enabling independent evolution
- **Microkernel Principles**: IPC-based communication between modules for flexibility and stability
- **Developer-Friendly**: Simple C APIs for building spatial applications

## 2. Architecture Overview

### Kernel Structure (7 Modules)

```
┌─────────────────────────────────────────────────────┐
│              APPLICATION LAYER                       │
│ (Spatial UI, Games, Productivity Apps, Services)    │
├─────────────────────────────────────────────────────┤
│                  SPATIAL SDK                         │
│     (Developer APIs: spawnObject, moveObject, etc.)  │
├─────────────────────────────────────────────────────┤
│                 KERNEL CORE                          │
│    (Central coordinator, initialization, stats)     │
├──────────┬──────────┬──────────┬─────────┬──────────┤
│    MM    │   IPC    │ Scheduler│ Spatial │ Security │
│  Memory  │ Message  │  Coord   │ Core    │ Monitor  │
│ Manager  │  Passing │          │         │          │
├──────────┴──────────┴──────────┴─────────┴──────────┤
│                 DRIVERS LAYER                        │
│   (Display, Sensors, Input Devices, Storage)        │
├─────────────────────────────────────────────────────┤
│              HARDWARE ABSTRACTION                    │
│     (CPU, Memory, GPU, Display, Sensors)            │
└─────────────────────────────────────────────────────┘
```

### Module Details

#### 1. Core Kernel (`src/kernel/core/kernel.c`)
- **Responsibility**: Central coordinator, subsystem initialization, unified statistics
- **Interfaces**: `kernel_init()`, `kernel_destroy()`, `kernel_dump_all_stats()`
- **Initialization Order**: MM → IPC → Scheduler → Spatial → Security → Drivers
- **Status**: ~450 lines, fully implemented

#### 2. Memory Manager (`src/kernel/mm/mm.c`)
- **Responsibility**: Kernel memory allocation and tracking
- **Features**: 
  - `kmalloc()` / `kfree()` abstractions
  - Memory statistics (allocated, freed, peak usage)
  - Configurable heap size (default 4MB)
- **Dependencies**: stdlib.h for underlying malloc/free
- **Status**: ~200 lines, production-ready

#### 3. IPC Module (`src/kernel/ipc/ipc.c`)
- **Responsibility**: Inter-module communication (microkernel style)
- **Features**:
  - 32 message queues (FIFO, max 256 messages each)
  - 64 semaphores (binary and counting)
  - Broadcast capability for multi-recipient messages
  - P/V operations for synchronization
- **Message Format**: 256 bytes max payload
- **Status**: ~400 lines, tested with demo communication

#### 4. Scheduler Module (`src/kernel/scheduler/scheduler_module.c`)
- **Responsibility**: Coordinate task scheduling and AI-driven optimization
- **Components**:
  - **Task Scheduler** (`src/kernel/scheduler.c`): 32-level priority scheduler
    - Priority levels 0-31 (0=highest, 31=lowest)
    - Round-robin within same priority
    - Ready queue per priority level
  - **AI Daemon** (`src/kernel/ai_daemon.c`): Machine learning task optimizer
    - 5 operational modes: DISABLED, LEARNING, OPTIMIZING, DEFENSIVE, AGGRESSIVE
    - Collects task metrics: CPU cycles, memory, context switches
    - Predicts optimal priority adjustments
    - Anomaly detection for misbehaving tasks
- **Status**: Full integration complete

#### 5. Spatial Module (`src/kernel/spatial/spatial_module.c`)
- **Responsibility**: 3D spatial awareness and object management
- **Components**:
  - **Space Graph** (`src/kernel/spatial/space_graph.c`): Hierarchical octree-based spatial indexing
    - Divides 3D space into 8 octants recursively
    - O(log n) spatial queries
    - Tracks spatial relationships between objects
  - **Object Manager** (`src/kernel/spatial/object_manager.c`): Lifecycle and queries
    - Create/destroy spatial objects
    - Position tracking and updates
    - Proximity queries (objects within radius)
    - Relationship detection (ADJACENT, OVERLAPPING, CONTAINED, DISTANT)
- **Spatial Coordinates**: Floating-point (x, y, z) in world space
- **Status**: ~1000 lines combined, fully functional

#### 6. Security Module (`src/kernel/security/security_module.c`)
- **Responsibility**: Threat detection and access control
- **Features**:
  - **Access Control**: ALLOW, DENY, AUDIT, ALERT policies
  - **Threat Database**: Signature-based threat matching
  - **Anomaly Detection**: Z-score statistical analysis
  - **Behavior Profiling**: Per-process behavior tracking
  - **Risk Scoring**: Composite threat level calculation
  - **Threat Levels**: SAFE, CAUTION, WARNING, CRITICAL
- **Monitoring**: System calls, file access, network I/O, process creation
- **Status**: ~600 lines, real-time threat analysis

#### 7. Drivers Module (`src/kernel/drivers/drivers_module.c`)
- **Responsibility**: Dynamic driver management and device coordination
- **Features**:
  - Register/unregister drivers dynamically
  - Up to 16 simultaneous drivers supported
  - Driver lifecycle: INIT → ENABLED → DISABLED → CLEANUP
  - Unified device access patterns
- **Driver Types**: Display, Sensors, Input, Storage, Network
- **Status**: ~300 lines, extensible framework

## 3. Spatial Computing Paradigm

### 3D Coordinate System
- **Origin**: Center of user's personal space (typically head position)
- **Axes**:
  - **X**: Left (-) to Right (+)
  - **Y**: Down (-) to Up (+)
  - **Z**: Back (-) to Front (+) (towards user)
- **Units**: Meters (1.0 = arm's reach, ~70cm)

### Spatial Relationships
Benitos detects and manages 4 fundamental spatial relationships:

1. **ADJACENT**: Objects touching or very close
   - Distance: 0 to 0.1 meters
   - Use case: Touching widgets, physical interaction

2. **OVERLAPPING**: Objects partially intersecting
   - Distance: 0.1 to 0.5 meters
   - Use case: Overlapping windows, partial occlusion

3. **CONTAINED**: One object inside another
   - Hierarchical containment (bounding volume)
   - Use case: Windows containing widgets

4. **DISTANT**: Objects far apart
   - Distance: > 0.5 meters
   - Use case: Separate applications in user's space

### Octree-Based Spatial Indexing

The Space Graph implements an octree structure:
```
                        Root (8 octants)
                            |
        ┌───┬───┬───┬───┬───┬───┬───┬───┐
        │ 0 │ 1 │ 2 │ 3 │ 4 │ 5 │ 6 │ 7 │
        └───┴───┴───┴───┴───┴───┴───┴───┘
         /         |         \
       octants   further    subdivisions...
      subdivide   subdivide
```

**Benefits**:
- O(log n) spatial queries (vs O(n) linear search)
- Efficient radius searches (gather nearby octants)
- Natural fit for 3D bounded regions
- Cache-friendly traversal

## 4. AI Kernel Daemon

### Overview
Unlike traditional kernels with fixed scheduling algorithms, Benitos includes an ML subsystem that learns workload patterns and adapts task priorities dynamically.

### 5 Operational Modes

#### 1. DISABLED
- AI daemon inactive
- Traditional fixed-priority scheduling
- Minimal CPU overhead
- Use: Testing, performance baselining

#### 2. LEARNING
- Collects task metrics without modifying priorities
- Builds profile of task behavior:
  - CPU time consumption
  - Memory allocation patterns
  - I/O access frequency
  - Context switch count
- Duration: First 30-60 seconds of workload
- Use: Initial deployment, unknown workloads

#### 3. OPTIMIZING
- Active priority adjustment based on learned patterns
- Promotes high-priority tasks with good SLA compliance
- Demotes tasks showing degrading performance
- Balances latency and throughput
- Use: Steady-state normal operation

#### 4. DEFENSIVE
- Activated by security anomalies
- Prioritizes security-related tasks (monitoring, audit)
- Deprioritizes suspicious processes
- Aggressive anomaly detection
- Use: Security incidents, suspicious activity

#### 5. AGGRESSIVE
- Activated during extreme load
- Preempts low-priority tasks frequently
- Kernel takes priority over user space
- Fast response to critical events
- Use: System under stress, emergency conditions

### Task Metrics Collected
```c
struct task_metrics {
    uint64_t cpu_cycles;          // Total CPU time
    uint64_t memory_peak;         // Peak memory usage
    uint32_t context_switches;    // Times scheduled out
    uint32_t io_operations;       // I/O count
    uint64_t last_update;         // Last metric refresh
    float confidence;             // Prediction confidence
};
```

### Optimization Algorithm
1. Collect metrics every 10ms
2. Calculate task efficiency: `cpu_time / memory_usage`
3. Compare to baseline
4. Predict next priority using exponential weighted moving average
5. Apply priority adjustment (max ±1 level per decision)
6. Validate against system stability metrics

## 5. Security Architecture

### Threat Detection Pipeline
```
Syscall Monitor → Access Control → Behavior Profiler → Risk Scorer
     ↓                ↓                     ↓              ↓
  Log event      Check policies       Track patterns  Calculate score
                Audit rules           Statistical     Assign level
                Alert on DENY         analysis        (SAFE/CAUTION/
                                                       WARNING/CRITICAL)
```

### Access Control Policy Example
```c
benitos_policy_t policy = {
    .subject = "calculator",           // app name
    .action = BENITOS_ACTION_OPEN_FILE,
    .resource = "/tmp/*",
    .policy = BENITOS_POLICY_AUDIT,    // Log but allow
};
```

### Anomaly Detection: Z-Score Method
```
Z-score = (value - mean) / standard_deviation

Z > 2.0  : CAUTION (95% confidence anomaly)
Z > 3.0  : WARNING (99.7% confidence anomaly)
Z > 4.0  : CRITICAL (99.99% confidence anomaly)
```

Example: Task suddenly allocating 10x normal memory triggers CRITICAL alert.

### Threat Level Escalation
- **SAFE**: No threats detected
- **CAUTION**: One minor anomaly
- **WARNING**: Multiple anomalies or one major anomaly
- **CRITICAL**: Signature match or multiple major anomalies

## 6. IPC Communication Architecture

### Message Queue Design
- **Count**: 32 queues (0-31)
- **Capacity**: 256 messages per queue
- **Message Size**: Fixed 256 bytes
- **Behavior**: FIFO order, blocking operations

### Semaphore Operations
- **Count**: 64 semaphores (0-63)
- **Types**: Binary and counting
- **Operations**:
  - P() / wait(): Decrement (block if ≤ 0)
  - V() / signal(): Increment (wake one waiter)

### Broadcast Communication
```c
/* Send to all listeners on channel */
ipc_broadcast(queue_id, &message, length);

/* All threads waiting on queue_id receive copy */
```

### Example: Inter-module Synchronization
```c
/* Module A: Wait for module B to initialize */
ipc_semaphore_p(init_sem);     /* Block until B signals */

/* Module B: Signal when ready */
ipc_semaphore_v(init_sem);     /* Wake A */
```

## 7. Memory Management Strategy

### Heap Organization
- **Total**: Configurable (default 4MB)
- **Tracking**: Allocated, freed, peak usage
- **Stats**: Available in real-time via kernel interface

### Memory Zones
- **Kernel**: Fixed allocation for subsystems
- **Objects**: Spatial objects, task structures
- **Buffers**: Message queues, temporary allocations

### Garbage Collection Strategy
Currently: Reference counting and explicit `kfree()`.
Future: Generational collector for user space.

## 8. Developer Experience: Spatial SDK

### Simple API Examples

**Creating Spatial Objects:**
```c
BentitosApp *app = Benitos_initApp("MyApp");
BentitosVector3 pos = {0.0f, 1.5f, 0.5f};
BentitosObject *window = Benitos_spawnObject(app, 
                                              BENITOS_OBJ_WINDOW,
                                              "MainWindow",
                                              pos);
```

**Spatial Queries:**
```c
BentitosVector3 search_pos = {0.0f, 0.0f, 0.0f};
BentitosObject *nearby[10];
int count = Benitos_queryNearby(app, search_pos, 5.0f, nearby, 10);
```

**Input Handling:**
```c
void on_gesture(const char *gesture, void *app) {
    if (strcmp(gesture, "pinch") == 0) {
        printf("User pinched to zoom\n");
    }
}

Benitos_onGesture(app, on_gesture, app);
```

## 9. Differentiators vs Traditional OSes

| Feature | Traditional | Benitos |
|---------|-----------|---------|
| Spatial Model | Flat (2D) | 3D native |
| AI Integration | None | Core kernel |
| Primary Paradigm | Windowing | Object positioning |
| Scheduler | Fixed algorithm | ML-adaptive |
| Security | Rule-based | ML anomaly + rules |
| IPC | RPC-heavy | Message passing |
| Target Devices | PC, phone | Holographic, spatial |

## 10. Performance Characteristics

### Spatial Query Complexity
- **Linear search**: O(n)
- **Octree search**: O(log n) with pruning
- **Typical case**: 8-16 octree levels, 100+ objects = 0.1-1ms queries

### Scheduling Overhead
- **Traditional**: O(n) to find next ready task
- **Priority levels**: O(1) amortized (32 levels)
- **AI evaluation**: ~0.5ms per decision cycle

### Memory Footprint
- **Kernel**: ~512KB base
- **Spatial objects**: 128 bytes per object
- **AI metrics**: 64 bytes per tracked task

## 11. Roadmap

### Phase 1: Core (Current)
✅ Modular architecture
✅ Spatial computing primitive
✅ AI-driven scheduling
✅ Security monitoring
✅ Spatial SDK

### Phase 2: Polish
🔄 Multi-window rendering
🔄 Gesture recognition
🔄 Voice command processing
🔄 Particle effects

### Phase 3: Ecosystem
⏳ Application marketplace
⏳ Developer tools
⏳ Telemetry & analytics
⏳ Hardware optimization

### Phase 4: Holographic
⏳ HoloLens integration
⏳ Magic Leap support
⏳ AR cloud backend
⏳ Multi-user spatial sharing

## 12. Getting Started

For developers:
1. Include `lib/spatial_sdk/spatial.h`
2. Link against `lib/spatial_sdk/spatial.c`
3. Call `Benitos_initApp("YourApp")`
4. Use `Benitos_spawnObject()` and spatial queries
5. See [Spatial SDK documentation](./spatial_sdk_tutorial.md)

For contributors:
1. Review modular kernel architecture
2. Choose subsystem to enhance
3. Maintain consistent interfaces
4. Submit pull requests with tests

## References
- Linux Kernel Architecture (for design patterns)
- Octree spatial indexing papers
- ML task scheduling research
- Z-score anomaly detection methods
