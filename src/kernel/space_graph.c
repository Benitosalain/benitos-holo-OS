/*
 * space_graph.c - Spatial Graph Implementation
 *
 * Implements a hierarchical spatial graph for organizing objects
 * in a spatial operating system. Uses octree-like structure for
 * efficient spatial queries.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "spatial.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Check if coordinate is within bounds */
static inline int coord_in_bounds(spatial_coord_t pos, spatial_bounds_t bounds)
{
	return (pos.x >= bounds.min.x && pos.x <= bounds.max.x &&
		pos.y >= bounds.min.y && pos.y <= bounds.max.y &&
		pos.z >= bounds.min.z && pos.z <= bounds.max.z);
}

/* Calculate distance between two coordinates */
int32_t spatial_distance(spatial_coord_t pos1, spatial_coord_t pos2)
{
	int32_t dx = pos1.x - pos2.x;
	int32_t dy = pos1.y - pos2.y;
	int32_t dz = pos1.z - pos2.z;
	/* Simplified distance metric (Manhattan) */
	return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) + (dz < 0 ? -dz : dz);
}

/* Create a new spatial node */
static spatial_node_t *space_graph_create_node(uint32_t id, spatial_bounds_t bounds,
					       uint32_t depth)
{
	spatial_node_t *node = (spatial_node_t *)malloc(sizeof(spatial_node_t));
	if (!node)
		return NULL;

	node->id = id;
	node->region = bounds;
	node->depth = depth;
	node->parent = NULL;
	node->object_count = 0;
	node->child_count = 0;

	node->objects = (spatial_object_t **)malloc(sizeof(spatial_object_t *) *
						    SPATIAL_MAX_OBJECTS);
	if (!node->objects) {
		free(node);
		return NULL;
	}

	node->children = (spatial_node_t **)malloc(sizeof(spatial_node_t *) * 8);
	if (!node->children) {
		free(node->objects);
		free(node);
		return NULL;
	}

	memset(node->objects, 0, sizeof(spatial_object_t *) * SPATIAL_MAX_OBJECTS);
	memset(node->children, 0, sizeof(spatial_node_t *) * 8);

	return node;
}

/* Create space graph structure */
space_graph_t *space_graph_create(spatial_bounds_t bounds, uint32_t max_depth)
{
	space_graph_t *graph = (space_graph_t *)malloc(sizeof(space_graph_t));
	if (!graph)
		return NULL;

	graph->bounds = bounds;
	graph->max_depth = max_depth;
	graph->node_count = 0;

	/* Create root node */
	graph->root = space_graph_create_node(0, bounds, 0);
	if (!graph->root) {
		free(graph);
		return NULL;
	}

	graph->node_count = 1;
	printf("[Space Graph] Created with bounds (%d,%d,%d) to (%d,%d,%d), max_depth=%u\n",
	       bounds.min.x, bounds.min.y, bounds.min.z,
	       bounds.max.x, bounds.max.y, bounds.max.z, max_depth);

	return graph;
}

/* Recursively destroy spatial node and children */
static void space_graph_destroy_node(spatial_node_t *node)
{
	uint32_t i;

	if (!node)
		return;

	for (i = 0; i < node->child_count; i++) {
		if (node->children[i])
			space_graph_destroy_node(node->children[i]);
	}

	free(node->objects);
	free(node->children);
	free(node);
}

/* Destroy space graph structure */
int space_graph_destroy(space_graph_t *graph)
{
	if (!graph)
		return -1;

	if (graph->root)
		space_graph_destroy_node(graph->root);

	free(graph);
	printf("[Space Graph] Destroyed\n");
	return 0;
}

/* Insert node into space graph */
int space_graph_insert_node(space_graph_t *graph, spatial_node_t *node)
{
	if (!graph || !node || graph->node_count >= SPATIAL_MAX_NODES)
		return -1;

	graph->node_count++;
	printf("[Space Graph] Inserted node %u, total nodes: %u\n",
	       node->id, graph->node_count);

	return 0;
}

/* Find node containing coordinate */
spatial_node_t *space_graph_find_node(space_graph_t *graph, spatial_coord_t pos)
{
	spatial_node_t *current, *next;
	uint32_t i;

	if (!graph || !coord_in_bounds(pos, graph->bounds))
		return NULL;

	current = graph->root;

	while (current != NULL) {
		/* Check if any child contains the position */
		next = NULL;
		for (i = 0; i < current->child_count; i++) {
			if (current->children[i] &&
			    coord_in_bounds(pos, current->children[i]->region)) {
				next = current->children[i];
				break;
			}
		}

		if (!next)
			break;

		current = next;
	}

	return current;
}

/* Query objects in spatial region */
int space_graph_query_region(space_graph_t *graph, spatial_bounds_t bounds,
			     spatial_object_t **results, uint32_t *count)
{
	spatial_node_t *node;
	uint32_t i, result_count = 0;

	if (!graph || !results || !count)
		return -1;

	node = graph->root;
	if (!node)
		return -1;

	/* Simple linear search through root objects for now */
	/* TODO: Implement efficient spatial query traversal */
	for (i = 0; i < node->object_count && result_count < SPATIAL_MAX_OBJECTS; i++) {
		spatial_object_t *obj = node->objects[i];
		if (obj && coord_in_bounds(obj->position, bounds)) {
			results[result_count++] = obj;
		}
	}

	*count = result_count;
	return 0;
}

