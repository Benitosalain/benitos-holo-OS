/*
 * object_manager.c - Spatial Object Manager Implementation
 *
 * Manages creation, destruction, and tracking of spatial objects.
 * Integrates with space_graph for efficient spatial queries.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "spatial.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define OBJECT_MANAGER_MAX_OBJECTS	1024
#define OBJECT_MANAGER_INITIAL_CAPACITY	64

/*
 * Create object manager integrated with space graph.
 */
object_manager_t *object_manager_create(space_graph_t *graph)
{
	object_manager_t *mgr;

	if (!graph)
		return NULL;

	mgr = (object_manager_t *)malloc(sizeof(object_manager_t));
	if (!mgr)
		return NULL;

	mgr->graph = graph;
	mgr->objects = (spatial_object_t *)malloc(
		sizeof(spatial_object_t) * OBJECT_MANAGER_INITIAL_CAPACITY);
	if (!mgr->objects) {
		free(mgr);
		return NULL;
	}

	mgr->max_capacity = OBJECT_MANAGER_INITIAL_CAPACITY;
	mgr->object_count = 0;
	memset(mgr->objects, 0,
	       sizeof(spatial_object_t) * OBJECT_MANAGER_INITIAL_CAPACITY);

	printf("[Object Manager] Created: capacity=%u\n",
	       OBJECT_MANAGER_INITIAL_CAPACITY);

	return mgr;
}

/*
 * Destroy object manager and free all objects.
 */
int object_manager_destroy(object_manager_t *mgr)
{
	uint32_t i;

	if (!mgr)
		return -1;

	/* Remove all objects from space graph */
	for (i = 0; i < mgr->object_count; i++) {
		if (mgr->objects[i].active) {
			space_graph_remove_object(mgr->graph,
				mgr->objects[i].obj_id,
				mgr->objects[i].position);
		}
	}

	if (mgr->objects)
		free(mgr->objects);

	free(mgr);

	printf("[Object Manager] Destroyed\n");

	return 0;
}

/*
 * Create new spatial object at position.
 */
uint32_t object_manager_create_object(object_manager_t *mgr,
				      const char *name,
				      spatial_object_type_t type,
				      spatial_coord_t position)
{
	spatial_object_t *obj;
	uint32_t obj_id;
	spatial_object_t *new_objects;

	if (!mgr || !name)
		return 0;

	/* Resize if needed */
	if (mgr->object_count >= mgr->max_capacity) {
		uint32_t new_capacity = mgr->max_capacity * 2;
		if (new_capacity > OBJECT_MANAGER_MAX_OBJECTS)
			new_capacity = OBJECT_MANAGER_MAX_OBJECTS;

		if (new_capacity <= mgr->max_capacity)
			return 0;	/* Cannot grow further */

		new_objects = (spatial_object_t *)realloc(mgr->objects,
			sizeof(spatial_object_t) * new_capacity);
		if (!new_objects)
			return 0;

		mgr->objects = new_objects;
		mgr->max_capacity = new_capacity;
	}

	/* Create object */
	obj_id = mgr->object_count + 1;	/* IDs start at 1 */
	obj = &mgr->objects[mgr->object_count];

	obj->obj_id = obj_id;
	obj->type = type;
	obj->position = position;
	obj->active = 1;
	strncpy(obj->name, name, sizeof(obj->name) - 1);
	obj->name[sizeof(obj->name) - 1] = '\0';

	/* Insert into space graph */
	if (space_graph_insert_object(mgr->graph, obj_id, position) != 0)
		return 0;

	mgr->object_count++;

	printf("[Object Manager] Created: id=%u, name='%s' at (%d,%d,%d)\n",
	       obj_id, name, position.x, position.y, position.z);

	return obj_id;
}

/*
 * Delete spatial object by ID.
 */
int object_manager_delete_object(object_manager_t *mgr, uint32_t obj_id)
{
	uint32_t i;
	spatial_object_t *obj;

	if (!mgr || obj_id == 0)
		return -1;

	/* Find object */
	for (i = 0; i < mgr->object_count; i++) {
		if (mgr->objects[i].obj_id == obj_id && mgr->objects[i].active) {
			obj = &mgr->objects[i];

			/* Remove from space graph */
			space_graph_remove_object(mgr->graph, obj_id,
						 obj->position);

			/* Mark as inactive */
			obj->active = 0;

			printf("[Object Manager] Deleted: id=%u\n", obj_id);

			return 0;
		}
	}

	return -1;	/* Not found */
}

/*
 * Get object by ID.
 */
spatial_object_t *object_manager_get_object(object_manager_t *mgr,
					     uint32_t obj_id)
{
	uint32_t i;

	if (!mgr || obj_id == 0)
		return NULL;

	for (i = 0; i < mgr->object_count; i++) {
		if (mgr->objects[i].obj_id == obj_id &&
		    mgr->objects[i].active)
			return &mgr->objects[i];
	}

	return NULL;
}

/*
 * Update object position. Handles space graph updates.
 */
int object_manager_update_position(object_manager_t *mgr,
				    uint32_t obj_id,
				    spatial_coord_t new_pos)
{
	spatial_object_t *obj;

	if (!mgr || obj_id == 0)
		return -1;

	obj = object_manager_get_object(mgr, obj_id);
	if (!obj)
		return -1;

	/* Remove from old position in space graph */
	space_graph_remove_object(mgr->graph, obj_id, obj->position);

	/* Update position */
	obj->position = new_pos;

	/* Insert at new position */
	if (space_graph_insert_object(mgr->graph, obj_id, new_pos) != 0)
		return -1;

	return 0;
}

/*
 * Determine spatial relationship between two objects.
 */
spatial_relation_t object_manager_get_relation(spatial_object_t *obj1,
					       spatial_object_t *obj2)
{
	int32_t distance;

	if (!obj1 || !obj2)
		return SPATIAL_REL_UNDEFINED;

	distance = spatial_distance(obj1->position, obj2->position);

	if (distance == 0)
		return SPATIAL_REL_CONTAINED;	/* Same location */
	else if (distance < 100)		/* < 10cm */
		return SPATIAL_REL_ADJACENT;
	else if (distance < 500)		/* < 50cm */
		return SPATIAL_REL_OVERLAPPING;
	else
		return SPATIAL_REL_DISTANT;
}

/*
 * Query objects near a specific object.
 */
int object_manager_query_nearby(object_manager_t *mgr,
				uint32_t obj_id,
				int32_t radius,
				uint32_t *results,
				uint32_t *result_count)
{
	spatial_object_t *obj;
	uint32_t nearby[1024];
	uint32_t nearby_count = 0;
	uint32_t i;

	if (!mgr || obj_id == 0 || !results || !result_count)
		return -1;

	obj = object_manager_get_object(mgr, obj_id);
	if (!obj)
		return -1;

	/* Query space graph */
	if (space_graph_query_nearby(mgr->graph, obj->position, radius,
				     nearby, &nearby_count) != 0)
		return -1;

	/* Filter out the query object itself */
	*result_count = 0;
	for (i = 0; i < nearby_count && i < 1024; i++) {
		if (nearby[i] != obj_id) {
			results[(*result_count)++] = nearby[i];
		}
	}

	return 0;
}

/*
 * Get all objects of a specific type.
 */
int object_manager_query_by_type(object_manager_t *mgr,
				 spatial_object_type_t type,
				 uint32_t *results,
				 uint32_t *count)
{
	uint32_t i;

	if (!mgr || !results || !count)
		return -1;

	*count = 0;
	for (i = 0; i < mgr->object_count; i++) {
		if (mgr->objects[i].active &&
		    mgr->objects[i].type == type) {
			results[(*count)++] = mgr->objects[i].obj_id;
		}
	}

	return 0;
}

/*
 * Get object manager statistics.
 */
void object_manager_dump_stats(object_manager_t *mgr)
{
	if (!mgr)
		return;

	printf("[Object Manager Stats]\n");
	printf("  Active objects: %u\n", mgr->object_count);
	printf("  Capacity: %u\n", mgr->max_capacity);
	printf("  Utilization: %.1f%%\n",
	       100.0f * mgr->object_count / mgr->max_capacity);

	if (mgr->graph)
		space_graph_dump_stats(mgr->graph);
}
