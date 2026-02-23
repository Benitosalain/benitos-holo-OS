/*
 * scheduler.h - AI-Optimized Task Scheduler Definitions
 *
 * Defines the task scheduler with AI-driven optimization for
 * efficient CPU utilization and task prioritization.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_SCHEDULER_H__
#define __KERNEL_SCHEDULER_H__

#include <stdint.h>

/* Task states */
typedef enum {
	TASK_STATE_READY,		/* Ready to run */
	TASK_STATE_RUNNING,		/* Currently running */
	TASK_STATE_BLOCKED,		/* Blocked on I/O or resource */
	TASK_STATE_SLEEPING,		/* Sleeping/suspended */
	TASK_STATE_ZOMBIE,		/* Terminated but not reaped */
} task_state_t;

/* Task structure */
typedef struct task {
	uint32_t pid;			/* Process ID */
	uint32_t priority;		/* Priority level (0-31) */
	uint32_t cpu_ticks;		/* CPU time consumed */
	uint32_t time_quantum;		/* Time slice allocation */
	uint32_t remaining_time;	/* Remaining time in slice */
	task_state_t state;		/* Current state */
	struct task *next;		/* Next in queue */
	uint32_t wait_time;		/* Time waiting */
	uint32_t creation_time;		/* When created */
	uint8_t cpu_affinity;		/* CPU core preference */
} task_t;

/* Run queue for ready tasks */
typedef struct {
	task_t **queues;		/* Priority queues (32 levels) */
	uint32_t task_count;		/* Total tasks in queue */
	uint32_t queue_depth;		/* Maximum tasks per queue */
} run_queue_t;

/* Scheduler context */
typedef struct {
	run_queue_t *run_queue;		/* Ready tasks queue */
	task_t *current_task;		/* Currently executing task */
	uint32_t total_tasks;		/* Total tasks managed */
	uint32_t context_switches;	/* Number of context switches */
	uint64_t ticks;			/* Scheduler ticks elapsed */
	uint32_t preemptions;		/* Number of preemptions */
	void *ai_daemon;		/* Pointer to AI daemon */
	uint32_t ai_enabled;		/* AI optimization enabled */
} scheduler_t;

/* Scheduler configuration */
typedef struct {
	uint32_t time_quantum_base;	/* Base time slice (ms) */
	uint32_t preemption_enabled;	/* Allow preemption */
	uint32_t ai_optimization;	/* Use AI for decisions */
	uint32_t max_tasks;		/* Maximum concurrent tasks */
	uint32_t idle_threshold;	/* CPU idle detection threshold */
} scheduler_config_t;

/* Function declarations */

/* Scheduler lifecycle */
scheduler_t *scheduler_init(scheduler_config_t *config);
int scheduler_destroy(scheduler_t *sched);
int scheduler_start(scheduler_t *sched);
int scheduler_stop(scheduler_t *sched);

/* Task management */
uint32_t scheduler_create_task(scheduler_t *sched, uint32_t priority);
int scheduler_terminate_task(scheduler_t *sched, uint32_t pid);
int scheduler_set_priority(scheduler_t *sched, uint32_t pid, uint32_t priority);
int scheduler_block_task(scheduler_t *sched, uint32_t pid);
int scheduler_unblock_task(scheduler_t *sched, uint32_t pid);

/* Scheduling decisions */
task_t *scheduler_next_task(scheduler_t *sched);
int scheduler_context_switch(scheduler_t *sched, task_t *from, task_t *to);
int scheduler_preempt(scheduler_t *sched);

/* AI integration */
int scheduler_enable_ai(scheduler_t *sched, void *ai_daemon);
int scheduler_get_ai_decision(scheduler_t *sched, uint32_t pid,
			      uint32_t *priority, uint32_t *cpu_core);

/* Statistics and monitoring */
uint32_t scheduler_get_task_count(scheduler_t *sched);
float scheduler_get_cpu_utilization(scheduler_t *sched);
int scheduler_dump_stats(scheduler_t *sched);

#endif /* __KERNEL_SCHEDULER_H__ */
