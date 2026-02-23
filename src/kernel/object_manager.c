/*
 * object_manager.c - Spatial Object Manager Implementation
 *
 * Manages creation, deletion, and tracking of spatial objects.
 * Integrates with space graph for spatial queries.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "spatial.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Create object manager */
object_manager_t *object_manager_create(space_graph_t *graph)
{
	object_manager_t *mgr = (object_manager_t *)malloc(sizeof(object_manager_t));
	if (!mgr)
		return NULL;

	mgr->objects = (spatial_object_t **)malloc(sizeof(spatial_object_t *) *
						   SPATIAL_MAX_OBJECTS);
	if (!mgr->objects) {
		free(mgr);
		return NULL;
	}

	mgr->graph = graph;
	mgr->object_count = 0;
	mgr->next_object_id = 1;

	memset(mgr->objects, 0, sizeof(spatial_object_t *) * SPATIAL_MAX_OBJECTS);

	printf("[Object Manager] Created\n");
	return mgr;
}

/* Destroy object manager */
int object_manager_destroy(object_manager_t *mgr)
{
	uint32_t i;

	if (!mgr)
		return -1;

	for (i = 0; i < SPATIAL_MAX_OBJECTS; i++) {
		if (mgr->objects[i]) {
			if (mgr->objects[i]->data)
				free(mgr->objects[i]->data);
			free(mgr->objects[i]);
		}
	}

	free(mgr->objects);
	free(mgr);

	printf("[Object Manager] Destroyed\n");
	return 0;
}

/* Create new spatial object */
uint32_t object_manager_create_object(object_manager_t *mgr,
				      spatial_object_type_t type,
				      spatial_coord_t position)
{
	spatial_object_t *obj;
	uint32_t obj_id;

	if (!mgr || mgr->object_count >= SPATIAL_MAX_OBJECTS)
		return 0;

	obj = (spatial_object_t *)malloc(sizeof(spatial_object_t));
	if (!obj)
		return 0;

	obj_id = mgr->next_object_id++;
	obj->id = obj_id;
	obj->type = type;
	obj->position = position;
	obj->properties = 0;
	obj->data = NULL;
	obj->data_size = 0;

	/* Initialize bounds (point bounds) */
	obj->bounds.min = position;
	obj->bounds.max = position;

	mgr->objects[mgr->object_count] = obj;
	mgr->object_count++;

	printf("[Object Manager] Created object %u (type=%d) at (%d,%d,%d)\n",
	       obj_id, type, position.x, position.y, position.z);

	return obj_id;
}

/* Update object position */
int object_manager_update_position(object_manager_t *mgr, uint32_t obj_id,
				   spatial_coord_t new_pos)
{
	uint32_t i;

	if (!mgr)
		return -1;

	for (i = 0; i < mgr->object_count; i++) {
		if (mgr->objects[i] && mgr->objects[i]->id == obj_id) {
			mgr->objects[i]->position = new_pos;
			/* Update bounds */
			mgr->objects[i]->bounds.min = new_pos;
			mgr->objects[i]->bounds.max = new_pos;
			printf("[Object Manager] Updated object %u position to (%d,%d,%d)\n",
			       obj_id, new_pos.x, new_pos.y, new_pos.z);
			return 0;
		}
	}

	return -1;
}

/* Delete object */
int object_manager_delete_object(object_manager_t *mgr, uint32_t obj_id)
{
	uint32_t i, j;

	if (!mgr)
		return -1;

	for (i = 0; i < mgr->object_count; i++) {
		if (mgr->objects[i] && mgr->objects[i]->id == obj_id) {
			spatial_object_t *obj = mgr->objects[i];

			if (obj->data)
				free(obj->data);
			free(obj);

			/* Swap with last element */
			mgr->objects[i] = mgr->objects[mgr->object_count - 1];
			mgr->objects[mgr->object_count - 1] = NULL;
			mgr->object_count--;

			printf("[Object Manager] Deleted object %u\n", obj_id);
			return 0;
		}
	}

	return -1;
}

/* Get object by ID */
spatial_object_t *object_manager_get_object(object_manager_t *mgr, uint32_t obj_id)
{
	uint32_t i;

	if (!mgr)
		return NULL;

	for (i = 0; i < mgr->object_count; i++) {
		if (mgr->objects[i] && mgr->objects[i]->id == obj_id)
			return mgr->objects[i];
	}

	return NULL;
}

/* Determine spatial relationship between objects */
spatial_relation_t spatial_get_relation(spatial_object_t *obj1,
					spatial_object_t *obj2)
{
	int32_t dist;

	if (!obj1 || !obj2)
		return SPATIAL_REL_UNDEFINED;

	dist = spatial_distance(obj1->position, obj2->position);

	if (dist == 0)
		return SPATIAL_REL_OVERLAPPING;
	else if (dist < 100)
		return SPATIAL_REL_ADJACENT;
	else if (dist < 500)
		return SPATIAL_REL_CONTAINED;
	else
		return SPATIAL_REL_DISTANT;
}

/* Query nearby objects */
int object_manager_query_nearby(object_manager_t *mgr, uint32_t obj_id,
				int32_t radius, spatial_object_t **results,
				uint32_t *count)
{
	spatial_object_t *center_obj, *target_obj;
	uint32_t i, result_count = 0;
	int32_t dist;

	if (!mgr || !results || !count)
		return -1;

	center_obj = object_manager_get_object(mgr, obj_id);
	if (!center_obj)
		return -1;

	for (i = 0; i < mgr->object_count && result_count < SPATIAL_MAX_OBJECTS; i++) {
		target_obj = mgr->objects[i];
		if (!target_obj || target_obj->id == obj_id)
			continue;

		dist = spatial_distance(center_obj->position, target_obj->position);
		if (dist <= radius) {
			results[result_count++] = target_obj;
		}
	}

	*count = result_count;
	printf("[Object Manager] Query nearby obj %u: found %u objects within radius %d\n",
	       obj_id, result_count, radius);

	return 0;
}

