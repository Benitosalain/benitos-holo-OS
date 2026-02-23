/*
 * spatial.h - Spatial Operating System Core Definitions
 *
 * This header provides the core definitions for the spatial module,
 * which implements a spatial operating system with spatial awareness,
 * object management, and spatial-based syscalls.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_SPATIAL_H__
#define __KERNEL_SPATIAL_H__

#include <stdint.h>
#include <stddef.h>

/* Maximum number of objects in spatial environment */
#define SPATIAL_MAX_OBJECTS		1024

/* Maximum number of spatial nodes in graph */
#define SPATIAL_MAX_NODES		512

/* Spatial coordinate precision (fixed point) */
#define SPATIAL_COORD_SCALE		1000

/* Spatial relationship types */
typedef enum {
	SPATIAL_REL_ADJACENT,		/* Objects are adjacent */
	SPATIAL_REL_OVERLAPPING,	/* Objects overlap */
	SPATIAL_REL_CONTAINED,		/* One object contains another */
	SPATIAL_REL_DISTANT,		/* Objects are distant */
	SPATIAL_REL_UNDEFINED,		/* No defined relationship */
} spatial_relation_t;

/* Spatial object types */
typedef enum {
	SPATIAL_OBJ_SENSOR,		/* Sensor object */
	SPATIAL_OBJ_ACTUATOR,		/* Actuator object */
	SPATIAL_OBJ_DISPLAY,		/* Display object */
	SPATIAL_OBJ_CONTAINER,		/* Container region */
	SPATIAL_OBJ_ZONE,		/* Spatial zone */
	SPATIAL_OBJ_DEVICE,		/* Generic device */
	SPATIAL_OBJ_CUSTOM,		/* Custom type */
} spatial_object_type_t;

/* 3D Spatial coordinates */
typedef struct {
	int32_t x;			/* X coordinate */
	int32_t y;			/* Y coordinate */
	int32_t z;			/* Z coordinate */
} spatial_coord_t;

/* Spatial bounds/region */
typedef struct {
	spatial_coord_t min;		/* Minimum corner */
	spatial_coord_t max;		/* Maximum corner */
} spatial_bounds_t;

/* Spatial object metadata */
typedef struct {
	uint32_t id;			/* Unique object identifier */
	spatial_object_type_t type;	/* Object type */
	spatial_coord_t position;	/* Current position */
	spatial_bounds_t bounds;	/* Object bounds */
	uint32_t properties;		/* Custom properties bitmask */
	void *data;			/* Opaque data pointer */
	uint32_t data_size;		/* Size of data */
} spatial_object_t;

/* Space graph node */
typedef struct spatial_node {
	uint32_t id;			/* Node identifier */
	spatial_bounds_t region;	/* Region covered by node */
	spatial_object_t **objects;	/* Objects in this node */
	uint32_t object_count;		/* Number of objects */
	struct spatial_node *parent;	/* Parent node */
	struct spatial_node **children;	/* Child nodes */
	uint32_t child_count;		/* Number of children */
	uint32_t depth;			/* Depth in tree */
} spatial_node_t;

/* Space graph structure */
typedef struct {
	spatial_node_t *root;		/* Root node of spatial tree */
	uint32_t node_count;		/* Total nodes */
	uint32_t max_depth;		/* Maximum tree depth */
	spatial_bounds_t bounds;	/* Total spatial bounds */
} space_graph_t;

/* Object manager context */
typedef struct {
	spatial_object_t **objects;	/* All managed objects */
	uint32_t object_count;		/* Number of objects */
	space_graph_t *graph;		/* Associated space graph */
	uint32_t next_object_id;	/* Next object ID to assign */
} object_manager_t;

/* Function declarations */

/* Space Graph Operations */
space_graph_t *space_graph_create(spatial_bounds_t bounds, uint32_t max_depth);
int space_graph_destroy(space_graph_t *graph);
int space_graph_insert_node(space_graph_t *graph, spatial_node_t *node);
spatial_node_t *space_graph_find_node(space_graph_t *graph, spatial_coord_t pos);
int space_graph_query_region(space_graph_t *graph, spatial_bounds_t bounds,
			     spatial_object_t **results, uint32_t *count);

/* Object Manager Operations */
object_manager_t *object_manager_create(space_graph_t *graph);
int object_manager_destroy(object_manager_t *mgr);
uint32_t object_manager_create_object(object_manager_t *mgr,
				      spatial_object_type_t type,
				      spatial_coord_t position);
int object_manager_update_position(object_manager_t *mgr, uint32_t obj_id,
				   spatial_coord_t new_pos);
int object_manager_delete_object(object_manager_t *mgr, uint32_t obj_id);
spatial_object_t *object_manager_get_object(object_manager_t *mgr, uint32_t obj_id);
int object_manager_query_nearby(object_manager_t *mgr, uint32_t obj_id,
				int32_t radius, spatial_object_t **results,
				uint32_t *count);

/* Spatial relationship queries */
spatial_relation_t spatial_get_relation(spatial_object_t *obj1,
					spatial_object_t *obj2);
int32_t spatial_distance(spatial_coord_t pos1, spatial_coord_t pos2);

#endif /* __KERNEL_SPATIAL_H__ */
