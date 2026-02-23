# Benitos Spatial System - Quick Reference

## What is it?

A complete 3D spatial computing subsystem integrated into the Benitos kernel. Allows kernel and userland to create, manipulate, and query 3D objects efficiently.

## Quick Start

### Launch kernel with spatial support
```bash
make build
./benitos
# Output: [Kernel] [4/7] Spatial core (3D objects, octree indexing)...
```

### Interact with spatial objects
```bash
# Create temperature sensor at (1000, 2000, 500)
spatial_shell spawnobj sensor1 1000 2000 500 sensor

# Move it
spatial_shell movobj 1 1500 2500 1000

# List all objects
spatial_shell listobjs

# Find nearby objects within 1000mm radius
spatial_shell nearby 1 1000

# View spatial scene from above
spatial_shell viewspatial 100

# Delete an object
spatial_shell delobj 1
```

## How It Works

### 1. Kernel Startup

```
Kernel boot sequence initializes 7 modules:
  [1/7] Memory management
  [2/7] IPC message system
  [3/7] Scheduler with AI
  [4/7] Spatial core ← You are here
  [5/7] Security monitor
  [6/7] Drivers framework
  [7/7] AI daemon
```

### 2. Spatial Indexing

Objects are stored in an **octree** (8-way tree):

```
World (10m³)
  ├─ [Octant 0] (-5000 to 0, -5000 to 0, -5000 to 0)
  ├─ [Octant 1] (0 to +5000, -5000 to 0, -5000 to 0)
  ├─ ...
  └─ [Octant 7] (0 to +5000, 0 to +5000, 0 to +5000)

Each octant subdivides further (max 10 levels deep)
```

**Performance:** Finding nearby objects takes O(log n) time

### 3. Object Types

| Type | Use Case |
|------|----------|
| SENSOR | Input devices (temperature, motion, etc.) |
| ACTUATOR | Output devices (motors, heaters, lights) |
| DISPLAY | Visual output (screens, indicators) |
| CONTROLLER | Processing units (microcontroller, SoC) |
| PASSIVE | Static objects (furniture, walls) |

### 4. Spatial Queries

```c
// Find all objects within 1000mm
spatial_shell nearby <object_id> 1000

// Get current position
spatial_shell listobjs

// Define relationships
// ADJACENT: < 100mm apart
// OVERLAPPING: < 500mm apart
// DISTANT: ≥ 500mm apart
```

## Architecture

### Kernel Space
```
┌─────────────────────────────────────┐
│         Kernel Core (7 modules)      │
│  ┌──────────────────────────────┐   │
│  │   Spatial Subsystem          │   │
│  │  ┌──────────────────────┐    │   │
│  │  │  space_graph.c       │    │   │
│  │  │  (octree indexing)   │    │   │
│  │  └──────────────────────┘    │   │
│  │  ┌──────────────────────┐    │   │
│  │  │  object_manager.c    │    │   │
│  │  │  (lifecycle mgmt)    │    │   │
│  │  └──────────────────────┘    │   │
│  │  ┌──────────────────────┐    │   │
│  │  │  debug_renderer.c    │    │   │
│  │  │  (ASCII viz)         │    │   │
│  │  └──────────────────────┘    │   │
│  │  ┌──────────────────────┐    │   │
│  │  │  spatial_syscalls.c  │    │   │
│  │  │  (kernel interface)  │    │   │
│  │  └──────────────────────┘    │   │
│  └──────────────────────────────┘   │
│  ┌──────────────────────────────┐   │
│  │   AI Daemon                  │   │
│  │  (10ms decision interval)    │   │
│  └──────────────────────────────┘   │
└─────────────────────────────────────┘
            ↑
     Syscall interface (400-405)
            ↓
┌─────────────────────────────────────┐
│      Userland Applications           │
│  ┌──────────────────────────────┐   │
│  │  spatial_shell.c             │   │
│  │  Commands: spawnobj, movobj, │   │
│  │  delobj, listobjs, nearby,   │   │
│  │  viewspatial                 │   │
│  └──────────────────────────────┘   │
└─────────────────────────────────────┘
```

## Syscall Numbers

| Num | Operation | Purpose |
|-----|-----------|---------|
| 400 | spatial_create_object | Spawn new object |
| 401 | spatial_move_object | Change position |
| 402 | spatial_delete_object | Remove object |
| 403 | spatial_query_nearby | Find nearby objects |
| 404 | spatial_list_objects | List all objects |
| 405 | spatial_render_debug | ASCII visualization |

## AI Integration

The kernel's AI daemon monitors spatial workload:

```
Every 10ms:
  1. Check efficiency = cpu_ticks / memory_usage
  2. If efficiency > 100.0: boost task priority
  3. If efficiency < 10.0: reduce task priority
  4. Check for threats using Z-score anomaly detection
  5. Switch to DEFENSIVE mode if threats detected
```

**Modes:**
- DISABLED: No processing
- LEARNING: Collect data for 60 seconds
- OPTIMIZING: Active priority adjustment
- DEFENSIVE: Security threats detected
- AGGRESSIVE: High-load preemption

## Debug Visualization

```bash
spatial_shell viewspatial 100
```

Renders top-down view (looking down Z-axis):

```
┌────────────────────────────────┐
│ +  = above camera              │
│ *  = at camera depth           │
│ -  = below camera              │
│ ^  = far above (Z > 500mm)     │
│ v  = far below (Z < -500mm)    │
│                                │
│    +        sensor (above)     │
│        *    heater (at depth)  │
│                                │
│    -        wall (below)       │
└────────────────────────────────┘
Zoom: 100% (use viewspatial N for different zoom)
```

## Code Organization

```
benitos/
├── src/kernel/
│   ├── core/
│   │   └── kernel.c (7-phase boot)
│   ├── spatial/
│   │   ├── space_graph.c (octree)
│   │   ├── object_manager.c (objects)
│   │   ├── debug_renderer.c (ASCII viz)
│   │   └── spatial_syscalls.c (syscalls)
│   └── ai_daemon.c (intelligent scheduler)
├── userland/
│   └── spatial_shell.c (CLI utility)
├── docs/
│   └── Spatial Kernel Implementation.md
└── include/
    └── spatial.h (definitions)
```

## Performance Tips

1. **Keep radius small:** Queries check fewer nodes
2. **Batch operations:** Multiple creates are cheaper than scattered
3. **Monitor AI daemon:** Check OPTIMIZING mode is active
4. **Use appropriate types:** Helps debug and optimize
5. **Visualize scenes:** View before/after moves

## Troubleshooting

### Kernel crashes during boot
- Check memory allocation in kernel.c [1/7]
- Verify space_graph bounds are correct (±5000mm)

### Object creation fails
- Check coordinates are within ±5000mm
- Verify object type is valid (0-5)
- Check name is not empty

### Queries return no results
- Check radius is large enough (query is strict AABB)
- Verify objects exist with listobjs
- Remember: includes bounding box, not sphere

### ASCII view shows nothing
- Check objects exist (listobjs)
- Try larger zoom (viewspatial 200)
- Verify objects are near origin (0,0,0)

## Example Application

```bash
#!/bin/bash

# Create a room with sensors and controllers

# Spawn temperature sensors
spatial_shell spawnobj temp_nw 0 0 1000 sensor
spatial_shell spawnobj temp_ne 5000 0 1000 sensor
spatial_shell spawnobj temp_sw 0 5000 1000 sensor
spatial_shell spawnobj temp_se 5000 5000 1000 sensor

# Spawn heating actuators
spatial_shell spawnobj heater_central 2500 2500 500 actuator

# Spawn central controller
spatial_shell spawnobj room_controller 2500 2500 2000 controller

# Query nearby sensors for controller
spatial_shell nearby 3 5000

# View room layout
spatial_shell viewspatial 80

# Move heater if needed
spatial_shell movobj 5 2500 2500 700

# List final configuration
spatial_shell listobjs
```

## Further Reading

- **Architecture:** docs/Spatial Kernel Implementation.md
- **AI Details:** src/kernel/ai_daemon.c (comments)
- **Octree Algorithm:** src/kernel/spatial/space_graph.c (comments)
- **Shell Commands:** userland/spatial_shell.c (help text)

---

**Ready to go 3D!** Start by running:
```bash
spatial_shell help
```
