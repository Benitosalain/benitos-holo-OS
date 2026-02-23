/*
 * ai_daemon.c - AI Kernel Daemon Implementation
 *
 * Core implementation of the AI daemon for intelligent scheduler optimization
 * and real-time security threat detection.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "ai_daemon.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Initialize AI daemon */
ai_daemon_t *ai_daemon_init(uint32_t task_limit, uint32_t event_limit)
{
	ai_daemon_t *daemon = (ai_daemon_t *)malloc(sizeof(ai_daemon_t));
	if (!daemon)
		return NULL;

	daemon->task_metrics = (task_metrics_t *)malloc(sizeof(task_metrics_t) *
							task_limit);
	if (!daemon->task_metrics) {
		free(daemon);
		return NULL;
	}

	daemon->event_log = (security_event_t *)malloc(sizeof(security_event_t) *
						       event_limit);
	if (!daemon->event_log) {
		free(daemon->task_metrics);
		free(daemon);
		return NULL;
	}

	daemon->threats = (threat_signature_t *)malloc(sizeof(threat_signature_t) *
						       256);
	if (!daemon->threats) {
		free(daemon->event_log);
		free(daemon->task_metrics);
		free(daemon);
		return NULL;
	}

	daemon->mode = AI_MODE_DISABLED;
	daemon->task_count = 0;
	daemon->event_count = 0;
	daemon->threat_count = 0;
	daemon->sampling_interval = 100; /* 100ms */
	daemon->ml_model = NULL;
	daemon->enabled = 0;

	memset(&daemon->stats, 0, sizeof(ai_daemon_stats_t));
	memset(daemon->task_metrics, 0, sizeof(task_metrics_t) * task_limit);
	memset(daemon->event_log, 0, sizeof(security_event_t) * event_limit);
	memset(daemon->threats, 0, sizeof(threat_signature_t) * 256);

	printf("[AI Daemon] Initialized: tasks=%u, events=%u\n", task_limit,
	       event_limit);

	return daemon;
}

/* Start daemon in specified mode */
int ai_daemon_start(ai_daemon_t *daemon, ai_daemon_mode_t mode)
{
	if (!daemon)
		return -1;

	daemon->enabled = 1;
	daemon->mode = mode;
	daemon->stats.mode = (uint32_t)mode;
	daemon->stats.uptime = 0;

	printf("[AI Daemon] Started in mode: %d\n", mode);
	return 0;
}

/* Stop daemon */
int ai_daemon_stop(ai_daemon_t *daemon)
{
	if (!daemon)
		return -1;

	daemon->enabled = 0;
	daemon->mode = AI_MODE_DISABLED;

	printf("[AI Daemon] Stopped\n");
	return 0;
}

/* Destroy daemon and free resources */
int ai_daemon_destroy(ai_daemon_t *daemon)
{
	if (!daemon)
		return -1;

	if (daemon->enabled)
		ai_daemon_stop(daemon);

	if (daemon->task_metrics)
		free(daemon->task_metrics);
	if (daemon->event_log)
		free(daemon->event_log);
	if (daemon->threats)
		free(daemon->threats);
	if (daemon->ml_model)
		free(daemon->ml_model);

	free(daemon);

	printf("[AI Daemon] Destroyed\n");
	return 0;
}

/* Set operational mode */
int ai_daemon_set_mode(ai_daemon_t *daemon, ai_daemon_mode_t mode)
{
	if (!daemon)
		return -1;

	daemon->mode = mode;
	daemon->stats.mode = (uint32_t)mode;

	printf("[AI Daemon] Mode changed to: %d\n", mode);
	return 0;
}

/* Collect metrics for a task */
int ai_daemon_collect_metrics(ai_daemon_t *daemon, uint32_t task_id,
			      task_metrics_t *metrics)
{
	if (!daemon || !metrics)
		return -1;

	/* Store or update metrics */
	if (daemon->task_count < 1024) {
		daemon->task_metrics[daemon->task_count] = *metrics;
		daemon->task_count++;
	}

	printf("[AI Daemon] Collected metrics for task %u\n", task_id);
	return 0;
}

/* Update existing task metrics */
int ai_daemon_update_task_metrics(ai_daemon_t *daemon, uint32_t task_id,
				  task_metrics_t *metrics)
{
	uint32_t i;

	if (!daemon || !metrics)
		return -1;

	for (i = 0; i < daemon->task_count; i++) {
		if (daemon->task_metrics[i].task_id == task_id) {
			daemon->task_metrics[i] = *metrics;
			printf("[AI Daemon] Updated metrics for task %u\n", task_id);
			return 0;
		}
	}

	return -1;
}

/* Generate scheduler optimization decision */
int ai_daemon_optimize_schedule(ai_daemon_t *daemon,
				scheduler_decision_t *decision)
{
	uint32_t i;
	float highest_wait_time = 0;
	uint32_t most_delayed_task = 0;

	if (!daemon || !decision)
		return -1;

	if (daemon->mode == AI_MODE_DISABLED)
		return -1;

	/* Simple heuristic: find task with longest wait time */
	for (i = 0; i < daemon->task_count; i++) {
		task_metrics_t *metrics = &daemon->task_metrics[i];
		if (metrics->wait_time > highest_wait_time) {
			highest_wait_time = metrics->wait_time;
			most_delayed_task = metrics->task_id;
		}
	}

	/* Generate decision */
	decision->task_id = most_delayed_task;
	decision->priority_delta = 2; /* Boost priority slightly */
	decision->cpu_core = 0; /* Default core */
	decision->time_quantum = 50; /* 50ms timeslice */
	decision->confidence = 0.85f;

	daemon->stats.decisions_made++;

	printf("[AI Daemon] Optimization decision: task=%u, priority_delta=%d, confidence=%.2f\n",
	       decision->task_id, decision->priority_delta, decision->confidence);

	return 0;
}

/* Predict scheduling bottleneck */
int ai_daemon_predict_bottleneck(ai_daemon_t *daemon, uint32_t *task_ids,
				 uint32_t count, float *priority_scores)
{
	uint32_t i;
	float total_cpu_load = 0;
	float avg_wait = 0;

	if (!daemon || !task_ids || !priority_scores || count == 0)
		return -1;

	/* Calculate system load metrics */
	for (i = 0; i < daemon->task_count && i < count; i++) {
		total_cpu_load += daemon->task_metrics[i].cpu_ticks;
		avg_wait += daemon->task_metrics[i].wait_time;
	}

	if (daemon->task_count > 0)
		avg_wait /= daemon->task_count;

	/* Assign priority scores based on metrics */
	for (i = 0; i < count && i < daemon->task_count; i++) {
		task_metrics_t *metrics = &daemon->task_metrics[i];
		/* Score inversely proportional to wait time, proportional to priority */
		priority_scores[i] = (float)metrics->priority +
				    (avg_wait > 0 ? metrics->wait_time / avg_wait : 0.5f);
	}

	printf("[AI Daemon] Bottleneck prediction: load=%.1f, avg_wait=%u\n",
	       total_cpu_load, (uint32_t)avg_wait);

	return 0;
}

/* Log security event */
int ai_daemon_log_security_event(ai_daemon_t *daemon, security_event_t *event)
{
	if (!daemon || !event)
		return -1;

	if (daemon->event_count < 1024) {
		daemon->event_log[daemon->event_count] = *event;
		daemon->event_count++;
	}

	printf("[AI Daemon] Security event logged: type=%d, task=%u, severity=%u\n",
	       event->type, event->task_id, event->severity);

	return 0;
}

/* Detect threat pattern matching */
int ai_daemon_detect_threat(ai_daemon_t *daemon, security_event_t *event,
			    threat_signature_t **matched_threat)
{
	uint32_t i;
	threat_signature_t *best_match = NULL;
	float best_score = 0;

	if (!daemon || !event || !matched_threat)
		return -1;

	/* Simple pattern matching: look for event type matches */
	for (i = 0; i < daemon->threat_count; i++) {
		threat_signature_t *threat = &daemon->threats[i];
		if (threat->event_type == event->type) {
			/* Event type matches threat pattern */
			float score = threat->confidence;
			if (event->severity >= threat->threat_level)
				score += 0.2f;

			if (score > best_score) {
				best_score = score;
				best_match = threat;
			}
		}
	}

	if (best_match) {
		*matched_threat = best_match;
		daemon->stats.threats_detected++;
		printf("[AI Daemon] Threat detected: %s (confidence=%.2f)\n",
		       best_match->name, best_score);
		return 1;
	}

	printf("[AI Daemon] No matching threat signature\n");
	return 0;
}

/* Anomaly detection using statistical methods */
int ai_daemon_detect_anomaly(ai_daemon_t *daemon, security_event_t *event,
			     anomaly_data_t *result)
{
	float mean_severity = 0;
	float variance = 0;
	uint32_t i;

	if (!daemon || !event || !result)
		return -1;

	/* Calculate mean severity from event log */
	for (i = 0; i < daemon->event_count; i++) {
		mean_severity += daemon->event_log[i].severity;
	}

	if (daemon->event_count > 0)
		mean_severity /= daemon->event_count;

	/* Calculate variance */
	for (i = 0; i < daemon->event_count; i++) {
		float diff = daemon->event_log[i].severity - mean_severity;
		variance += diff * diff;
	}

	if (daemon->event_count > 0)
		variance /= daemon->event_count;

	/* Calculate Z-score for current event */
	float std_dev = variance > 0 ? (variance > 0 ? variance : 1) : 1;
	float z_score = (event->severity - mean_severity) / std_dev;

	/* Prepare result */
	result->event_id = daemon->event_count;
	result->z_score = z_score;
	result->anomaly_score = (z_score > 2.5f) ? 0.9f : (z_score > 1.5f) ? 0.6f : 0.2f;
	result->baseline_deviation = (uint32_t)((z_score > 0 ? z_score : -z_score) * 50);
	result->is_anomalous = (z_score > 2.0f) ? 1 : 0;

	printf("[AI Daemon] Anomaly detection: z_score=%.2f, is_anomalous=%d\n",
	       z_score, result->is_anomalous);

	return 0;
}

/* Add threat signature to database */
int ai_daemon_add_threat_signature(ai_daemon_t *daemon,
				   threat_signature_t *signature)
{
	if (!daemon || !signature || daemon->threat_count >= 256)
		return -1;

	daemon->threats[daemon->threat_count] = *signature;
	daemon->threat_count++;

	printf("[AI Daemon] Added threat signature: %s (id=%u)\n",
	       signature->name, signature->signature_id);

	return 0;
}

/* Analyze overall system state */
int ai_daemon_analyze_system_state(ai_daemon_t *daemon)
{
	float avg_cpu = 0;
	float avg_wait = 0;
	float avg_io = 0;
	uint32_t i;

	if (!daemon)
		return -1;

	/* Calculate averages */
	for (i = 0; i < daemon->task_count; i++) {
		task_metrics_t *metrics = &daemon->task_metrics[i];
		avg_cpu += metrics->cpu_ticks;
		avg_wait += metrics->wait_time;
		avg_io += metrics->io_intensity;
	}

	if (daemon->task_count > 0) {
		avg_cpu /= daemon->task_count;
		avg_wait /= daemon->task_count;
		avg_io /= daemon->task_count;
	}

	printf("[AI Daemon] System Analysis: cpu=%.1f, wait=%u, io=%.2f\n",
	       avg_cpu, (uint32_t)avg_wait, avg_io);

	return 0;
}

/* Get daemon statistics */
ai_daemon_stats_t *ai_daemon_get_stats(ai_daemon_t *daemon)
{
	if (!daemon)
		return NULL;

	daemon->stats.cpu_usage = daemon->task_count * 5; /* Simplified */
	daemon->stats.memory_usage = (daemon->task_count * sizeof(task_metrics_t) +
				      daemon->event_count * sizeof(security_event_t)) / 1024;

	return &daemon->stats;
}

/* Export metrics to file */
int ai_daemon_export_metrics(ai_daemon_t *daemon, const char *filename)
{
	FILE *f;
	uint32_t i;

	if (!daemon || !filename)
		return -1;

	f = fopen(filename, "w");
	if (!f)
		return -1;

	fprintf(f, "=== AI Daemon Metrics Export ===\n");
	fprintf(f, "Mode: %u\n", daemon->stats.mode);
	fprintf(f, "Decisions Made: %llu\n", daemon->stats.decisions_made);
	fprintf(f, "Threats Detected: %llu\n", daemon->stats.threats_detected);
	fprintf(f, "\n=== Task Metrics ===\n");

	for (i = 0; i < daemon->task_count; i++) {
		task_metrics_t *m = &daemon->task_metrics[i];
		fprintf(f, "Task %u: priority=%u, cpu=%u, wait=%u, io_wait=%u\n",
		       m->task_id, m->priority, m->cpu_ticks, m->wait_time, m->io_wait);
	}

	fprintf(f, "\n=== Security Events ===\n");
	fprintf(f, "Total Events: %u\n", daemon->event_count);

	fclose(f);
	printf("[AI Daemon] Exported metrics to %s\n", filename);

	return 0;
}

/* Load ML model */
int ai_daemon_load_model(ai_daemon_t *daemon, const char *model_path)
{
	if (!daemon || !model_path)
		return -1;

	/* Placeholder for actual model loading */
	daemon->ml_model = malloc(256);
	if (!daemon->ml_model)
		return -1;

	printf("[AI Daemon] Loaded model from %s\n", model_path);
	return 0;
}

/* Train ML model */
int ai_daemon_train_model(ai_daemon_t *daemon, uint32_t iterations)
{
	uint32_t i;

	if (!daemon)
		return -1;

	printf("[AI Daemon] Starting model training: %u iterations\n", iterations);

	for (i = 0; i < iterations; i++) {
		/* Simulate training */
		if ((i + 1) % 100 == 0)
			printf("[AI Daemon] Training progress: %u/%u\n", i + 1, iterations);
	}

	daemon->stats.accuracy = 75 + (iterations / 100); /* Simplified */
	printf("[AI Daemon] Training complete. Accuracy: %llu%%\n", daemon->stats.accuracy);

	return 0;
}

/* Get model accuracy */
float ai_daemon_model_accuracy(ai_daemon_t *daemon)
{
	if (!daemon)
		return 0.0f;

	return (float)daemon->stats.accuracy / 100.0f;
}

/*
 * Timer interrupt hook - called every tick (10ms interval typical).
 * Makes scheduling decisions based on collected metrics.
 *
 * This function is called from the kernel timer interrupt handler
 * and should keep execution time minimal (<1ms).
 */
int ai_daemon_timer_interrupt(ai_daemon_t *daemon, uint32_t current_time_ms)
{
	static uint32_t last_decision_time = 0;
	uint32_t time_since_decision;
	uint32_t i;
	task_metrics_t *metrics;
	scheduler_decision_t decision;

	if (!daemon)
		return -1;

	/* Skip if disabled */
	if (daemon->mode == AI_MODE_DISABLED)
		return 0;

	/* Check if it's time for a decision (~10ms interval) */
	time_since_decision = current_time_ms - last_decision_time;

	if (time_since_decision < 10)
		return 0;	/* Not yet */

	last_decision_time = current_time_ms;

	/*
	 * Simple heuristic for scheduling optimization:
	 * Boost high-efficiency tasks, demote low-efficiency ones.
	 *
	 * In LEARNING mode, just collect data.
	 * In OPTIMIZING mode, make adjustments.
	 * In DEFENSIVE mode, prioritize security tasks.
	 * In AGGRESSIVE mode, aggressive preemption.
	 */

	if (daemon->mode == AI_MODE_LEARNING) {
		/* Just collecting metrics, no decisions */
		return 0;
	}

	if (daemon->mode == AI_MODE_OPTIMIZING) {
		/* Make optimization decisions */
		for (i = 0; i < daemon->task_count && i < 256; i++) {
			metrics = &daemon->task_metrics[i];

			if (metrics->memory_usage == 0)
				continue;

			float efficiency = (float)metrics->cpu_ticks /
					   metrics->memory_usage;

			/*
			 * Simple decision:
			 * - Efficiency > 100: boost priority (work well)
			 * - Efficiency < 10: demote priority (inefficient)
			 */
			if (efficiency > 100.0f) {
				decision.task_id = metrics->task_id;
				decision.priority_delta = -1;	/* Boost */
				decision.confidence = 0.8f;
				daemon->stats.decisions_made++;
			} else if (efficiency < 10.0f) {
				decision.task_id = metrics->task_id;
				decision.priority_delta = +1;	/* Demote */
				decision.confidence = 0.7f;
				daemon->stats.decisions_made++;
			}
		}

		return 0;
	}

	if (daemon->mode == AI_MODE_DEFENSIVE) {
		/* Prioritize security monitoring during threats */
		printf("[AI Daemon] DEFENSIVE mode active\n");
		return 0;
	}

	if (daemon->mode == AI_MODE_AGGRESSIVE) {
		/* Aggressive preemption and task shuffling under load */
		printf("[AI Daemon] AGGRESSIVE mode active\n");
		return 0;
	}

	return 0;
}

/*
 * Z-score anomaly detection.
 *
 * Formula: Z = (X - mean) / stdev
 * Z > 2.0 = 95% confidence anomaly
 * Z > 3.0 = 99.7% confidence anomaly
 * Z > 4.0 = 99.99% confidence anomaly
 *
 * Returns Z-score magnitude (0-10+).
 */
float ai_daemon_zscore_anomaly(float value, float mean, float stdev)
{
	float z_score;

	if (stdev < 0.01f)
		return 0.0f;	/* No variance */

	z_score = (value - mean) / stdev;

	return (z_score < 0) ? -z_score : z_score;
}
