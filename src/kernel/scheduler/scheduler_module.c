/*
 * scheduler_module.c - Scheduler Module Implementation
 *
 * Integrates scheduler and AI daemon as a unified module.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "scheduler_module.h"
#include "../../../include/scheduler.h"
#include "../../../include/ai_daemon.h"
#include <stdlib.h>
#include <stdio.h>

/* Initialize scheduler module */
scheduler_module_t *scheduler_module_init(uint32_t max_tasks, uint32_t max_ai_tasks)
{
	scheduler_module_t *mod = (scheduler_module_t *)malloc(sizeof(scheduler_module_t));
	if (!mod)
		return NULL;

	scheduler_config_t config = {
		.time_quantum_base = 50,
		.preemption_enabled = 1,
		.ai_optimization = 1,
		.max_tasks = max_tasks,
		.idle_threshold = 10
	};

	mod->scheduler = scheduler_init(&config);
	if (!mod->scheduler) {
		free(mod);
		return NULL;
	}

	mod->ai_daemon = ai_daemon_init(max_ai_tasks, 512);
	if (!mod->ai_daemon) {
		scheduler_destroy(mod->scheduler);
		free(mod);
		return NULL;
	}

	/* Connect components */
	scheduler_enable_ai(mod->scheduler, mod->ai_daemon);
	mod->ai_enabled = 1;
	mod->initialized = 1;

	printf("[Scheduler Module] Initialized: max_tasks=%u, ai_enabled=yes\n", max_tasks);

	return mod;
}

/* Destroy scheduler module */
int scheduler_module_destroy(scheduler_module_t *mod)
{
	if (!mod)
		return -1;

	if (mod->scheduler)
		scheduler_destroy(mod->scheduler);

	if (mod->ai_daemon)
		ai_daemon_destroy(mod->ai_daemon);

	free(mod);

	printf("[Scheduler Module] Destroyed\n");
	return 0;
}

/* Start scheduler module */
int scheduler_module_start(scheduler_module_t *mod)
{
	if (!mod || !mod->initialized)
		return -1;

	scheduler_start(mod->scheduler);

	if (mod->ai_enabled)
		ai_daemon_start(mod->ai_daemon, AI_MODE_OPTIMIZING);

	printf("[Scheduler Module] Started\n");
	return 0;
}

/* Stop scheduler module */
int scheduler_module_stop(scheduler_module_t *mod)
{
	if (!mod || !mod->initialized)
		return -1;

	scheduler_stop(mod->scheduler);
	ai_daemon_stop(mod->ai_daemon);

	printf("[Scheduler Module] Stopped\n");
	return 0;
}

/* Enable AI optimization */
int scheduler_module_enable_ai(scheduler_module_t *mod)
{
	if (!mod || !mod->scheduler || !mod->ai_daemon)
		return -1;

	mod->ai_enabled = 1;
	ai_daemon_start(mod->ai_daemon, AI_MODE_OPTIMIZING);

	printf("[Scheduler Module] AI enabled\n");
	return 0;
}

/* Disable AI optimization */
int scheduler_module_disable_ai(scheduler_module_t *mod)
{
	if (!mod || !mod->ai_daemon)
		return -1;

	mod->ai_enabled = 0;
	ai_daemon_stop(mod->ai_daemon);

	printf("[Scheduler Module] AI disabled\n");
	return 0;
}

/* Get scheduler instance */
scheduler_t *scheduler_module_get_scheduler(scheduler_module_t *mod)
{
	if (!mod)
		return NULL;

	return mod->scheduler;
}

/* Get AI daemon instance */
ai_daemon_t *scheduler_module_get_ai_daemon(scheduler_module_t *mod)
{
	if (!mod)
		return NULL;

	return mod->ai_daemon;
}

/* Dump module statistics */
void scheduler_module_dump_stats(scheduler_module_t *mod)
{
	if (!mod)
		return;

	printf("\n=== Scheduler Module Statistics ===\n");
	printf("Initialized: %s\n", mod->initialized ? "yes" : "no");
	printf("AI Enabled: %s\n", mod->ai_enabled ? "yes" : "no");

	if (mod->scheduler)
		scheduler_dump_stats(mod->scheduler);
}
