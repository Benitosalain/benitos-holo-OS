/*
 * drivers_module.h - Kernel Drivers Module Header
 *
 * Provides unified driver management and initialization interface.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_DRIVERS_MODULE_H__
#define __KERNEL_DRIVERS_MODULE_H__

#include <stdint.h>

/* Driver types */
typedef enum {
	DRIVER_TYPE_SENSOR,		/* Sensor driver */
	DRIVER_TYPE_ACTUATOR,		/* Actuator driver */
	DRIVER_TYPE_DISPLAY,		/* Display driver */
	DRIVER_TYPE_IO,			/* Generic I/O driver */
} driver_type_t;

/* Driver descriptor */
typedef struct {
	uint32_t driver_id;		/* Driver identifier */
	driver_type_t type;		/* Driver type */
	const char *name;		/* Driver name */
	int (*init_func)(void);		/* Initialization function */
	int (*destroy_func)(void);	/* Cleanup function */
	void *context;			/* Driver context */
} driver_descriptor_t;

#define MAX_DRIVERS 16

/* Drivers module context */
typedef struct {
	driver_descriptor_t *drivers;	/* Driver array */
	uint32_t driver_count;		/* Number of drivers */
	uint8_t initialized;		/* Initialization flag */
} drivers_module_t;

/* Module lifecycle */
drivers_module_t *drivers_module_init(void);
int drivers_module_destroy(drivers_module_t *mod);

/* Driver management */
int drivers_module_register_driver(drivers_module_t *mod, driver_descriptor_t *driver);
int drivers_module_unregister_driver(drivers_module_t *mod, uint32_t driver_id);
int drivers_module_init_all(drivers_module_t *mod);
int drivers_module_cleanup_all(drivers_module_t *mod);

/* Driver queries */
driver_descriptor_t *drivers_module_get_driver(drivers_module_t *mod, uint32_t driver_id);
uint32_t drivers_module_get_driver_count(drivers_module_t *mod);

/* Module statistics */
void drivers_module_dump_stats(drivers_module_t *mod);

#endif /* __KERNEL_DRIVERS_MODULE_H__ */
