/*
 * spatial_syscalls.c - Spatial subsystem kernel syscall interface
 *
 * Implements the bridge between userland spatial shell and kernel
 * spatial subsystem. Handles syscall dispatching and parameter validation.
 *
 * Syscalls:
 *   __NR_spatial_create_object  400
 *   __NR_spatial_move_object    401
 *   __NR_spatial_delete_object  402
 *   __NR_spatial_query_nearby   403
 *   __NR_spatial_list_objects   404
 *   __NR_spatial_render_debug   405
 */

#include "spatial.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Reference to global kernel spatial module (initialized by kernel) */
extern spatial_module_t *g_spatial_module;
extern object_manager_t *g_object_manager;
extern space_graph_t *g_space_graph;
extern debug_renderer_t *g_debug_renderer;

/*
 * Validate spatial coordinates are within world bounds
 */
static int validate_coord(spatial_coord_t pos)
{
	/* World bounds: ±5000 mm (10m³ world) */
	const int32_t max_coord = 5000;
	const int32_t min_coord = -5000;

	return (pos.x >= min_coord && pos.x <= max_coord &&
		pos.y >= min_coord && pos.y <= max_coord &&
		pos.z >= min_coord && pos.z <= max_coord);
}

/*
 * Copy object info to userland buffer
 */
static int copy_object_info_to_user(spatial_object_info_t *user_buf,
				     spatial_object_t *kernel_obj,
				     int index)
{
	spatial_object_info_t info;

	if (!user_buf || !kernel_obj)
		return -1;

	info.obj_id = kernel_obj->obj_id;
	info.position = kernel_obj->position;
	info.type = kernel_obj->type;
	info.active = kernel_obj->active;
	strncpy(info.name, kernel_obj->name, sizeof(info.name) - 1);
	info.name[sizeof(info.name) - 1] = '\0';

	/* Would use copy_to_user() in real kernel */
	memcpy(&user_buf[index], &info, sizeof(info));

	return 0;
}

/*
 * Syscall handler: Create spatial object
 *
 * Arguments:
 *   arg1: char *name - Object name (max 64 chars)
 *   arg2: spatial_object_type_t type - Object type
 *   arg3: spatial_coord_t *pos - Position pointer
 *
 * Returns: Object ID (>0) on success, 0 on failure
 */
long sys_spatial_create_object(const char *name,
			       spatial_object_type_t type,
			       spatial_coord_t *user_pos)
{
	spatial_coord_t pos;
	uint32_t obj_id;
	char name_buf[64];

	/* Validate inputs */
	if (!g_object_manager || !name || !user_pos)
		return 0;

	/* Copy parameters from userspace */
	if (strncpy_from_user(name_buf, name, sizeof(name_buf) - 1) < 0)
		return 0;

	name_buf[sizeof(name_buf) - 1] = '\0';

	/* Copy position */
	if (copy_from_user(&pos, user_pos, sizeof(pos)) < 0)
		return 0;

	/* Validate position */
	if (!validate_coord(pos)) {
		printf("[Spatial Syscall] Invalid coordinates (%d, %d, %d)\n",
		       pos.x, pos.y, pos.z);
		return 0;
	}

	/* Validate type */
	if (type < SPATIAL_OBJ_SENSOR || type > SPATIAL_OBJ_PASSIVE) {
		printf("[Spatial Syscall] Invalid object type: %d\n", type);
		return 0;
	}

	/* Create object through manager */
	obj_id = object_manager_create_object(g_object_manager, name_buf, type, pos);

	if (obj_id == 0) {
		printf("[Spatial Syscall] Failed to create object '%s'\n", name_buf);
		return 0;
	}

	printf("[Spatial Syscall] Created object '%s' (ID: %u) at (%d, %d, %d)\n",
	       name_buf, obj_id, pos.x, pos.y, pos.z);

	return obj_id;
}

/*
 * Syscall handler: Move spatial object
 *
 * Arguments:
 *   arg1: uint32_t obj_id - Object ID
 *   arg2: spatial_coord_t *pos - New position pointer
 *
 * Returns: 0 on success, -1 on failure
 */
long sys_spatial_move_object(uint32_t obj_id, spatial_coord_t *user_pos)
{
	spatial_coord_t pos;
	int ret;

	/* Validate inputs */
	if (!g_object_manager || !user_pos)
		return -1;

	/* Copy position from userspace */
	if (copy_from_user(&pos, user_pos, sizeof(pos)) < 0)
		return -1;

	/* Validate position */
	if (!validate_coord(pos)) {
		printf("[Spatial Syscall] Invalid coordinates (%d, %d, %d)\n",
		       pos.x, pos.y, pos.z);
		return -1;
	}

	/* Update object position through manager */
	ret = object_manager_update_position(g_object_manager, obj_id, pos);

	if (ret != 0) {
		printf("[Spatial Syscall] Failed to move object %u\n", obj_id);
		return -1;
	}

	printf("[Spatial Syscall] Moved object %u to (%d, %d, %d)\n",
	       obj_id, pos.x, pos.y, pos.z);

	return 0;
}

/*
 * Syscall handler: Delete spatial object
 *
 * Arguments:
 *   arg1: uint32_t obj_id - Object ID to delete
 *
 * Returns: 0 on success, -1 on failure
 */
long sys_spatial_delete_object(uint32_t obj_id)
{
	int ret;

	/* Validate inputs */
	if (!g_object_manager)
		return -1;

	/* Delete through manager */
	ret = object_manager_delete_object(g_object_manager, obj_id);

	if (ret != 0) {
		printf("[Spatial Syscall] Failed to delete object %u\n", obj_id);
		return -1;
	}

	printf("[Spatial Syscall] Deleted object %u\n", obj_id);

	return 0;
}

/*
 * Syscall handler: Query nearby objects
 *
 * Arguments:
 *   arg1: spatial_coord_t *pos - Center position
 *   arg2: int32_t radius - Search radius in mm
 *   arg3: uint32_t *obj_ids - Output buffer for object IDs
 *   arg4: uint32_t *count - In/out count
 *
 * Returns: 0 on success, -1 on failure
 */
long sys_spatial_query_nearby(spatial_coord_t *user_pos,
			      int32_t radius,
			      uint32_t *user_obj_ids,
			      uint32_t *user_count)
{
	spatial_coord_t pos;
	uint32_t count, max_results = 256;
	uint32_t *obj_ids;
	int ret, i;

	/* Validate inputs */
	if (!g_object_manager || !user_pos || !user_count || !user_obj_ids)
		return -1;

	/* Copy position from userspace */
	if (copy_from_user(&pos, user_pos, sizeof(pos)) < 0)
		return -1;

	/* Copy count from userspace */
	if (copy_from_user(&count, user_count, sizeof(count)) < 0)
		return -1;

	if (count == 0)
		count = max_results;

	if (count > max_results)
		count = max_results;

	/* Allocate kernel buffer for results */
	obj_ids = kmalloc(count * sizeof(uint32_t), GFP_KERNEL);
	if (!obj_ids)
		return -1;

	/* Query through manager */
	ret = object_manager_query_nearby(g_object_manager, pos, radius,
					 obj_ids, &count);

	if (ret != 0) {
		kfree(obj_ids);
		printf("[Spatial Syscall] Query failed\n");
		return -1;
	}

	/* Copy results to userspace */
	if (copy_to_user(user_obj_ids, obj_ids, count * sizeof(uint32_t)) < 0) {
		kfree(obj_ids);
		return -1;
	}

	if (copy_to_user(user_count, &count, sizeof(count)) < 0) {
		kfree(obj_ids);
		return -1;
	}

	kfree(obj_ids);

	printf("[Spatial Syscall] Query nearby (%d, %d, %d) radius=%d: found %u objects\n",
	       pos.x, pos.y, pos.z, radius, count);

	return 0;
}

/*
 * Syscall handler: List all spatial objects
 *
 * Arguments:
 *   arg1: spatial_object_info_t *objects - Output buffer
 *   arg2: uint32_t *count - In/out count
 *
 * Returns: 0 on success, -1 on failure
 */
long sys_spatial_list_objects(spatial_object_info_t *user_objects,
			      uint32_t *user_count)
{
	uint32_t count, max_results = 1024;
	spatial_object_info_t *objects;
	int i, ret;

	/* Validate inputs */
	if (!g_object_manager || !user_objects || !user_count)
		return -1;

	/* Copy count from userspace */
	if (copy_from_user(&count, user_count, sizeof(count)) < 0)
		return -1;

	if (count == 0)
		count = max_results;

	if (count > max_results)
		count = max_results;

	/* Allocate kernel buffer */
	objects = kmalloc(count * sizeof(spatial_object_info_t), GFP_KERNEL);
	if (!objects)
		return -1;

	/* Copy object data from manager */
	uint32_t copied = 0;
	for (i = 0; i < g_object_manager->object_count && copied < count; i++) {
		if (g_object_manager->objects[i].active) {
			copy_object_info_to_user(objects, &g_object_manager->objects[i], copied);
			copied++;
		}
	}

	/* Copy to userspace */
	if (copy_to_user(user_objects, objects, copied * sizeof(spatial_object_info_t)) < 0) {
		kfree(objects);
		return -1;
	}

	if (copy_to_user(user_count, &copied, sizeof(copied)) < 0) {
		kfree(objects);
		return -1;
	}

	kfree(objects);

	printf("[Spatial Syscall] Listed %u objects\n", copied);

	return 0;
}

/*
 * Syscall handler: Render spatial debug view
 *
 * Arguments:
 *   arg1: uint32_t zoom_level - Zoom percentage (10-400)
 *
 * Returns: 0 on success, -1 on failure
 */
long sys_spatial_render_debug(uint32_t zoom_level)
{
	int ret;

	/* Validate inputs */
	if (!g_debug_renderer)
		return -1;

	if (zoom_level < 10 || zoom_level > 400) {
		printf("[Spatial Syscall] Invalid zoom level: %u\n", zoom_level);
		return -1;
	}

	/* Set zoom and render */
	ret = debug_renderer_set_zoom(g_debug_renderer, zoom_level);
	if (ret != 0)
		return -1;

	ret = debug_renderer_render(g_debug_renderer);
	if (ret != 0)
		return -1;

	return 0;
}

/*
 * Syscall dispatcher
 *
 * Called by arch-specific syscall entry point with syscall number and args
 */
long spatial_syscall_handler(long syscall_num, long arg1, long arg2,
			     long arg3, long arg4)
{
	switch (syscall_num) {
	case 400:	/* __NR_spatial_create_object */
		return sys_spatial_create_object((const char *)arg1,
					       (spatial_object_type_t)arg2,
					       (spatial_coord_t *)arg3);

	case 401:	/* __NR_spatial_move_object */
		return sys_spatial_move_object((uint32_t)arg1,
					      (spatial_coord_t *)arg2);

	case 402:	/* __NR_spatial_delete_object */
		return sys_spatial_delete_object((uint32_t)arg1);

	case 403:	/* __NR_spatial_query_nearby */
		return sys_spatial_query_nearby((spatial_coord_t *)arg1,
					       (int32_t)arg2,
					       (uint32_t *)arg3,
					       (uint32_t *)arg4);

	case 404:	/* __NR_spatial_list_objects */
		return sys_spatial_list_objects((spatial_object_info_t *)arg1,
					       (uint32_t *)arg2);

	case 405:	/* __NR_spatial_render_debug */
		return sys_spatial_render_debug((uint32_t)arg1);

	default:
		printf("[Spatial Syscall] Unknown syscall: %ld\n", syscall_num);
		return -1;
	}
}
