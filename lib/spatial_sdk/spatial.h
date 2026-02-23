/*
 * spatial.h - Benitos Spatial SDK
 *
 * Developer-facing API for building spatial applications on Benitos OS.
 * Provides simple abstractions for 3D object management and spatial queries.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __BENITOS_SPATIAL_SDK_H__
#define __BENITOS_SPATIAL_SDK_H__

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
   BENITOS SPATIAL SDK - PUBLIC API
   ============================================================================ */

/* Opaque types */
typedef struct benitos_object BentitosObject;
typedef struct benitos_app BentitosApp;

/* 3D Vector */
typedef struct {
	float x, y, z;
} BentitosVector3;

/* Color in RGB */
typedef struct {
	float r, g, b, a;
} BentitosColor;

/* Object types */
typedef enum {
	BENITOS_OBJ_WINDOW,
	BENITOS_OBJ_WIDGET,
	BENITOS_OBJ_SURFACE,
	BENITOS_OBJ_PARTICLE,
} BentitosObjectType;

/* ============================================================================
   APPLICATION LIFECYCLE
   ============================================================================ */

/**
 * Benitos_initApp - Initialize a spatial application
 * @app_name: Name of the application
 * @returns: App context or NULL on error
 *
 * Example:
 *   BentitosApp *app = Benitos_initApp("MyCalculator");
 */
BentitosApp *Benitos_initApp(const char *app_name);

/**
 * Benitos_shutdownApp - Shutdown application
 * @app: Application context
 */
int Benitos_shutdownApp(BentitosApp *app);

/**
 * Benitos_appRunFrame - Process one frame
 * @app: Application context
 */
int Benitos_appRunFrame(BentitosApp *app);

/* ============================================================================
   OBJECT MANAGEMENT
   ============================================================================ */

/**
 * Benitos_spawnObject - Create spatial object
 * @app: Application context
 * @type: Type of object
 * @name: Object name
 * @position: Initial 3D position
 * @returns: Object handle or NULL on error
 *
 * Example:
 *   BentitosVector3 pos = {1.0f, 2.0f, 3.0f};
 *   BentitosObject *calc_ui = Benitos_spawnObject(app, BENITOS_OBJ_WINDOW, "UI", pos);
 */
BentitosObject *Benitos_spawnObject(BentitosApp *app, BentitosObjectType type,
				    const char *name, BentitosVector3 position);

/**
 * Benitos_destroyObject - Destroy spatial object
 * @obj: Object to destroy
 */
int Benitos_destroyObject(BentitosObject *obj);

/**
 * Benitos_moveObject - Reposition object in space
 * @obj: Object to move
 * @new_position: New 3D position
 * @returns: 0 on success, -1 on error
 *
 * Example:
 *   BentitosVector3 new_pos = {0.0f, 1.0f, 2.0f};
 *   Benitos_moveObject(calc_ui, new_pos);
 */
int Benitos_moveObject(BentitosObject *obj, BentitosVector3 new_position);

/**
 * Benitos_getObjectPosition - Query object position
 * @obj: Object to query
 * @returns: Current position
 */
BentitosVector3 Benitos_getObjectPosition(BentitosObject *obj);

/**
 * Benitos_setObjectColor - Set object color
 * @obj: Object to modify
 * @color: RGBA color
 */
int Benitos_setObjectColor(BentitosObject *obj, BentitosColor color);

/**
 * Benitos_setObjectSize - Set object dimensions
 * @obj: Object to modify
 * @width, @height: Dimensions
 */
int Benitos_setObjectSize(BentitosObject *obj, float width, float height);

/**
 * Benitos_showObject - Make object visible
 * @obj: Object to show
 */
int Benitos_showObject(BentitosObject *obj);

/**
 * Benitos_hideObject - Hide object
 * @obj: Object to hide
 */
int Benitos_hideObject(BentitosObject *obj);

/* ============================================================================
   SPATIAL QUERIES
   ============================================================================ */

/**
 * Benitos_queryNearby - Find objects near position
 * @app: Application context
 * @position: Query position
 * @radius: Search radius
 * @results: Output array for results
 * @max_results: Maximum number of results
 * @returns: Number of results found
 *
 * Example:
 *   BentitosVector3 search = {0.0f, 0.0f, 0.0f};
 *   BentitosObject *nearby[10];
 *   int count = Benitos_queryNearby(app, search, 5.0f, nearby, 10);
 */
int Benitos_queryNearby(BentitosApp *app, BentitosVector3 position, float radius,
		       BentitosObject **results, int max_results);

/**
 * Benitos_getDistance - Calculate distance between two objects
 * @obj1, @obj2: Objects to measure
 * @returns: Distance in 3D space
 */
float Benitos_getDistance(BentitosObject *obj1, BentitosObject *obj2);

/**
 * Benitos_raycast - Cast ray and detect intersections
 * @app: Application context
 * @origin: Ray origin
 * @direction: Ray direction
 * @results: Output array for hit objects
 * @max_results: Maximum hits
 * @returns: Number of objects hit
 */
int Benitos_raycast(BentitosApp *app, BentitosVector3 origin, BentitosVector3 direction,
		   BentitosObject **results, int max_results);

/* ============================================================================
   INTERACTION & EVENTS
   ============================================================================ */

/**
 * Benitos_onGesture - Register gesture handler
 * @app: Application context
 * @callback: Function called on gesture
 * @user_data: Context passed to callback
 */
int Benitos_onGesture(BentitosApp *app,
		     void (*callback)(const char *gesture, void *user_data),
		     void *user_data);

/**
 * Benitos_onVoiceCommand - Register voice command handler
 * @app: Application context
 * @callback: Function called on voice command
 * @user_data: Context passed to callback
 */
int Benitos_onVoiceCommand(BentitosApp *app,
			  void (*callback)(const char *command, void *user_data),
			  void *user_data);

/**
 * Benitos_onObjectSelect - Register object selection handler
 * @obj: Object to monitor
 * @callback: Function called when selected
 * @user_data: Context passed to callback
 */
int Benitos_onObjectSelect(BentitosObject *obj,
			  void (*callback)(BentitosObject *obj, void *user_data),
			  void *user_data);

/* ============================================================================
   RENDERING & VISUALS
   ============================================================================ */

/**
 * Benitos_createParticleEmitter - Create particle effect
 * @app: Application context
 * @position: Emitter position
 * @particle_count: Number of particles
 * @returns: Particle object
 */
BentitosObject *Benitos_createParticleEmitter(BentitosApp *app, BentitosVector3 position,
					     int particle_count);

/**
 * Benitos_createModel - Load 3D model
 * @app: Application context
 * @model_path: Path to model file
 * @position: Position to spawn
 * @returns: Model object
 */
BentitosObject *Benitos_createModel(BentitosApp *app, const char *model_path,
				   BentitosVector3 position);

/**
 * Benitos_setLighting - Configure spatial lighting
 * @app: Application context
 * @brightness: 0.0-1.0
 * @ambient: Ambient light level 0.0-1.0
 */
int Benitos_setLighting(BentitosApp *app, float brightness, float ambient);

/* ============================================================================
   DEBUGGING & DIAGNOSTICS
   ============================================================================ */

/**
 * Benitos_debugDraw - Enable debug visualization
 * @app: Application context
 * @enable: 1 to enable, 0 to disable
 */
int Benitos_debugDraw(BentitosApp *app, int enable);

/**
 * Benitos_getStats - Get application statistics
 * @app: Application context
 * @returns: Stats string (malloc'd, free with Benitos_free)
 */
char *Benitos_getStats(BentitosApp *app);

/**
 * Benitos_free - Free allocated memory
 * @ptr: Pointer to free
 */
void Benitos_free(void *ptr);

#ifdef __cplusplus
}
#endif

#endif /* __BENITOS_SPATIAL_SDK_H__ */
