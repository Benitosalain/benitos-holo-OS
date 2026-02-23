/*
 * kernel.c - Main Kernel Coordinator Implementation
 *
 * Initializes and coordinates all kernel subsystems.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "kernel.h"
#include "../mm/mm.h"
#include "../ipc/ipc.h"
#include "../scheduler/scheduler_module.h"
#include "../spatial/spatial_module.h"
#include "../security/security_module.h"
#include "../drivers/drivers_module.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Initialize kernel */
kernel_t *kernel_init(void)
{
	kernel_t *kernel = (kernel_t *)malloc(sizeof(kernel_t));
	if (!kernel)
		return NULL;

	memset(kernel, 0, sizeof(kernel_t));
	kernel->status = KERNEL_STATUS_INITIALIZING;

	printf("[Kernel] ===== BENITOS KERNEL BOOT SEQUENCE =====\n");
	printf("[Kernel] [1/7] Memory management...\n");

	/* Initialize memory management first (needed by other modules) */
	kernel->mm = mm_module_init(4 * 1024 * 1024);
	if (!kernel->mm) {
		printf("[Kernel] Failed to initialize MM\n");
		free(kernel);
		return NULL;
	}

	/* Initialize IPC */
	kernel->ipc = ipc_module_init();
	if (!kernel->ipc) {
		printf("[Kernel] Failed to initialize IPC\n");
		mm_module_destroy(kernel->mm);
		free(kernel);
		return NULL;
	}

	printf("[Kernel] [2/7] IPC message system...\n");

	/* Initialize scheduler */
	kernel->scheduler = scheduler_module_init(256, 512);
	if (!kernel->scheduler) {
		printf("[Kernel] Failed to initialize Scheduler\n");
		ipc_module_destroy(kernel->ipc);
		mm_module_destroy(kernel->mm);
		free(kernel);
		return NULL;
	}

	printf("[Kernel] [3/7] Scheduler (32-level priority + AI)...\n");

	/* Initialize spatial */
	kernel->spatial = spatial_module_init(10000, 10000, 10000);
	if (!kernel->spatial) {
		printf("[Kernel] Failed to initialize Spatial\n");
		scheduler_module_destroy(kernel->scheduler);
		ipc_module_destroy(kernel->ipc);
		mm_module_destroy(kernel->mm);
		free(kernel);
		return NULL;
	}

	printf("[Kernel] [4/7] Spatial core (3D objects, octree indexing)...\n");

	/* Initialize security */
	kernel->security = security_module_init(128, 512);
	if (!kernel->security) {
		printf("[Kernel] Failed to initialize Security\n");
		spatial_module_destroy(kernel->spatial);
		scheduler_module_destroy(kernel->scheduler);
		ipc_module_destroy(kernel->ipc);
		mm_module_destroy(kernel->mm);
		free(kernel);
		return NULL;
	}

	printf("[Kernel] [5/7] Security monitor (anomaly detection, threat profiling)...\n");

	/* Initialize drivers */
	kernel->drivers = drivers_module_init();
	if (!kernel->drivers) {
		printf("[Kernel] Failed to initialize Drivers\n");
		security_module_destroy(kernel->security);
		spatial_module_destroy(kernel->spatial);
		scheduler_module_destroy(kernel->scheduler);
		ipc_module_destroy(kernel->ipc);
		mm_module_destroy(kernel->mm);
		free(kernel);
		return NULL;
	}

	printf("[Kernel] [6/7] Drivers module (device management)...\n");

	/* Initialize AI daemon for intelligent scheduling */
	if (kernel->scheduler) {
		ai_daemon_t *ai = scheduler_module_get_ai_daemon(kernel->scheduler);
		if (ai) {
			ai_daemon_start(ai, AI_MODE_LEARNING);
			printf("[Kernel] [7/7] AI daemon (ML scheduler, threat detection)...\n");
		}
	}

	kernel->status = KERNEL_STATUS_RUNNING;
	kernel->boot_time = 0; /* Would use actual timestamp */

	printf("[Kernel] ===== BOOT COMPLETE =====\n");
	printf("[Kernel] Benitos kernel online and ready for userland\n\n");

	return kernel;
}

/* Start kernel */
int kernel_start(kernel_t *kernel)
{
	if (!kernel)
		return -1;

	if (kernel->status != KERNEL_STATUS_RUNNING)
		return -1;

	/* Start subsystems */
	scheduler_module_start(kernel->scheduler);
	security_module_enable(kernel->security);
	drivers_module_init_all(kernel->drivers);

	printf("[Kernel] Started\n");

	return 0;
}

/* Shutdown kernel */
int kernel_shutdown(kernel_t *kernel)
{
	if (!kernel)
		return -1;

	kernel->status = KERNEL_STATUS_SHUTTING_DOWN;

	/* Stop subsystems */
	scheduler_module_stop(kernel->scheduler);
	security_module_disable(kernel->security);
	drivers_module_cleanup_all(kernel->drivers);

	printf("[Kernel] Shutdown initiated\n");

	return 0;
}

/* Destroy kernel */
int kernel_destroy(kernel_t *kernel)
{
	if (!kernel)
		return -1;

	if (kernel->status != KERNEL_STATUS_SHUTTING_DOWN &&
	    kernel->status != KERNEL_STATUS_HALTED) {
		kernel_shutdown(kernel);
	}

	/* Destroy subsystems in reverse order */
	if (kernel->drivers)
		drivers_module_destroy(kernel->drivers);
	if (kernel->security)
		security_module_destroy(kernel->security);
	if (kernel->spatial)
		spatial_module_destroy(kernel->spatial);
	if (kernel->scheduler)
		scheduler_module_destroy(kernel->scheduler);
	if (kernel->ipc)
		ipc_module_destroy(kernel->ipc);
	if (kernel->mm)
		mm_module_destroy(kernel->mm);

	kernel->status = KERNEL_STATUS_HALTED;

	free(kernel);

	printf("[Kernel] Destroyed\n");

	return 0;
}

/* Get memory management module */
mm_module_t *kernel_get_mm(kernel_t *kernel)
{
	if (!kernel)
		return NULL;
	return kernel->mm;
}

/* Get IPC module */
ipc_module_t *kernel_get_ipc(kernel_t *kernel)
{
	if (!kernel)
		return NULL;
	return kernel->ipc;
}

/* Get scheduler module */
scheduler_module_t *kernel_get_scheduler(kernel_t *kernel)
{
	if (!kernel)
		return NULL;
	return kernel->scheduler;
}

/* Get spatial module */
spatial_module_t *kernel_get_spatial(kernel_t *kernel)
{
	if (!kernel)
		return NULL;
	return kernel->spatial;
}

/* Get security module */
security_module_t *kernel_get_security(kernel_t *kernel)
{
	if (!kernel)
		return NULL;
	return kernel->security;
}

/* Get drivers module */
drivers_module_t *kernel_get_drivers(kernel_t *kernel)
{
	if (!kernel)
		return NULL;
	return kernel->drivers;
}

/* Get kernel status */
kernel_status_t kernel_get_status(kernel_t *kernel)
{
	if (!kernel)
		return KERNEL_STATUS_UNINITIALIZED;
	return kernel->status;
}

/* Set kernel status */
void kernel_set_status(kernel_t *kernel, kernel_status_t status)
{
	if (!kernel)
		return;
	kernel->status = status;
}

/* Dump all kernel statistics */
void kernel_dump_all_stats(kernel_t *kernel)
{
	if (!kernel)
		return;

	printf("\n╔════════════════════════════════════════════════════════════╗\n");
	printf("║             BENITOS KERNEL STATISTICS REPORT               ║\n");
	printf("╚════════════════════════════════════════════════════════════╝\n");

	printf("\n[Kernel Status] %d\n", kernel->status);
	printf("[Boot Time] %llu\n", kernel->boot_time);
	printf("[Uptime] %llu seconds\n", kernel->uptime);

	if (kernel->mm)
		mm_dump_stats(kernel->mm);

	if (kernel->scheduler)
		scheduler_module_dump_stats(kernel->scheduler);

	if (kernel->spatial)
		spatial_module_dump_stats(kernel->spatial);

	if (kernel->security)
		security_module_dump_stats(kernel->security);

	if (kernel->drivers)
		drivers_module_dump_stats(kernel->drivers);

	printf("\n");
}

/* Perform health check */
void kernel_health_check(kernel_t *kernel)
{
	if (!kernel)
		return;

	printf("\n[Kernel] Performing health check...\n");

	if (kernel->status != KERNEL_STATUS_RUNNING) {
		printf("⚠  WARNING: Kernel not in RUNNING state (%d)\n", kernel->status);
	}

	if (!kernel->mm)
		printf("⚠  WARNING: Memory management module not initialized\n");

	if (!kernel->ipc)
		printf("⚠  WARNING: IPC module not initialized\n");

	if (!kernel->scheduler)
		printf("⚠  WARNING: Scheduler module not initialized\n");

	if (!kernel->spatial)
		printf("⚠  WARNING: Spatial module not initialized\n");

	if (!kernel->security)
		printf("⚠  WARNING: Security module not initialized\n");

	if (!kernel->drivers)
		printf("⚠  WARNING: Drivers module not initialized\n");

	printf("[Kernel] Health check complete\n");
}
