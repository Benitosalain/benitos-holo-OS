/*
 * drivers_module.c - Kernel Drivers Module Implementation
 *
 * Manages driver registration, initialization, and lifecycle.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "drivers_module.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Initialize drivers module */
drivers_module_t *drivers_module_init(void)
{
	drivers_module_t *mod = (drivers_module_t *)malloc(sizeof(drivers_module_t));
	if (!mod)
		return NULL;

	mod->drivers = (driver_descriptor_t *)malloc(sizeof(driver_descriptor_t) * MAX_DRIVERS);
	if (!mod->drivers) {
		free(mod);
		return NULL;
	}

	mod->driver_count = 0;
	mod->initialized = 1;

	memset(mod->drivers, 0, sizeof(driver_descriptor_t) * MAX_DRIVERS);

	printf("[Drivers Module] Initialized\n");

	return mod;
}

/* Destroy drivers module */
int drivers_module_destroy(drivers_module_t *mod)
{
	if (!mod)
		return -1;

	drivers_module_cleanup_all(mod);

	free(mod->drivers);
	free(mod);

	printf("[Drivers Module] Destroyed\n");
	return 0;
}

/* Register driver */
int drivers_module_register_driver(drivers_module_t *mod, driver_descriptor_t *driver)
{
	if (!mod || !driver || mod->driver_count >= MAX_DRIVERS)
		return -1;

	driver->driver_id = mod->driver_count;
	mod->drivers[mod->driver_count] = *driver;
	mod->driver_count++;

	printf("[Drivers Module] Registered driver %u: %s (type=%d)\n",
	       driver->driver_id, driver->name, driver->type);

	return driver->driver_id;
}

/* Unregister driver */
int drivers_module_unregister_driver(drivers_module_t *mod, uint32_t driver_id)
{
	uint32_t i;

	if (!mod || driver_id >= mod->driver_count)
		return -1;

	/* Call cleanup if registered */
	if (mod->drivers[driver_id].destroy_func) {
		mod->drivers[driver_id].destroy_func();
	}

	/* Shift remaining drivers */
	for (i = driver_id; i < mod->driver_count - 1; i++) {
		mod->drivers[i] = mod->drivers[i + 1];
	}

	mod->driver_count--;

	printf("[Drivers Module] Unregistered driver %u\n", driver_id);
	return 0;
}

/* Initialize all drivers */
int drivers_module_init_all(drivers_module_t *mod)
{
	uint32_t i, count = 0;

	if (!mod)
		return -1;

	for (i = 0; i < mod->driver_count; i++) {
		if (mod->drivers[i].init_func) {
			if (mod->drivers[i].init_func() == 0)
				count++;
		}
	}

	printf("[Drivers Module] Initialized %u/%u drivers\n", count, mod->driver_count);
	return 0;
}

/* Cleanup all drivers */
int drivers_module_cleanup_all(drivers_module_t *mod)
{
	uint32_t i, count = 0;

	if (!mod)
		return -1;

	for (i = 0; i < mod->driver_count; i++) {
		if (mod->drivers[i].destroy_func) {
			if (mod->drivers[i].destroy_func() == 0)
				count++;
		}
	}

	printf("[Drivers Module] Cleaned up %u/%u drivers\n", count, mod->driver_count);
	return 0;
}

/* Get driver by ID */
driver_descriptor_t *drivers_module_get_driver(drivers_module_t *mod, uint32_t driver_id)
{
	if (!mod || driver_id >= mod->driver_count)
		return NULL;

	return &mod->drivers[driver_id];
}

/* Get driver count */
uint32_t drivers_module_get_driver_count(drivers_module_t *mod)
{
	if (!mod)
		return 0;

	return mod->driver_count;
}

/* Dump module statistics */
void drivers_module_dump_stats(drivers_module_t *mod)
{
	uint32_t i;

	if (!mod)
		return;

	printf("\n=== Drivers Module Statistics ===\n");
	printf("Initialized: %s\n", mod->initialized ? "yes" : "no");
	printf("Total Drivers: %u\n", mod->driver_count);

	printf("\n=== Registered Drivers ===\n");
	for (i = 0; i < mod->driver_count; i++) {
		printf("%u. %s (type=%d)\n",
		       mod->drivers[i].driver_id,
		       mod->drivers[i].name,
		       mod->drivers[i].type);
	}
}
