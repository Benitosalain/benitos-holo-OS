/*
 * scheduler.c - AI-Optimized Task Scheduler Implementation
 *
 * Implements a priority-based task scheduler with AI-driven
 * optimization for intelligent task selection and resource allocation.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "scheduler.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Create task structure */
static task_t *scheduler_create_task_struct(uint32_t pid, uint32_t priority)
{
	task_t *task = (task_t *)malloc(sizeof(task_t));
	if (!task)
		return NULL;

	task->pid = pid;
	task->priority = priority;
	task->cpu_ticks = 0;
	task->time_quantum = 50; /* 50ms default */
	task->remaining_time = 50;
	task->state = TASK_STATE_READY;
	task->next = NULL;
	task->wait_time = 0;
	task->cpu_affinity = 0;

	return task;
}

/* Initialize scheduler */
scheduler_t *scheduler_init(scheduler_config_t *config)
{
	scheduler_t *sched;
	uint32_t i;

	if (!config)
		return NULL;

	sched = (scheduler_t *)malloc(sizeof(scheduler_t));
	if (!sched)
		return NULL;

	sched->run_queue = (run_queue_t *)malloc(sizeof(run_queue_t));
	if (!sched->run_queue) {
		free(sched);
		return NULL;
	}

	sched->run_queue->queues = (task_t **)malloc(sizeof(task_t *) * 32);
	if (!sched->run_queue->queues) {
		free(sched->run_queue);
		free(sched);
		return NULL;
	}

	for (i = 0; i < 32; i++)
		sched->run_queue->queues[i] = NULL;

	sched->run_queue->task_count = 0;
	sched->run_queue->queue_depth = config->max_tasks;
	sched->current_task = NULL;
	sched->total_tasks = 0;
	sched->context_switches = 0;
	sched->ticks = 0;
	sched->preemptions = 0;
	sched->ai_daemon = NULL;
	sched->ai_enabled = config->ai_optimization;

	printf("[Scheduler] Initialized: max_tasks=%u, ai_opt=%u, preempt=%u\n",
	       config->max_tasks, config->ai_optimization, config->preemption_enabled);

	return sched;
}

/* Destroy scheduler */
int scheduler_destroy(scheduler_t *sched)
{
	uint32_t i;
	task_t *task, *next;

	if (!sched)
		return -1;

	/* Free all tasks */
	for (i = 0; i < 32; i++) {
		task = sched->run_queue->queues[i];
		while (task) {
			next = task->next;
			free(task);
			task = next;
		}
	}

	free(sched->run_queue->queues);
	free(sched->run_queue);
	free(sched);

	printf("[Scheduler] Destroyed\n");
	return 0;
}

/* Start scheduler */
int scheduler_start(scheduler_t *sched)
{
	if (!sched)
		return -1;

	printf("[Scheduler] Started\n");
	return 0;
}

/* Stop scheduler */
int scheduler_stop(scheduler_t *sched)
{
	if (!sched)
		return -1;

	printf("[Scheduler] Stopped\n");
	return 0;
}

/* Create new task */
uint32_t scheduler_create_task(scheduler_t *sched, uint32_t priority)
{
	task_t *task;
	uint32_t pid;

	if (!sched || priority >= 32)
		return 0;

	pid = sched->total_tasks++;
	task = scheduler_create_task_struct(pid, priority);
	if (!task)
		return 0;

	/* Add to appropriate priority queue */
	task->next = sched->run_queue->queues[priority];
	sched->run_queue->queues[priority] = task;
	sched->run_queue->task_count++;

	printf("[Scheduler] Created task %u with priority %u\n", pid, priority);

	return pid;
}

/* Terminate task */
int scheduler_terminate_task(scheduler_t *sched, uint32_t pid)
{
	uint32_t i;
	task_t *task, *prev;

	if (!sched)
		return -1;

	/* Search all priority queues */
	for (i = 0; i < 32; i++) {
		prev = NULL;
		task = sched->run_queue->queues[i];

		while (task) {
			if (task->pid == pid) {
				/* Found task, remove from queue */
				if (prev)
					prev->next = task->next;
				else
					sched->run_queue->queues[i] = task->next;

				free(task);
				sched->run_queue->task_count--;

				printf("[Scheduler] Terminated task %u\n", pid);
				return 0;
			}
			prev = task;
			task = task->next;
		}
	}

	return -1;
}

/* Set task priority */
int scheduler_set_priority(scheduler_t *sched, uint32_t pid, uint32_t priority)
{
	uint32_t i;
	task_t *task, *prev;

	if (!sched || priority >= 32)
		return -1;

	/* Find and remove task from current priority */
	for (i = 0; i < 32; i++) {
		prev = NULL;
		task = sched->run_queue->queues[i];

		while (task) {
			if (task->pid == pid) {
				if (prev)
					prev->next = task->next;
				else
					sched->run_queue->queues[i] = task->next;

				/* Re-insert at new priority */
				task->priority = priority;
				task->next = sched->run_queue->queues[priority];
				sched->run_queue->queues[priority] = task;

				printf("[Scheduler] Task %u priority changed to %u\n",
				       pid, priority);

				return 0;
			}
			prev = task;
			task = task->next;
		}
	}

	return -1;
}

/* Block task (move to blocked state) */
int scheduler_block_task(scheduler_t *sched, uint32_t pid)
{
	uint32_t i;
	task_t *task, *prev;

	if (!sched)
		return -1;

	for (i = 0; i < 32; i++) {
		prev = NULL;
		task = sched->run_queue->queues[i];

		while (task) {
			if (task->pid == pid) {
				task->state = TASK_STATE_BLOCKED;
				printf("[Scheduler] Task %u blocked\n", pid);
				return 0;
			}
			prev = task;
			task = task->next;
		}
	}

	return -1;
}

/* Unblock task (make ready) */
int scheduler_unblock_task(scheduler_t *sched, uint32_t pid)
{
	uint32_t i;
	task_t *task;

	if (!sched)
		return -1;

	for (i = 0; i < 32; i++) {
		task = sched->run_queue->queues[i];
		while (task) {
			if (task->pid == pid) {
				task->state = TASK_STATE_READY;
				task->remaining_time = task->time_quantum;
				printf("[Scheduler] Task %u unblocked\n", pid);
				return 0;
			}
			task = task->next;
		}
	}

	return -1;
}

/* Select next task to run (highest priority) */
task_t *scheduler_next_task(scheduler_t *sched)
{
	int32_t i;
	task_t *task;

	if (!sched)
		return NULL;

	/* Find highest priority ready task */
	for (i = 31; i >= 0; i--) {
		task = sched->run_queue->queues[i];
		if (task && task->state == TASK_STATE_READY) {
			return task;
		}
	}

	return NULL;
}

/* Perform context switch */
int scheduler_context_switch(scheduler_t *sched, task_t *from, task_t *to)
{
	if (!sched)
		return -1;

	if (from) {
		from->state = TASK_STATE_READY;
		from->remaining_time = 0;
	}

	if (to) {
		to->state = TASK_STATE_RUNNING;
		to->remaining_time = to->time_quantum;
		sched->current_task = to;
	}

	sched->context_switches++;

	if (from && to) {
		printf("[Scheduler] Context switch: %u -> %u\n", from->pid, to->pid);
	}

	return 0;
}

/* Preempt current task */
int scheduler_preempt(scheduler_t *sched)
{
	task_t *next;

	if (!sched || !sched->current_task)
		return -1;

	next = scheduler_next_task(sched);
	if (next && next->pid != sched->current_task->pid) {
		scheduler_context_switch(sched, sched->current_task, next);
		sched->preemptions++;
		printf("[Scheduler] Preemption triggered\n");
		return 0;
	}

	return -1;
}

/* Enable AI optimization */
int scheduler_enable_ai(scheduler_t *sched, void *ai_daemon)
{
	if (!sched)
		return -1;

	sched->ai_daemon = ai_daemon;
	sched->ai_enabled = 1;

	printf("[Scheduler] AI optimization enabled\n");
	return 0;
}

/* Get AI recommendation for task priority and core */
int scheduler_get_ai_decision(scheduler_t *sched, uint32_t pid,
			      uint32_t *priority, uint32_t *cpu_core)
{
	if (!sched || !priority || !cpu_core || !sched->ai_daemon)
		return -1;

	/* Placeholder: AI daemon would compute optimal priority and core */
	*priority = 16; /* Default middle priority */
	*cpu_core = 0;  /* Default core */

	printf("[Scheduler] AI decision: pid=%u, priority=%u, core=%u\n",
	       pid, *priority, *cpu_core);

	return 0;
}

/* Get total task count */
uint32_t scheduler_get_task_count(scheduler_t *sched)
{
	if (!sched)
		return 0;

	return sched->run_queue->task_count;
}

/* Calculate CPU utilization */
float scheduler_get_cpu_utilization(scheduler_t *sched)
{
	if (!sched)
		return 0.0f;

	if (sched->ticks == 0)
		return 0.0f;

	return ((float)sched->context_switches / (float)sched->ticks) * 100.0f;
}

/* Dump scheduler statistics */
int scheduler_dump_stats(scheduler_t *sched)
{
	uint32_t i;
	task_t *task;
	uint32_t total_in_queue = 0;

	if (!sched)
		return -1;

	printf("\n=== Scheduler Statistics ===\n");
	printf("Total Tasks Created: %u\n", sched->total_tasks);
	printf("Ready Tasks: %u\n", sched->run_queue->task_count);
	printf("Context Switches: %u\n", sched->context_switches);
	printf("Preemptions: %u\n", sched->preemptions);
	printf("Ticks: %llu\n", sched->ticks);
	printf("CPU Utilization: %.2f%%\n", scheduler_get_cpu_utilization(sched));
	printf("AI Enabled: %s\n", sched->ai_enabled ? "yes" : "no");

	printf("\n=== Tasks by Priority ===\n");
	for (i = 0; i < 32; i++) {
		total_in_queue = 0;
		task = sched->run_queue->queues[i];
		while (task) {
			total_in_queue++;
			task = task->next;
		}
		if (total_in_queue > 0) {
			printf("Priority %u: %u tasks\n", i, total_in_queue);
		}
	}

	return 0;
}
