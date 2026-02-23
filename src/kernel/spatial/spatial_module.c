/*
 * spatial_module.c - Spatial Module Implementation
 *
 * Integrates space graph and object manager as unified module.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "spatial_module.h"
#include "../../../include/spatial.h"
#include <stdlib.h>
#include <stdio.h>

/* Initialize spatial module */
spatial_module_t *spatial_module_init(uint32_t width, uint32_t height, uint32_t depth)
{
	spatial_module_t *mod = (spatial_module_t *)malloc(sizeof(spatial_module_t));
	if (!mod)
		return NULL;

	spatial_bounds_t world_bounds = {
		.min = {0, 0, 0},
		.max = {(int32_t)width, (int32_t)height, (int32_t)depth}
	};

	mod->graph = space_graph_create(world_bounds, 10);
	if (!mod->graph) {
		free(mod);
		return NULL;
	}

	mod->objects = object_manager_create(mod->graph);
	if (!mod->objects) {
		space_graph_destroy(mod->graph);
		free(mod);
		return NULL;
	}

	mod->world_width = width;
	mod->world_height = height;
	mod->world_depth = depth;
	mod->initialized = 1;

	printf("[Spatial Module] Initialized: world=(%u,%u,%u)\n", width, height, depth);

	return mod;
}

/* Destroy spatial module */
int spatial_module_destroy(spatial_module_t *mod)
{
	if (!mod)
		return -1;

	if (mod->objects)
		object_manager_destroy(mod->objects);

	if (mod->graph)
		space_graph_destroy(mod->graph);

	free(mod);

	printf("[Spatial Module] Destroyed\n");
	return 0;
}

/* Get space graph */
space_graph_t *spatial_module_get_graph(spatial_module_t *mod)
{
	if (!mod)
		return NULL;

	return mod->graph;
}

/* Get object manager */
object_manager_t *spatial_module_get_objects(spatial_module_t *mod)
{
	if (!mod)
		return NULL;

	return mod->objects;
}

/* Dump module statistics */
void spatial_module_dump_stats(spatial_module_t *mod)
{
	if (!mod)
		return;

	printf("\n=== Spatial Module Statistics ===\n");
	printf("World Dimensions: (%u, %u, %u)\n",
	       mod->world_width, mod->world_height, mod->world_depth);
	printf("Initialized: %s\n", mod->initialized ? "yes" : "no");
	printf("Objects: %u\n", mod->objects ? 1 : 0);
}
