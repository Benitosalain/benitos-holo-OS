/*
 * kernel.h - Main Kernel Coordinator Header
 *
 * Provides unified kernel initialization and coordination of all subsystems.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_CORE_KERNEL_H__
#define __KERNEL_CORE_KERNEL_H__

#include <stdint.h>

/* Forward declarations */
typedef struct mm_module mm_module_t;
typedef struct ipc_module ipc_module_t;
typedef struct scheduler_module scheduler_module_t;
typedef struct spatial_module spatial_module_t;
typedef struct security_module security_module_t;
typedef struct drivers_module drivers_module_t;

/* Kernel status */
typedef enum {
	KERNEL_STATUS_UNINITIALIZED,
	KERNEL_STATUS_INITIALIZING,
	KERNEL_STATUS_RUNNING,
	KERNEL_STATUS_SHUTTING_DOWN,
	KERNEL_STATUS_HALTED,
} kernel_status_t;

/* Main kernel context */
typedef struct {
	kernel_status_t status;		/* Kernel status */
	mm_module_t *mm;		/* Memory management */
	ipc_module_t *ipc;		/* Inter-process communication */
	scheduler_module_t *scheduler;	/* Task scheduling */
	spatial_module_t *spatial;	/* Spatial management */
	security_module_t *security;	/* Security monitoring */
	drivers_module_t *drivers;	/* Device drivers */
	uint64_t boot_time;		/* Boot timestamp */
	uint64_t uptime;		/* Uptime counter */
} kernel_t;

/* Kernel lifecycle */
kernel_t *kernel_init(void);
int kernel_start(kernel_t *kernel);
int kernel_shutdown(kernel_t *kernel);
int kernel_destroy(kernel_t *kernel);

/* Module access */
mm_module_t *kernel_get_mm(kernel_t *kernel);
ipc_module_t *kernel_get_ipc(kernel_t *kernel);
scheduler_module_t *kernel_get_scheduler(kernel_t *kernel);
spatial_module_t *kernel_get_spatial(kernel_t *kernel);
security_module_t *kernel_get_security(kernel_t *kernel);
drivers_module_t *kernel_get_drivers(kernel_t *kernel);

/* Kernel status */
kernel_status_t kernel_get_status(kernel_t *kernel);
void kernel_set_status(kernel_t *kernel, kernel_status_t status);

/* System diagnostics */
void kernel_dump_all_stats(kernel_t *kernel);
void kernel_health_check(kernel_t *kernel);

#endif /* __KERNEL_CORE_KERNEL_H__ */
