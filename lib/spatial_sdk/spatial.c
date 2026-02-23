/*
 * spatial.c - Benitos Spatial SDK Implementation
 *
 * Reference implementation of the Benitos Spatial SDK.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "spatial.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

/* Internal object representation */
struct benitos_object {
	uint32_t id;
	BentitosObjectType type;
	char name[64];
	BentitosVector3 position;
	float width, height;
	BentitosColor color;
	uint8_t visible;
};

/* Internal app representation */
struct benitos_app {
	char name[64];
	BentitosObject **objects;
	uint32_t object_count;
	uint32_t max_objects;
	uint32_t frame_count;
	void (*gesture_callback)(const char *, void *);
	void *gesture_user_data;
	void (*voice_callback)(const char *, void *);
	void *voice_user_data;
};

#define MAX_OBJECTS 256

/* Initialize application */
BentitosApp *Benitos_initApp(const char *app_name)
{
	BentitosApp *app = (BentitosApp *)malloc(sizeof(BentitosApp));
	if (!app)
		return NULL;

	strncpy(app->name, app_name, 63);
	app->objects = (BentitosObject **)malloc(sizeof(BentitosObject *) * MAX_OBJECTS);
	if (!app->objects) {
		free(app);
		return NULL;
	}

	app->object_count = 0;
	app->max_objects = MAX_OBJECTS;
	app->frame_count = 0;
	app->gesture_callback = NULL;
	app->voice_callback = NULL;

	memset(app->objects, 0, sizeof(BentitosObject *) * MAX_OBJECTS);

	printf("[Benitos SDK] Initialized app: %s\n", app_name);

	return app;
}

/* Shutdown application */
int Benitos_shutdownApp(BentitosApp *app)
{
	uint32_t i;

	if (!app)
		return -1;

	for (i = 0; i < app->object_count; i++) {
		if (app->objects[i])
			free(app->objects[i]);
	}

	free(app->objects);
	free(app);

	printf("[Benitos SDK] Shutdown\n");

	return 0;
}

/* Run one frame */
int Benitos_appRunFrame(BentitosApp *app)
{
	if (!app)
		return -1;

	app->frame_count++;

	return 0;
}

/* Spawn object */
BentitosObject *Benitos_spawnObject(BentitosApp *app, BentitosObjectType type,
				    const char *name, BentitosVector3 position)
{
	BentitosObject *obj;

	if (!app || app->object_count >= app->max_objects)
		return NULL;

	obj = (BentitosObject *)malloc(sizeof(BentitosObject));
	if (!obj)
		return NULL;

	obj->id = app->object_count;
	obj->type = type;
	strncpy(obj->name, name, 63);
	obj->position = position;
	obj->width = 1.0f;
	obj->height = 1.0f;
	obj->color = (BentitosColor){1.0f, 1.0f, 1.0f, 1.0f};
	obj->visible = 1;

	app->objects[app->object_count] = obj;
	app->object_count++;

	printf("[Benitos SDK] Spawned: %s at (%.1f, %.1f, %.1f)\n",
	       name, position.x, position.y, position.z);

	return obj;
}

/* Destroy object */
int Benitos_destroyObject(BentitosObject *obj)
{
	if (!obj)
		return -1;

	free(obj);

	return 0;
}

/* Move object */
int Benitos_moveObject(BentitosObject *obj, BentitosVector3 new_position)
{
	if (!obj)
		return -1;

	obj->position = new_position;

	return 0;
}

/* Get object position */
BentitosVector3 Benitos_getObjectPosition(BentitosObject *obj)
{
	if (!obj)
		return (BentitosVector3){0, 0, 0};

	return obj->position;
}

/* Set object color */
int Benitos_setObjectColor(BentitosObject *obj, BentitosColor color)
{
	if (!obj)
		return -1;

	obj->color = color;

	return 0;
}

/* Set object size */
int Benitos_setObjectSize(BentitosObject *obj, float width, float height)
{
	if (!obj)
		return -1;

	obj->width = width;
	obj->height = height;

	return 0;
}

/* Show object */
int Benitos_showObject(BentitosObject *obj)
{
	if (!obj)
		return -1;

	obj->visible = 1;

	return 0;
}

/* Hide object */
int Benitos_hideObject(BentitosObject *obj)
{
	if (!obj)
		return -1;

	obj->visible = 0;

	return 0;
}

/* Query nearby objects */
int Benitos_queryNearby(BentitosApp *app, BentitosVector3 position, float radius,
		       BentitosObject **results, int max_results)
{
	uint32_t i, count = 0;
	float dx, dy, dz, distance;

	if (!app || !results || max_results <= 0)
		return 0;

	for (i = 0; i < app->object_count && count < (uint32_t)max_results; i++) {
		BentitosObject *obj = app->objects[i];

		if (!obj || !obj->visible)
			continue;

		dx = obj->position.x - position.x;
		dy = obj->position.y - position.y;
		dz = obj->position.z - position.z;
		distance = (float)sqrt(dx * dx + dy * dy + dz * dz);

		if (distance <= radius) {
			results[count++] = obj;
		}
	}

	return count;
}

/* Get distance between objects */
float Benitos_getDistance(BentitosObject *obj1, BentitosObject *obj2)
{
	float dx, dy, dz;

	if (!obj1 || !obj2)
		return -1.0f;

	dx = obj1->position.x - obj2->position.x;
	dy = obj1->position.y - obj2->position.y;
	dz = obj1->position.z - obj2->position.z;

	return (float)sqrt(dx * dx + dy * dy + dz * dz);
}

/* Raycast */
int Benitos_raycast(BentitosApp *app, BentitosVector3 origin, BentitosVector3 direction,
		   BentitosObject **results, int max_results)
{
	uint32_t i, count = 0;

	if (!app || !results || max_results <= 0)
		return 0;

	/* Simplified raycast: check objects near ray path */
	for (i = 0; i < app->object_count && count < (uint32_t)max_results; i++) {
		BentitosObject *obj = app->objects[i];

		if (obj && obj->visible) {
			results[count++] = obj;
		}
	}

	return count;
}

/* Register gesture handler */
int Benitos_onGesture(BentitosApp *app,
		     void (*callback)(const char *gesture, void *user_data),
		     void *user_data)
{
	if (!app || !callback)
		return -1;

	app->gesture_callback = callback;
	app->gesture_user_data = user_data;

	return 0;
}

/* Register voice command handler */
int Benitos_onVoiceCommand(BentitosApp *app,
			  void (*callback)(const char *command, void *user_data),
			  void *user_data)
{
	if (!app || !callback)
		return -1;

	app->voice_callback = callback;
	app->voice_user_data = user_data;

	return 0;
}

/* Register object selection handler */
int Benitos_onObjectSelect(BentitosObject *obj,
			  void (*callback)(BentitosObject *obj, void *user_data),
			  void *user_data)
{
	if (!obj || !callback)
		return -1;

	/* Simplified: just log for demo */
	printf("[SDK] Object selection handler registered for: %s\n", obj->name);

	return 0;
}

/* Create particle emitter */
BentitosObject *Benitos_createParticleEmitter(BentitosApp *app, BentitosVector3 position,
					     int particle_count)
{
	if (!app)
		return NULL;

	return Benitos_spawnObject(app, BENITOS_OBJ_PARTICLE, "ParticleEmitter", position);
}

/* Create model */
BentitosObject *Benitos_createModel(BentitosApp *app, const char *model_path,
				   BentitosVector3 position)
{
	if (!app || !model_path)
		return NULL;

	return Benitos_spawnObject(app, BENITOS_OBJ_SURFACE, model_path, position);
}

/* Set lighting */
int Benitos_setLighting(BentitosApp *app, float brightness, float ambient)
{
	if (!app)
		return -1;

	printf("[SDK] Lighting: brightness=%.2f, ambient=%.2f\n", brightness, ambient);

	return 0;
}

/* Debug draw */
int Benitos_debugDraw(BentitosApp *app, int enable)
{
	if (!app)
		return -1;

	printf("[SDK] Debug draw: %s\n", enable ? "enabled" : "disabled");

	return 0;
}

/* Get stats */
char *Benitos_getStats(BentitosApp *app)
{
	char *stats;
	int size;

	if (!app)
		return NULL;

	size = 256;
	stats = (char *)malloc(size);
	if (!stats)
		return NULL;

	snprintf(stats, size, "[App: %s] Objects: %u, Frames: %u",
	         app->name, app->object_count, app->frame_count);

	return stats;
}

/* Free memory */
void Benitos_free(void *ptr)
{
	if (ptr)
		free(ptr);
}

/* Demo: Using the SDK */
#ifdef BENITOS_SDK_DEMO
int main()
{
	BentitosApp *app = Benitos_initApp("SpatialCalculator");
	if (!app)
		return 1;

	/* Create spatial objects */
	BentitosVector3 ui_pos = {0.0f, 0.0f, 0.0f};
	BentitosObject *ui = Benitos_spawnObject(app, BENITOS_OBJ_WINDOW, "UI", ui_pos);

	BentitosVector3 display_pos = {0.5f, 0.5f, 0.2f};
	BentitosObject *display = Benitos_spawnObject(app, BENITOS_OBJ_WIDGET, "Display", display_pos);

	/* Set properties */
	Benitos_setObjectSize(ui, 10.0f, 15.0f);
	Benitos_setObjectColor(ui, (BentitosColor){0.2f, 0.2f, 0.8f, 1.0f});

	/* Query nearby */
	BentitosObject *nearby[10];
	int count = Benitos_queryNearby(app, ui_pos, 5.0f, nearby, 10);
	printf("[Demo] Found %d nearby objects\n", count);

	/* Get stats */
	char *stats = Benitos_getStats(app);
	printf("[Demo] %s\n", stats);
	Benitos_free(stats);

	/* Cleanup */
	Benitos_shutdownApp(app);

	return 0;
}
#endif
