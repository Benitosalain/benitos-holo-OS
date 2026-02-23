/*
 * scheduler_module.h - Scheduler Module Header
 *
 * Organizes all scheduler-related functionality including task scheduling,
 * AI optimization, and performance monitoring.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_SCHEDULER_MODULE_H__
#define __KERNEL_SCHEDULER_MODULE_H__

#include <stdint.h>

/* Forward declarations */
typedef struct scheduler scheduler_t;
typedef struct ai_daemon ai_daemon_t;

/* Scheduler module context */
typedef struct {
	scheduler_t *scheduler;		/* Main scheduler */
	ai_daemon_t *ai_daemon;		/* AI optimization daemon */
	uint8_t initialized;		/* Initialization flag */
	uint8_t ai_enabled;		/* AI optimization enabled */
} scheduler_module_t;

/* Module lifecycle */
scheduler_module_t *scheduler_module_init(uint32_t max_tasks, uint32_t max_ai_tasks);
int scheduler_module_destroy(scheduler_module_t *mod);
int scheduler_module_start(scheduler_module_t *mod);
int scheduler_module_stop(scheduler_module_t *mod);

/* Configuration */
int scheduler_module_enable_ai(scheduler_module_t *mod);
int scheduler_module_disable_ai(scheduler_module_t *mod);

/* Access to sub-modules */
scheduler_t *scheduler_module_get_scheduler(scheduler_module_t *mod);
ai_daemon_t *scheduler_module_get_ai_daemon(scheduler_module_t *mod);

/* Module statistics */
void scheduler_module_dump_stats(scheduler_module_t *mod);

#endif /* __KERNEL_SCHEDULER_MODULE_H__ */
