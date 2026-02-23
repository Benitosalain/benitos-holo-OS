# Spatial Module Design Documentation

## Overview

The Spatial Module is a core subsystem of the Benitos kernel that implements a **Spatial Operating System** with awareness of object locations, relationships, and proximity. It provides efficient spatial queries, object management, and a hierarchical spatial graph for organizing entities in a multi-dimensional space.

## Architecture

### Core Components

#### 1. **Space Graph** (`space_graph.c`)
Hierarchical spatial data structure organizing objects into an octree-like structure for efficient spatial queries.

- **Node-based organization**: Divides space into recursive regions
- **Logarithmic query complexity**: O(log n) for spatial lookups
- **Configurable depth**: Supports adjustable tree depth (max 32 levels)
- **Region-based queries**: Fast region intersection queries

Key Data Structures:
```c
space_graph_t          /* Root graph container */
spatial_node_t         /* Individual spatial node */
spatial_bounds_t       /* Axis-aligned bounding box */
```

#### 2. **Object Manager** (`object_manager.c`)
Manages lifecycle and properties of spatial objects. Tracks all objects and integrates with space graph.

- **Object creation/deletion**: Allocate unique IDs
- **Position updates**: Track dynamic object movement
- **Spatial relationships**: Calculate distance and proximity
- **Query support**: Find nearby or region-intersecting objects

Key Data Structures:
```c
object_manager_t       /* Manager context */
spatial_object_t       /* Individual object metadata */
```

#### 3. **Spatial Syscalls** (`spatial_syscalls.h`)
System call interface for user-space access to spatial operations.

## Data Types

### Coordinates and Regions

```c
/* 3D point in space */
typedef struct {
    int32_t x, y, z;
} spatial_coord_t;

/* Axis-aligned bounding region */
typedef struct {
    spatial_coord_t min;    /* Minimum corner */
    spatial_coord_t max;    /* Maximum corner */
} spatial_bounds_t;
```

### Object Types

```c
enum {
    SPATIAL_OBJ_SENSOR     /* Environmental sensor */
    SPATIAL_OBJ_ACTUATOR   /* Actuator device */
    SPATIAL_OBJ_DISPLAY    /* Display/output */
    SPATIAL_OBJ_CONTAINER  /* Physical container */
    SPATIAL_OBJ_ZONE       /* Spatial zone/region */
    SPATIAL_OBJ_DEVICE     /* Generic device */
    SPATIAL_OBJ_CUSTOM     /* User-defined type */
}
```

### Spatial Relationships

Objects can have the following relationships:

| Relation | Meaning | Distance |
|----------|---------|----------|
| `ADJACENT` | Next to each other | < 100 units |
| `OVERLAPPING` | Same position | = 0 units |
| `CONTAINED` | Nearby | 100-500 units |
| `DISTANT` | Far apart | > 500 units |
| `UNDEFINED` | No relation | N/A |

## API Reference

### Space Graph Operations

#### `space_graph_t *space_graph_create(spatial_bounds_t bounds, uint32_t max_depth)`
Creates a new spatial graph with specified bounds and maximum tree depth.

**Parameters:**
- `bounds`: Total spatial extent
- `max_depth`: Maximum tree depth (0-32)

**Returns:** Graph pointer or NULL on failure

**Example:**
```c
spatial_bounds_t bounds = {
    .min = {0, 0, 0},
    .max = {1000, 1000, 1000}
};
space_graph_t *graph = space_graph_create(bounds, 8);
```

#### `int space_graph_destroy(space_graph_t *graph)`
Destroys spatial graph and releases all resources.

#### `spatial_node_t *space_graph_find_node(space_graph_t *graph, spatial_coord_t pos)`
Finds the leaf node containing the given coordinate.

#### `int space_graph_query_region(space_graph_t *graph, spatial_bounds_t bounds, spatial_object_t **results, uint32_t *count)`
Queries all objects intersecting a region.

### Object Manager Operations

#### `object_manager_t *object_manager_create(space_graph_t *graph)`
Creates an object manager associated with a space graph.

#### `uint32_t object_manager_create_object(object_manager_t *mgr, spatial_object_type_t type, spatial_coord_t position)`
Creates a new spatial object.

**Returns:** Unique object ID (0 = failure)

**Example:**
```c
spatial_coord_t pos = {100, 200, 300};
uint32_t sensor_id = object_manager_create_object(mgr, SPATIAL_OBJ_SENSOR, pos);
```

#### `int object_manager_update_position(object_manager_t *mgr, uint32_t obj_id, spatial_coord_t new_pos)`
Updates an object's position (for mobile objects).

#### `int object_manager_delete_object(object_manager_t *mgr, uint32_t obj_id)`
Removes an object from the system.

#### `spatial_object_t *object_manager_get_object(object_manager_t *mgr, uint32_t obj_id)`
Retrieves object metadata by ID.

#### `int object_manager_query_nearby(object_manager_t *mgr, uint32_t obj_id, int32_t radius, spatial_object_t **results, uint32_t *count)`
Finds all objects within a radius of a given object.

**Example:**
```c
spatial_object_t *nearby[SPATIAL_MAX_OBJECTS];
uint32_t count;
object_manager_query_nearby(mgr, sensor_id, 200, nearby, &count);
printf("Found %u nearby objects\n", count);
```

### Spatial Relationship Queries

#### `spatial_relation_t spatial_get_relation(spatial_object_t *obj1, spatial_object_t *obj2)`
Determines the spatial relationship between two objects.

**Returns:** One of ADJACENT, OVERLAPPING, CONTAINED, DISTANT, UNDEFINED

#### `int32_t spatial_distance(spatial_coord_t pos1, spatial_coord_t pos2)`
Calculates Manhattan distance between two positions.

## System Calls

### Object Management Syscalls

#### `SYSCALL_SPATIAL_CREATE_OBJ`
Create a new spatial object from user space.

**Arguments:** `spatial_create_args_t`
**Returns:** Object ID

#### `SYSCALL_SPATIAL_DELETE_OBJ`
Delete an object from user space.

**Arguments:** Object ID
**Returns:** 0 on success, -1 on failure

#### `SYSCALL_SPATIAL_UPDATE_POS`
Update object position from user space.

**Arguments:** `spatial_update_pos_args_t`
**Returns:** 0 on success, -1 on failure

### Query Syscalls

#### `SYSCALL_SPATIAL_QUERY_NEARBY`
Query objects near a given object.

**Arguments:** `spatial_query_nearby_args_t`
**Returns:** Array of `spatial_query_result_t` structures

#### `SYSCALL_SPATIAL_QUERY_REGION`
Query objects in a spatial region.

**Arguments:** `spatial_query_region_args_t`
**Returns:** Array of `spatial_query_result_t` structures

#### `SYSCALL_SPATIAL_GET_RELATION`
Get relationship between two objects.

**Arguments:** `spatial_get_relation_args_t`
**Returns:** Relationship type (0-4)

## Configuration

Default constants (in `spatial.h`):

```c
SPATIAL_MAX_OBJECTS        1024    /* Maximum objects in system */
SPATIAL_MAX_NODES          512     /* Maximum graph nodes */
SPATIAL_COORD_SCALE        1000    /* Coordinate fixed-point scale */
```

## Integration with Kernel

### Initialization
```c
/* In kernel.c or main initialization */
spatial_bounds_t world_bounds = {
    .min = {0, 0, 0},
    .max = {10000, 10000, 10000}
};
space_graph_t *spatial_graph = space_graph_create(world_bounds, 10);
object_manager_t *spatial_objects = object_manager_create(spatial_graph);
```

### With Ambient Sensor Driver
Objects created in the spatial system can map to physical devices:

```c
/* When ambient sensor is initialized */
uint32_t sensor_id = object_manager_create_object(
    spatial_objects,
    SPATIAL_OBJ_SENSOR,
    (spatial_coord_t){512, 512, 0}
);
```

## Performance Characteristics

| Operation | Complexity | Notes |
|-----------|-----------|-------|
| Create Object | O(1) | Constant time allocation |
| Delete Object | O(1) | Swap with last element |
| Update Position | O(log n) | Graph node traversal |
| Query Nearby | O(n) | Linear search (can be optimized) |
| Query Region | O(log n + k) | k = results returned |
| Find Node | O(log n) | Tree traversal |

## Future Enhancements

1. **Spatial Indexing Optimization**: Implement proper octree subdivisions
2. **Event System**: Proximity-based event triggering
3. **Zone Management**: Named spatial zones with properties
4. **Multi-threading**: Thread-safe spatial queries
5. **Persistence**: Save/load spatial configurations
6. **Visualization**: Integration with display driver for spatial visualization
7. **AI Integration**: Use spatial graph for AI decision making

## Coding Style

Follows Linux kernel coding style (LKCS):
- K&R indentation (tabs, 8 spaces)
- CamelCase for types
- snake_case for functions and variables
- Comprehensive comments for non-obvious code
- `/* */` style comments only
- 80-character line limit
- Standard C99 compliance

## Testing

Create test programs in a `tests/` directory:
```c
/* test_spatial.c */
#include "spatial.h"

int main() {
    spatial_bounds_t bounds = {{0,0,0}, {1000,1000,1000}};
    space_graph_t *graph = space_graph_create(bounds, 8);
    object_manager_t *mgr = object_manager_create(graph);
    
    /* Create test objects */
    uint32_t obj1 = object_manager_create_object(mgr, SPATIAL_OBJ_SENSOR, (spatial_coord_t){100,100,100});
    uint32_t obj2 = object_manager_create_object(mgr, SPATIAL_OBJ_SENSOR, (spatial_coord_t){150,150,150});
    
    /* Test queries */
    spatial_object_t *results[SPATIAL_MAX_OBJECTS];
    uint32_t count;
    object_manager_query_nearby(mgr, obj1, 100, results, &count);
    
    printf("Query found %u nearby objects\n", count);
    
    object_manager_destroy(mgr);
    space_graph_destroy(graph);
    return 0;
}
```

## References

- Linux Kernel Coding Style: https://www.kernel.org/doc/html/latest/process/coding-style.html
- Spatial Data Structures: Octrees, BVH, KD-Trees
- Kernel Architecture: See `docs/Kernel design spec.md`
