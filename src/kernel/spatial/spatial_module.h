/*
 * spatial_module.h - Spatial Module Header
 *
 * Organizes spatial awareness, object management, and spatial queries.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_SPATIAL_MODULE_H__
#define __KERNEL_SPATIAL_MODULE_H__

#include <stdint.h>

/* Forward declarations */
typedef struct space_graph space_graph_t;
typedef struct object_manager object_manager_t;

/* Spatial module context */
typedef struct {
	space_graph_t *graph;		/* Spatial graph structure */
	object_manager_t *objects;	/* Object manager */
	uint32_t world_width;		/* World dimensions */
	uint32_t world_height;
	uint32_t world_depth;
	uint8_t initialized;		/* Initialization flag */
} spatial_module_t;

/* Module lifecycle */
spatial_module_t *spatial_module_init(uint32_t width, uint32_t height, uint32_t depth);
int spatial_module_destroy(spatial_module_t *mod);

/* Access to sub-modules */
space_graph_t *spatial_module_get_graph(spatial_module_t *mod);
object_manager_t *spatial_module_get_objects(spatial_module_t *mod);

/* Module statistics */
void spatial_module_dump_stats(spatial_module_t *mod);

#endif /* __KERNEL_SPATIAL_MODULE_H__ */
