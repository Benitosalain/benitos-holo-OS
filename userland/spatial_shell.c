/*
 * spatial_shell.c - Userland spatial object manipulation shell
 *
 * Command-line utility for interacting with kernel spatial subsystem.
 * Provides commands for creating, moving, deleting 3D objects and
 * querying spatial relationships.
 *
 * Usage:
 *   spatial_shell spawnobj <name> <x> <y> <z> <type>
 *   spatial_shell movobj <id> <x> <y> <z>
 *   spatial_shell delobj <id>
 *   spatial_shell listobjs
 *   spatial_shell nearby <id> <radius>
 *   spatial_shell viewspatial [zoom]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/syscall.h>

/* Spatial syscall numbers (would be defined in kernel headers) */
#define __NR_spatial_create_object	400
#define __NR_spatial_move_object	401
#define __NR_spatial_delete_object	402
#define __NR_spatial_query_nearby	403
#define __NR_spatial_list_objects	404
#define __NR_spatial_render_debug	405

/*
 * Spatial coordinate (matches kernel definition)
 */
typedef struct {
	int32_t x;
	int32_t y;
	int32_t z;
} spatial_coord_t;

/*
 * Object type enumeration
 */
typedef enum {
	SPATIAL_OBJ_UNKNOWN = 0,
	SPATIAL_OBJ_SENSOR = 1,
	SPATIAL_OBJ_ACTUATOR = 2,
	SPATIAL_OBJ_DISPLAY = 3,
	SPATIAL_OBJ_CONTROLLER = 4,
	SPATIAL_OBJ_PASSIVE = 5,
} spatial_object_type_t;

/*
 * Spatial object info returned from kernel
 */
typedef struct {
	uint32_t obj_id;
	char name[64];
	spatial_coord_t position;
	spatial_object_type_t type;
	int active;
} spatial_object_info_t;

/* Syscall wrappers */
static inline uint32_t sys_spatial_create_object(const char *name,
						  spatial_object_type_t type,
						  spatial_coord_t pos)
{
	return (uint32_t)syscall(__NR_spatial_create_object, name, type, &pos);
}

static inline int sys_spatial_move_object(uint32_t obj_id, spatial_coord_t pos)
{
	return (int)syscall(__NR_spatial_move_object, obj_id, &pos);
}

static inline int sys_spatial_delete_object(uint32_t obj_id)
{
	return (int)syscall(__NR_spatial_delete_object, obj_id);
}

static inline int sys_spatial_query_nearby(spatial_coord_t pos, int32_t radius,
					   uint32_t *obj_ids, uint32_t *count)
{
	return (int)syscall(__NR_spatial_query_nearby, &pos, radius, obj_ids, count);
}

static inline int sys_spatial_list_objects(spatial_object_info_t *objects,
					   uint32_t *count)
{
	return (int)syscall(__NR_spatial_list_objects, objects, count);
}

static inline int sys_spatial_render_debug(uint32_t zoom_level)
{
	return (int)syscall(__NR_spatial_render_debug, zoom_level);
}

/*
 * Get object type name string
 */
static const char *type_to_string(spatial_object_type_t type)
{
	switch (type) {
	case SPATIAL_OBJ_SENSOR: return "SENSOR";
	case SPATIAL_OBJ_ACTUATOR: return "ACTUATOR";
	case SPATIAL_OBJ_DISPLAY: return "DISPLAY";
	case SPATIAL_OBJ_CONTROLLER: return "CONTROLLER";
	case SPATIAL_OBJ_PASSIVE: return "PASSIVE";
	default: return "UNKNOWN";
	}
}

/*
 * Get object type from string
 */
static spatial_object_type_t string_to_type(const char *str)
{
	if (!strcasecmp(str, "sensor")) return SPATIAL_OBJ_SENSOR;
	if (!strcasecmp(str, "actuator")) return SPATIAL_OBJ_ACTUATOR;
	if (!strcasecmp(str, "display")) return SPATIAL_OBJ_DISPLAY;
	if (!strcasecmp(str, "controller")) return SPATIAL_OBJ_CONTROLLER;
	if (!strcasecmp(str, "passive")) return SPATIAL_OBJ_PASSIVE;
	return SPATIAL_OBJ_UNKNOWN;
}

/*
 * Command: spawnobj <name> <x> <y> <z> <type>
 *
 * Creates a new spatial object at the specified position.
 * Returns object ID if successful.
 *
 * Example:
 *   spawnobj temperature_sensor 1000 2000 500 sensor
 */
static int cmd_spawnobj(int argc, char *argv[])
{
	char *name;
	spatial_coord_t pos;
	spatial_object_type_t type;
	uint32_t obj_id;

	if (argc != 6) {
		fprintf(stderr, "Usage: spatial_shell spawnobj <name> <x> <y> <z> <type>\n");
		return -1;
	}

	name = argv[1];
	pos.x = atoi(argv[2]);
	pos.y = atoi(argv[3]);
	pos.z = atoi(argv[4]);
	type = string_to_type(argv[5]);

	if (type == SPATIAL_OBJ_UNKNOWN) {
		fprintf(stderr, "Invalid type: %s (use: sensor, actuator, display, controller, passive)\n", argv[5]);
		return -1;
	}

	obj_id = sys_spatial_create_object(name, type, pos);

	if (obj_id == 0) {
		fprintf(stderr, "Failed to create object\n");
		return -1;
	}

	printf("[OK] Created object '%s' (ID: %u) at (%d, %d, %d) type=%s\n",
	       name, obj_id, pos.x, pos.y, pos.z, type_to_string(type));

	return 0;
}

/*
 * Command: movobj <id> <x> <y> <z>
 *
 * Moves an object to a new position in 3D space.
 * Updates the spatial graph automatically.
 *
 * Example:
 *   movobj 1 1500 2500 1000
 */
static int cmd_movobj(int argc, char *argv[])
{
	uint32_t obj_id;
	spatial_coord_t pos;
	int ret;

	if (argc != 5) {
		fprintf(stderr, "Usage: spatial_shell movobj <id> <x> <y> <z>\n");
		return -1;
	}

	obj_id = (uint32_t)atoi(argv[1]);
	pos.x = atoi(argv[2]);
	pos.y = atoi(argv[3]);
	pos.z = atoi(argv[4]);

	ret = sys_spatial_move_object(obj_id, pos);

	if (ret != 0) {
		fprintf(stderr, "Failed to move object %u\n", obj_id);
		return -1;
	}

	printf("[OK] Moved object %u to (%d, %d, %d)\n", obj_id, pos.x, pos.y, pos.z);
	return 0;
}

/*
 * Command: delobj <id>
 *
 * Deletes an object from the spatial system.
 * Removes it from the space graph and frees its resources.
 *
 * Example:
 *   delobj 1
 */
static int cmd_delobj(int argc, char *argv[])
{
	uint32_t obj_id;
	int ret;

	if (argc != 2) {
		fprintf(stderr, "Usage: spatial_shell delobj <id>\n");
		return -1;
	}

	obj_id = (uint32_t)atoi(argv[1]);
	ret = sys_spatial_delete_object(obj_id);

	if (ret != 0) {
		fprintf(stderr, "Failed to delete object %u\n", obj_id);
		return -1;
	}

	printf("[OK] Deleted object %u\n", obj_id);
	return 0;
}

/*
 * Command: listobjs
 *
 * Lists all active spatial objects in the kernel system.
 * Shows ID, name, position, and type for each.
 *
 * Example:
 *   listobjs
 */
static int cmd_listobjs(int argc, char *argv[])
{
	spatial_object_info_t objects[1024];
	uint32_t count = 0;
	int ret, i;

	ret = sys_spatial_list_objects(objects, &count);

	if (ret != 0) {
		fprintf(stderr, "Failed to query objects\n");
		return -1;
	}

	if (count == 0) {
		printf("[Info] No objects in spatial system\n");
		return 0;
	}

	printf("\n=== Spatial Objects ===\n");
	printf("%-5s | %-20s | %-15s | %-12s | %-20s\n",
	       "ID", "Name", "Type", "Active", "Position");
	printf("------|----------------------|-----------------|--------|----------------------\n");

	for (i = 0; i < count; i++) {
		printf("%-5u | %-20s | %-15s | %-7s | (%d, %d, %d)\n",
		       objects[i].obj_id,
		       objects[i].name,
		       type_to_string(objects[i].type),
		       objects[i].active ? "yes" : "no",
		       objects[i].position.x,
		       objects[i].position.y,
		       objects[i].position.z);
	}

	printf("\nTotal: %u objects\n\n", count);
	return 0;
}

/*
 * Command: nearby <id> <radius>
 *
 * Finds all objects within a radius of the specified object.
 * Demonstrates spatial query functionality.
 *
 * Example:
 *   nearby 1 1000  (find objects within 1000mm of object 1)
 */
static int cmd_nearby(int argc, char *argv[])
{
	spatial_object_info_t objects[1024];
	uint32_t obj_id, count = 0, query_count = 0, i;
	int32_t radius;
	spatial_object_info_t *target = NULL;
	uint32_t *nearby_ids;
	int ret;

	if (argc != 3) {
		fprintf(stderr, "Usage: spatial_shell nearby <id> <radius>\n");
		return -1;
	}

	obj_id = (uint32_t)atoi(argv[1]);
	radius = atoi(argv[2]);

	/* Get all objects to find target */
	ret = sys_spatial_list_objects(objects, &count);
	if (ret != 0) {
		fprintf(stderr, "Failed to query objects\n");
		return -1;
	}

	/* Find target object */
	for (i = 0; i < count; i++) {
		if (objects[i].obj_id == obj_id) {
			target = &objects[i];
			break;
		}
	}

	if (!target) {
		fprintf(stderr, "Object %u not found\n", obj_id);
		return -1;
	}

	/* Query nearby objects */
	nearby_ids = malloc(sizeof(uint32_t) * 1024);
	if (!nearby_ids)
		return -1;

	ret = sys_spatial_query_nearby(target->position, radius, nearby_ids, &query_count);

	if (ret != 0) {
		free(nearby_ids);
		fprintf(stderr, "Failed to query nearby objects\n");
		return -1;
	}

	printf("\nObjects within %d mm of '%s' (ID: %u at %d,%d,%d):\n",
	       radius, target->name, obj_id,
	       target->position.x, target->position.y, target->position.z);

	for (i = 0; i < query_count && i < count; i++) {
		if (nearby_ids[i] != obj_id) {  /* Don't include self */
			for (int j = 0; j < count; j++) {
				if (objects[j].obj_id == nearby_ids[i]) {
					printf("  - '%s' (ID: %u) at (%d, %d, %d) - %s\n",
					       objects[j].name,
					       objects[j].obj_id,
					       objects[j].position.x,
					       objects[j].position.y,
					       objects[j].position.z,
					       type_to_string(objects[j].type));
					break;
				}
			}
		}
	}

	printf("\nTotal nearby: %u objects\n\n", query_count - 1);  /* -1 for self */

	free(nearby_ids);
	return 0;
}

/*
 * Command: viewspatial [zoom]
 *
 * Renders an ASCII 2D orthographic view of the spatial scene.
 * Shows top-down (XY plane) view with depth indicators.
 *
 * Depth indicators:
 *   * = object at camera Z depth
 *   + = object above camera
 *   - = object below camera
 *   ^ = far above (Z > 500mm)
 *   v = far below (Z < -500mm)
 *
 * Example:
 *   viewspatial       (default zoom 100%)
 *   viewspatial 50    (zoom 50%)
 *   viewspatial 200   (zoom 200%)
 */
static int cmd_viewspatial(int argc, char *argv[])
{
	uint32_t zoom = 100;
	int ret;

	if (argc > 2) {
		fprintf(stderr, "Usage: spatial_shell viewspatial [zoom]\n");
		return -1;
	}

	if (argc == 2) {
		zoom = (uint32_t)atoi(argv[1]);
		if (zoom < 10 || zoom > 400) {
			fprintf(stderr, "Zoom must be between 10 and 400\n");
			return -1;
		}
	}

	ret = sys_spatial_render_debug(zoom);

	if (ret != 0) {
		fprintf(stderr, "Failed to render spatial view\n");
		return -1;
	}

	return 0;
}

/*
 * Show help message
 */
static int cmd_help(int argc, char *argv[])
{
	printf("\n=== Benitos Spatial Shell ===\n\n");

	printf("Usage: spatial_shell <command> [args]\n\n");

	printf("Commands:\n");
	printf("  spawnobj <name> <x> <y> <z> <type>\n");
	printf("      Create new spatial object at position (x,y,z)\n");
	printf("      Types: sensor, actuator, display, controller, passive\n\n");

	printf("  movobj <id> <x> <y> <z>\n");
	printf("      Move object to new position\n\n");

	printf("  delobj <id>\n");
	printf("      Delete object from spatial system\n\n");

	printf("  listobjs\n");
	printf("      Show all active objects with their positions\n\n");

	printf("  nearby <id> <radius>\n");
	printf("      Find objects within radius (mm) of object\n\n");

	printf("  viewspatial [zoom]\n");
	printf("      Render ASCII top-down view of spatial scene\n");
	printf("      Zoom: 10-400 (default 100)\n\n");

	printf("  help\n");
	printf("      Show this help message\n\n");

	printf("Examples:\n");
	printf("  spatial_shell spawnobj temp_sensor 1000 2000 500 sensor\n");
	printf("  spatial_shell movobj 1 1500 2500 1000\n");
	printf("  spatial_shell nearby 1 1000\n");
	printf("  spatial_shell viewspatial 75\n\n");

	return 0;
}

/*
 * Main entry point
 */
int main(int argc, char *argv[])
{
	if (argc < 2) {
		cmd_help(0, NULL);
		return 1;
	}

	const char *command = argv[1];

	/* Adjust argc/argv for subcommands */
	int subcmd_argc = argc - 1;
	char **subcmd_argv = argv + 1;

	if (!strcmp(command, "spawnobj"))
		return cmd_spawnobj(subcmd_argc, subcmd_argv);
	else if (!strcmp(command, "movobj"))
		return cmd_movobj(subcmd_argc, subcmd_argv);
	else if (!strcmp(command, "delobj"))
		return cmd_delobj(subcmd_argc, subcmd_argv);
	else if (!strcmp(command, "listobjs"))
		return cmd_listobjs(subcmd_argc, subcmd_argv);
	else if (!strcmp(command, "nearby"))
		return cmd_nearby(subcmd_argc, subcmd_argv);
	else if (!strcmp(command, "viewspatial"))
		return cmd_viewspatial(subcmd_argc, subcmd_argv);
	else if (!strcmp(command, "help") || !strcmp(command, "-h") || !strcmp(command, "--help"))
		return cmd_help(subcmd_argc, subcmd_argv);
	else {
		fprintf(stderr, "Unknown command: %s\n", command);
		fprintf(stderr, "Use 'spatial_shell help' for usage\n");
		return 1;
	}

	return 0;
}
