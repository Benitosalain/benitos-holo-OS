/*
 * debug_renderer.h - Spatial Debug Renderer Header
 *
 * Provides ASCII visualization of spatial objects for debugging
 * and development purposes.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_DEBUG_RENDERER_H__
#define __KERNEL_DEBUG_RENDERER_H__

#include "spatial.h"

/*
 * Debug renderer context
 */
typedef struct {
	object_manager_t *obj_mgr;	/* Object manager reference */
	uint32_t view_width;		/* Viewport width (chars) */
	uint32_t view_height;		/* Viewport height (chars) */
	uint32_t zoom_level;		/* Zoom factor */
	spatial_coord_t camera_pos;	/* Camera position */
	char *framebuffer;		/* Rendering buffer */
} debug_renderer_t;

/*
 * Create debug renderer.
 */
debug_renderer_t *debug_renderer_create(object_manager_t *obj_mgr,
					uint32_t width, uint32_t height);

/*
 * Destroy debug renderer.
 */
int debug_renderer_destroy(debug_renderer_t *renderer);

/*
 * Render spatial scene to ASCII framebuffer.
 */
int debug_renderer_render(debug_renderer_t *renderer);

/*
 * Set camera position for viewport.
 */
int debug_renderer_set_camera(debug_renderer_t *renderer,
			      spatial_coord_t pos);

/*
 * Set zoom level.
 */
int debug_renderer_set_zoom(debug_renderer_t *renderer, uint32_t zoom);

/*
 * Get framebuffer contents (raw string).
 */
const char *debug_renderer_get_framebuffer(debug_renderer_t *renderer);

/*
 * Print framebuffer to stdout.
 */
void debug_renderer_print_frame(debug_renderer_t *renderer);

#endif /* __KERNEL_DEBUG_RENDERER_H__ */
