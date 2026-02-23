/*
 * spatial_desktop.c - Spatial Desktop Environment Simulator
 *
 * Simulates a holographic spatial desktop with floating windows,
 * spatial awareness, and gesture-based interaction.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAX_SPATIAL_APPS 16
#define DESKTOP_WIDTH   80
#define DESKTOP_HEIGHT  24
#define DESKTOP_DEPTH   10

/* Spatial application window */
typedef struct {
	uint32_t app_id;
	char name[64];
	float x, y, z;			/* 3D position */
	uint32_t width, height;		/* Window dimensions */
	uint8_t visible;		/* Visibility flag */
	uint32_t focus_level;		/* Focus depth (z-layer) */
} spatial_window_t;

/* Desktop environment */
typedef struct {
	spatial_window_t *windows;
	uint32_t window_count;
	uint32_t focused_window;	/* Currently focused app */
	float camera_x, camera_y, camera_z; /* Viewer position */
	uint8_t rendering;		/* Active rendering */
} spatial_desktop_t;

/* Initialize spatial desktop */
spatial_desktop_t *spatial_desktop_init(void)
{
	spatial_desktop_t *desktop = (spatial_desktop_t *)malloc(sizeof(spatial_desktop_t));
	if (!desktop)
		return NULL;

	desktop->windows = (spatial_window_t *)malloc(sizeof(spatial_window_t) * MAX_SPATIAL_APPS);
	if (!desktop->windows) {
		free(desktop);
		return NULL;
	}

	desktop->window_count = 0;
	desktop->focused_window = 0;
	desktop->camera_x = 0.0f;
	desktop->camera_y = 0.0f;
	desktop->camera_z = -5.0f;
	desktop->rendering = 1;

	printf("[Spatial Desktop] Initialized (resolution: %d x %d, depth: %d)\n",
	       DESKTOP_WIDTH, DESKTOP_HEIGHT, DESKTOP_DEPTH);

	return desktop;
}

/* Open spatial application */
uint32_t spatial_desktop_open_app(spatial_desktop_t *desktop, const char *name,
				   float x, float y, float z)
{
	spatial_window_t *window;

	if (!desktop || desktop->window_count >= MAX_SPATIAL_APPS)
		return 0;

	window = &desktop->windows[desktop->window_count];
	window->app_id = desktop->window_count;
	strncpy(window->name, name, 63);
	window->x = x;
	window->y = y;
	window->z = z;
	window->width = 40;
	window->height = 12;
	window->visible = 1;
	window->focus_level = desktop->window_count;

	desktop->window_count++;
	desktop->focused_window = window->app_id;

	printf("[Spatial Desktop] Opened: %s at (%.1f, %.1f, %.1f)\n", name, x, y, z);

	return window->app_id;
}

/* Move window in 3D space */
int spatial_desktop_move_window(spatial_desktop_t *desktop, uint32_t app_id,
				float x, float y, float z)
{
	if (!desktop || app_id >= desktop->window_count)
		return -1;

	desktop->windows[app_id].x = x;
	desktop->windows[app_id].y = y;
	desktop->windows[app_id].z = z;

	printf("[Spatial Desktop] Moved %s to (%.1f, %.1f, %.1f)\n",
	       desktop->windows[app_id].name, x, y, z);

	return 0;
}

/* Close spatial application */
int spatial_desktop_close_app(spatial_desktop_t *desktop, uint32_t app_id)
{
	uint32_t i;

	if (!desktop || app_id >= desktop->window_count)
		return -1;

	printf("[Spatial Desktop] Closed: %s\n", desktop->windows[app_id].name);

	for (i = app_id; i < desktop->window_count - 1; i++) {
		desktop->windows[i] = desktop->windows[i + 1];
	}

	desktop->window_count--;
	return 0;
}

/* Focus window (bring to foreground depth) */
int spatial_desktop_focus_window(spatial_desktop_t *desktop, uint32_t app_id)
{
	if (!desktop || app_id >= desktop->window_count)
		return -1;

	desktop->focused_window = app_id;
	printf("[Spatial Desktop] Focused: %s\n", desktop->windows[app_id].name);

	return 0;
}

/* Render spatial desktop to ASCII */
void spatial_desktop_render_ascii(spatial_desktop_t *desktop)
{
	uint32_t i, x, y;
	char screen[DESKTOP_HEIGHT][DESKTOP_WIDTH];

	if (!desktop)
		return;

	/* Clear screen buffer */
	for (y = 0; y < DESKTOP_HEIGHT; y++) {
		for (x = 0; x < DESKTOP_WIDTH; x++) {
			screen[y][x] = ' ';
		}
	}

	/* Render each window (back to front) */
	for (i = 0; i < desktop->window_count; i++) {
		spatial_window_t *win = &desktop->windows[i];
		uint32_t screen_x, screen_y;

		if (!win->visible)
			continue;

		/* Project 3D position to 2D screen space (simple perspective) */
		/* Farther away (larger z) = smaller and higher on screen */
		float depth_factor = (10.0f - (win->z + 5.0f)) / 10.0f;
		if (depth_factor < 0.3f) depth_factor = 0.3f; /* Minimum visibility */

		screen_x = (uint32_t)(win->x + DESKTOP_WIDTH / 2);
		screen_y = (uint32_t)(win->y + DESKTOP_HEIGHT / 3);

		/* Clamp to screen bounds */
		if (screen_x >= DESKTOP_WIDTH)
			screen_x = DESKTOP_WIDTH - 1;
		if (screen_y >= DESKTOP_HEIGHT)
			screen_y = DESKTOP_HEIGHT - 1;

		/* Draw window border */
		if (screen_y > 0 && screen_x > 0) {
			char border_char = (i == desktop->focused_window) ? '*' : '=';

			/* Title bar */
			for (x = 0; x < (uint32_t)(win->width * depth_factor) && screen_x + x < DESKTOP_WIDTH; x++) {
				screen[screen_y][screen_x + x] = border_char;
			}

			/* Depth indicator: z position as symbol */
			if (win->z < -2.0f) {
				screen[screen_y][screen_x] = '#'; /* Far away */
			} else if (win->z > 2.0f) {
				screen[screen_y][screen_x] = '@'; /* Close */
			}
		}
	}

	/* Print screen */
	printf("\033[2J\033[H"); /* Clear screen ANSI code */
	printf("╔════════════════ BENITOS SPATIAL DESKTOP ════════════════╗\n");

	for (y = 0; y < DESKTOP_HEIGHT; y++) {
		printf("║ ");
		for (x = 0; x < DESKTOP_WIDTH; x++) {
			printf("%c", screen[y][x]);
		}
		printf(" ║\n");
	}

	printf("╚═══════════════════════════════════════════════════════════╝\n");
	printf("[Camera Position] (%.1f, %.1f, %.1f)\n",
	       desktop->camera_x, desktop->camera_y, desktop->camera_z);
	printf("[Windows Visible] %u\n", desktop->window_count);
}

/* Simulate gesture: pinch-to-zoom */
void spatial_desktop_gesture_zoom(spatial_desktop_t *desktop, float zoom_factor)
{
	if (!desktop)
		return;

	desktop->camera_z *= zoom_factor;

	printf("[Gesture] Zoom: %.2f (camera_z=%.1f)\n", zoom_factor, desktop->camera_z);
}

/* Simulate gesture: rotate view */
void spatial_desktop_gesture_rotate(spatial_desktop_t *desktop, float angle)
{
	if (!desktop)
		return;

	printf("[Gesture] Rotate: %.1f degrees\n", angle);
	/* Would implement 3D rotation matrix here */
}

/* Simulate voice command */
int spatial_desktop_voice_command(spatial_desktop_t *desktop, const char *command)
{
	if (!desktop || !command)
		return -1;

	if (strcmp(command, "open calculator") == 0) {
		spatial_desktop_open_app(desktop, "Calculator", 2.0f, 1.0f, 0.0f);
		return 0;
	} else if (strcmp(command, "open browser") == 0) {
		spatial_desktop_open_app(desktop, "Browser", -2.0f, -1.0f, 1.0f);
		return 0;
	} else if (strcmp(command, "arrange") == 0) {
		/* Auto-arrange windows */
		uint32_t i;
		for (i = 0; i < desktop->window_count; i++) {
			float angle = (float)i / desktop->window_count * 6.28f;
			desktop->windows[i].x = 3.0f * (float)cos((double)angle);
			desktop->windows[i].y = 2.0f * (float)sin((double)angle);
		}
		printf("[Voice] Arranged windows\n");
		return 0;
	}

	printf("[Voice] Unknown command: %s\n", command);
	return -1;
}

/* Cleanup */
int spatial_desktop_destroy(spatial_desktop_t *desktop)
{
	if (!desktop)
		return -1;

	free(desktop->windows);
	free(desktop);

	printf("[Spatial Desktop] Destroyed\n");
	return 0;
}

/* Demo: Interactive spatial desktop */
#ifdef SPATIAL_DESKTOP_DEMO
int main()
{
	spatial_desktop_t *desktop = spatial_desktop_init();
	if (!desktop)
		return 1;

	/* Open some apps */
	spatial_desktop_open_app(desktop, "Calculator", 0.0f, 0.0f, 0.0f);
	spatial_desktop_open_app(desktop, "Browser", 3.0f, -2.0f, -1.5f);
	spatial_desktop_open_app(desktop, "Terminal", -2.0f, 1.0f, 1.0f);

	/* Render initial state */
	spatial_desktop_render_ascii(desktop);

	/* Simulate interactions */
	printf("\n[Simulation] Moving Calculator...\n");
	spatial_desktop_move_window(desktop, 0, 1.5f, 0.5f, 0.0f);
	spatial_desktop_render_ascii(desktop);

	printf("\n[Simulation] Gesture: Pinch to zoom...\n");
	spatial_desktop_gesture_zoom(desktop, 1.2f);

	printf("\n[Simulation] Voice: 'open browser'...\n");
	spatial_desktop_voice_command(desktop, "open browser");
	spatial_desktop_render_ascii(desktop);

	printf("\n[Simulation] Voice: 'arrange'...\n");
	spatial_desktop_voice_command(desktop, "arrange");
	spatial_desktop_render_ascii(desktop);

	spatial_desktop_destroy(desktop);

	return 0;
}
#endif
