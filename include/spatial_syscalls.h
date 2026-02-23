/*
 * spatial_syscalls.h - Spatial System Call Definitions
 *
 * Defines system calls for spatial operations in the kernel.
 * These syscalls allow user-space programs to interact with
 * the spatial object manager and query spatial relationships.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_SPATIAL_SYSCALLS_H__
#define __KERNEL_SPATIAL_SYSCALLS_H__

/* Spatial syscall numbers */
#define SPATIAL_SYSCALL_BASE		300

/* Object management syscalls */
#define SYSCALL_SPATIAL_CREATE_OBJ	(SPATIAL_SYSCALL_BASE + 0)
#define SYSCALL_SPATIAL_DELETE_OBJ	(SPATIAL_SYSCALL_BASE + 1)
#define SYSCALL_SPATIAL_GET_OBJ		(SPATIAL_SYSCALL_BASE + 2)
#define SYSCALL_SPATIAL_UPDATE_POS	(SPATIAL_SYSCALL_BASE + 3)

/* Query syscalls */
#define SYSCALL_SPATIAL_QUERY_REGION	(SPATIAL_SYSCALL_BASE + 4)
#define SYSCALL_SPATIAL_QUERY_NEARBY	(SPATIAL_SYSCALL_BASE + 5)
#define SYSCALL_SPATIAL_GET_RELATION	(SPATIAL_SYSCALL_BASE + 6)

/* Graph operations */
#define SYSCALL_SPATIAL_GRAPH_INFO	(SPATIAL_SYSCALL_BASE + 7)
#define SYSCALL_SPATIAL_GRAPH_QUERY	(SPATIAL_SYSCALL_BASE + 8)

/* System initialization */
#define SYSCALL_SPATIAL_INIT		(SPATIAL_SYSCALL_BASE + 9)
#define SYSCALL_SPATIAL_DESTROY		(SPATIAL_SYSCALL_BASE + 10)

/* User-space argument structures for syscalls */

/* Arguments for create object syscall */
typedef struct {
	uint32_t type;			/* spatial_object_type_t */
	int32_t x, y, z;		/* Coordinates */
} spatial_create_args_t;

/* Arguments for update position syscall */
typedef struct {
	uint32_t obj_id;		/* Target object */
	int32_t x, y, z;		/* New coordinates */
} spatial_update_pos_args_t;

/* Arguments for query nearby syscall */
typedef struct {
	uint32_t obj_id;		/* Center object */
	int32_t radius;			/* Search radius */
	uint32_t max_results;		/* Maximum results to return */
} spatial_query_nearby_args_t;

/* Arguments for query region syscall */
typedef struct {
	int32_t min_x, min_y, min_z;	/* Region minimum */
	int32_t max_x, max_y, max_z;	/* Region maximum */
	uint32_t max_results;		/* Maximum results to return */
} spatial_query_region_args_t;

/* Arguments for get relation syscall */
typedef struct {
	uint32_t obj_id_1;		/* First object */
	uint32_t obj_id_2;		/* Second object */
} spatial_get_relation_args_t;

/* Response structure for query syscalls */
typedef struct {
	uint32_t object_id;		/* Object ID */
	uint32_t type;			/* Object type */
	int32_t x, y, z;		/* Position */
	int32_t distance;		/* Distance (for nearby queries) */
} spatial_query_result_t;

#endif /* __KERNEL_SPATIAL_SYSCALLS_H__ */
