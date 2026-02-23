/*
 * debug_renderer.c - Spatial Debug Renderer Implementation
 *
 * Provides ASCII 2D projection of spatial scene for debugging.
 * Top-down orthographic projection with object markers.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "debug_renderer.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define DEFAULT_ZOOM	100	/* 100 = 1:1, 50 = 2x zoom in */

/*
 * Create debug renderer.
 */
debug_renderer_t *debug_renderer_create(object_manager_t *obj_mgr,
					uint32_t width,
					uint32_t height)
{
	debug_renderer_t *renderer;
	uint32_t framebuffer_size;

	if (!obj_mgr || width == 0 || height == 0)
		return NULL;

	renderer = (debug_renderer_t *)malloc(sizeof(debug_renderer_t));
	if (!renderer)
		return NULL;

	framebuffer_size = width * height + 1;
	renderer->framebuffer = (char *)malloc(framebuffer_size);
	if (!renderer->framebuffer) {
		free(renderer);
		return NULL;
	}

	renderer->obj_mgr = obj_mgr;
	renderer->view_width = width;
	renderer->view_height = height;
	renderer->zoom_level = DEFAULT_ZOOM;
	renderer->camera_pos = (spatial_coord_t){0, 0, 0};

	memset(renderer->framebuffer, ' ', framebuffer_size - 1);
	renderer->framebuffer[framebuffer_size - 1] = '\0';

	printf("[Debug Renderer] Created: %ux%u\n", width, height);

	return renderer;
}

/*
 * Destroy debug renderer.
 */
int debug_renderer_destroy(debug_renderer_t *renderer)
{
	if (!renderer)
		return -1;

	if (renderer->framebuffer)
		free(renderer->framebuffer);

	free(renderer);

	printf("[Debug Renderer] Destroyed\n");

	return 0;
}

/*
 * Set camera position.
 */
int debug_renderer_set_camera(debug_renderer_t *renderer,
			      spatial_coord_t pos)
{
	if (!renderer)
		return -1;

	renderer->camera_pos = pos;
	return 0;
}

/*
 * Set zoom level (percentage).
 */
int debug_renderer_set_zoom(debug_renderer_t *renderer, uint32_t zoom)
{
	if (!renderer || zoom == 0)
		return -1;

	renderer->zoom_level = zoom;
	return 0;
}

/*
 * Render spatial scene to 2D ASCII.
 *
 * Top-down view (looking down at XY plane):
 * - X axis = horizontal (left-right)
 * - Y axis = vertical (up-down)
 * - Z axis = depth (out of page)
 *
 * Characters:
 * - '*' = object at camera depth (Z=0)
 * - '.' = object above (Z>0)
 * - ',' = object below (Z<0)
 * - '+' = multiple objects at same location
 */
int debug_renderer_render(debug_renderer_t *renderer)
{
	uint32_t i, x, y;
	spatial_object_t *obj;
	int screen_x, screen_y;
	int32_t dx, dy;
	uint32_t fbpos;
	char cell;

	if (!renderer || !renderer->obj_mgr)
		return -1;

	/* Clear framebuffer */
	memset(renderer->framebuffer, ' ',
	       renderer->view_width * renderer->view_height);

	/* Draw grid background */
	for (y = 0; y < renderer->view_height; y++) {
		for (x = 0; x < renderer->view_width; x++) {
			fbpos = y * renderer->view_width + x;

			if (x % 10 == 0 || y % 5 == 0)
				renderer->framebuffer[fbpos] = '.';
		}
	}

	/* Draw objects */
	for (i = 0; i < renderer->obj_mgr->object_count; i++) {
		obj = &renderer->obj_mgr->objects[i];
		if (!obj->active)
			continue;

		/* Project 3D position to 2D screen */
		dx = obj->position.x - renderer->camera_pos.x;
		dy = obj->position.y - renderer->camera_pos.y;

		/* Apply zoom */
		dx = (dx * renderer->zoom_level) / 100;
		dy = (dy * renderer->zoom_level) / 100;

		/* Convert to screen coordinates (center of viewport) */
		screen_x = (renderer->view_width / 2) + (dx / 100);
		screen_y = (renderer->view_height / 2) - (dy / 100);

		/* Check bounds */
		if (screen_x < 0 || screen_x >= (int32_t)renderer->view_width ||
		    screen_y < 0 || screen_y >= (int32_t)renderer->view_height)
			continue;

		fbpos = screen_y * renderer->view_width + screen_x;

		/* Choose character based on Z (depth) */
		if (obj->position.z > 500)		/* Far above */
			cell = '^';
		else if (obj->position.z > 0)		/* Above */
			cell = '+';
		else if (obj->position.z < -500)	/* Far below */
			cell = 'v';
		else if (obj->position.z < 0)		/* Below */
			cell = '-';
		else					/* At camera depth */
			cell = '*';

		/* Only overwrite space or same character */
		if (renderer->framebuffer[fbpos] == ' ' ||
		    renderer->framebuffer[fbpos] == '.')
			renderer->framebuffer[fbpos] = cell;
		else if (renderer->framebuffer[fbpos] != cell &&
			 renderer->framebuffer[fbpos] != '+')
			renderer->framebuffer[fbpos] = '+';	/* Collision */
	}

	renderer->framebuffer[renderer->view_width * renderer->view_height] = '\0';

	return 0;
}

/*
 * Get framebuffer contents.
 */
const char *debug_renderer_get_framebuffer(debug_renderer_t *renderer)
{
	if (!renderer)
		return NULL;

	return renderer->framebuffer;
}

/*
 * Print rendered frame to stdout.
 */
void debug_renderer_print_frame(debug_renderer_t *renderer)
{
	uint32_t x, y;

	if (!renderer || !renderer->framebuffer)
		return;

	printf("\n[Spatial Debug View] Camera: (%d,%d,%d) Zoom: %u%%\n",
	       renderer->camera_pos.x, renderer->camera_pos.y,
	       renderer->camera_pos.z, renderer->zoom_level);

	printf("┌");
	for (x = 0; x < renderer->view_width; x++)
		printf("─");
	printf("┐\n");

	for (y = 0; y < renderer->view_height; y++) {
		printf("│");
		for (x = 0; x < renderer->view_width; x++)
			printf("%c", renderer->framebuffer[
				y * renderer->view_width + x]);
		printf("│\n");
	}

	printf("└");
	for (x = 0; x < renderer->view_width; x++)
		printf("─");
	printf("┘\n");

	printf("Legend: * at depth, + above, - below, ^ far up, v far down\n");
}
