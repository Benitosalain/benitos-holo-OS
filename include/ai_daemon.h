/*
 * ai_daemon.h - AI Kernel Daemon for Scheduler Optimization and Security Monitoring
 *
 * Provides intelligent task scheduling optimization and real-time security
 * threat detection using machine learning models.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_AI_DAEMON_H__
#define __KERNEL_AI_DAEMON_H__

#include <stdint.h>
#include <stddef.h>

/* AI Daemon operational modes */
typedef enum {
	AI_MODE_DISABLED,		/* Daemon inactive */
	AI_MODE_LEARNING,		/* Collecting baseline metrics */
	AI_MODE_OPTIMIZING,		/* Active optimization */
	AI_MODE_DEFENSIVE,		/* Enhanced security monitoring */
	AI_MODE_AGGRESSIVE,		/* Maximum optimization */
} ai_daemon_mode_t;

/* Task scheduling metrics */
typedef struct {
	uint32_t task_id;		/* Process/task identifier */
	uint32_t priority;		/* Current priority (0-31) */
	uint32_t cpu_ticks;		/* CPU time allocated */
	uint32_t wait_time;		/* Time waiting in queue */
	uint32_t io_wait;		/* I/O wait time */
	uint32_t context_switches;	/* Number of context switches */
	float cpu_affinity;		/* Core affinity metric */
	float memory_usage;		/* Memory utilization (0.0-1.0) */
	float io_intensity;		/* I/O intensity metric (0.0-1.0) */
} task_metrics_t;

/* Security event types */
typedef enum {
	SEC_EVENT_SYSCALL,		/* System call event */
	SEC_EVENT_MEMORY_ACCESS,	/* Memory access event */
	SEC_EVENT_FILE_ACCESS,		/* File access event */
	SEC_EVENT_NETWORK,		/* Network event */
	SEC_EVENT_PRIVILEGE_CHANGE,	/* Privilege escalation */
	SEC_EVENT_RESOURCE_LIMIT,	/* Resource limit violation */
} security_event_type_t;

/* Security event data */
typedef struct {
	security_event_type_t type;	/* Event type */
	uint32_t task_id;		/* Source process/task */
	uint32_t timestamp;		/* Event timestamp */
	uint32_t syscall_num;		/* Syscall number (if applicable) */
	uint64_t data;			/* Event-specific data */
	uint32_t severity;		/* Threat level (0-100) */
} security_event_t;

/* Threat signature and pattern */
typedef struct {
	uint32_t signature_id;		/* Unique threat ID */
	char name[64];			/* Threat name */
	uint32_t event_type;		/* Type of event triggering threat */
	uint32_t pattern_count;		/* Number of matching patterns */
	uint32_t occurrences;		/* Times observed */
	float confidence;		/* Confidence score (0.0-1.0) */
	uint32_t threat_level;		/* Threat severity (0-100) */
} threat_signature_t;

/* Scheduler decision from AI */
typedef struct {
	uint32_t task_id;		/* Target task */
	int32_t priority_delta;		/* Priority adjustment */
	uint32_t cpu_core;		/* Recommended CPU core */
	uint32_t time_quantum;		/* Time slice recommendation */
	float confidence;		/* Decision confidence */
} scheduler_decision_t;

/* Anomaly detection data */
typedef struct {
	uint32_t event_id;		/* Event identifier */
	float anomaly_score;		/* Anomaly probability (0.0-1.0) */
	uint32_t baseline_deviation;	/* Deviation from baseline % */
	float z_score;			/* Statistical Z-score */
	uint8_t is_anomalous;		/* Boolean: is this anomalous? */
} anomaly_data_t;

/* AI Daemon statistics */
typedef struct {
	uint64_t decisions_made;	/* Total scheduler decisions */
	uint64_t threats_detected;	/* Total threats found */
	uint64_t false_positives;	/* False positive count */
	uint64_t accuracy;		/* Prediction accuracy % */
	uint32_t mode;			/* Current operational mode */
	uint32_t cpu_usage;		/* Daemon CPU usage % */
	uint32_t memory_usage;		/* Daemon memory usage KB */
	uint32_t uptime;		/* Uptime in seconds */
} ai_daemon_stats_t;

/* AI Daemon context */
typedef struct {
	ai_daemon_mode_t mode;		/* Current operating mode */
	task_metrics_t *task_metrics;	/* Array of task metrics */
	uint32_t task_count;		/* Number of tracked tasks */
	security_event_t *event_log;	/* Security event log */
	uint32_t event_count;		/* Events logged */
	threat_signature_t *threats;	/* Known threat signatures */
	uint32_t threat_count;		/* Number of threats tracked */
	ai_daemon_stats_t stats;	/* Daemon statistics */
	uint32_t sampling_interval;	/* Metrics collection interval (ms) */
	void *ml_model;			/* Machine learning model pointer */
	uint8_t enabled;		/* Daemon enabled flag */
} ai_daemon_t;

/* Function declarations */

/* Daemon lifecycle */
ai_daemon_t *ai_daemon_init(uint32_t task_limit, uint32_t event_limit);
int ai_daemon_start(ai_daemon_t *daemon, ai_daemon_mode_t mode);
int ai_daemon_stop(ai_daemon_t *daemon);
int ai_daemon_destroy(ai_daemon_t *daemon);
int ai_daemon_set_mode(ai_daemon_t *daemon, ai_daemon_mode_t mode);

/* Metrics collection */
int ai_daemon_collect_metrics(ai_daemon_t *daemon, uint32_t task_id,
			      task_metrics_t *metrics);
int ai_daemon_update_task_metrics(ai_daemon_t *daemon, uint32_t task_id,
				  task_metrics_t *metrics);

/* Scheduler optimization */
int ai_daemon_optimize_schedule(ai_daemon_t *daemon,
				scheduler_decision_t *decision);
int ai_daemon_predict_bottleneck(ai_daemon_t *daemon, uint32_t *task_ids,
				 uint32_t count, float *priority_scores);

/* Security monitoring */
int ai_daemon_log_security_event(ai_daemon_t *daemon, security_event_t *event);
int ai_daemon_detect_threat(ai_daemon_t *daemon, security_event_t *event,
			    threat_signature_t **matched_threat);
int ai_daemon_detect_anomaly(ai_daemon_t *daemon, security_event_t *event,
			     anomaly_data_t *result);
int ai_daemon_add_threat_signature(ai_daemon_t *daemon,
				   threat_signature_t *signature);

/* Analysis and reporting */
int ai_daemon_analyze_system_state(ai_daemon_t *daemon);
ai_daemon_stats_t *ai_daemon_get_stats(ai_daemon_t *daemon);
int ai_daemon_export_metrics(ai_daemon_t *daemon, const char *filename);

/* Model management */
int ai_daemon_load_model(ai_daemon_t *daemon, const char *model_path);
int ai_daemon_train_model(ai_daemon_t *daemon, uint32_t iterations);
float ai_daemon_model_accuracy(ai_daemon_t *daemon);

#endif /* __KERNEL_AI_DAEMON_H__ */
