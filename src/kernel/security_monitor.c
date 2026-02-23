/*
 * security_monitor.c - Kernel Security Monitoring Implementation
 *
 * Implements real-time threat detection, access control enforcement,
 * and anomaly detection for kernel security.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "security_monitor.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Initialize security monitor */
security_monitor_t *security_monitor_init(uint32_t max_rules, uint32_t max_logs)
{
	security_monitor_t *monitor = (security_monitor_t *)malloc(sizeof(security_monitor_t));
	if (!monitor)
		return NULL;

	monitor->rules = (security_rule_t *)malloc(sizeof(security_rule_t) * max_rules);
	if (!monitor->rules) {
		free(monitor);
		return NULL;
	}

	monitor->access_logs = (access_log_t *)malloc(sizeof(access_log_t) * max_logs);
	if (!monitor->access_logs) {
		free(monitor->rules);
		free(monitor);
		return NULL;
	}

	monitor->threats = (threat_intel_t *)malloc(sizeof(threat_intel_t) * 512);
	if (!monitor->threats) {
		free(monitor->access_logs);
		free(monitor->rules);
		free(monitor);
		return NULL;
	}

	monitor->alerts = (ids_alert_t *)malloc(sizeof(ids_alert_t) * 256);
	if (!monitor->alerts) {
		free(monitor->threats);
		free(monitor->access_logs);
		free(monitor->rules);
		free(monitor);
		return NULL;
	}

	monitor->profiles = (behavior_profile_t *)malloc(sizeof(behavior_profile_t) * 256);
	if (!monitor->profiles) {
		free(monitor->alerts);
		free(monitor->threats);
		free(monitor->access_logs);
		free(monitor->rules);
		free(monitor);
		return NULL;
	}

	monitor->rule_count = 0;
	monitor->log_count = 0;
	monitor->threat_count = 0;
	monitor->alert_count = 0;
	monitor->profile_count = 0;
	monitor->enabled = 0;
	monitor->audit_level = 1;
	monitor->ai_daemon = NULL;

	memset(monitor->rules, 0, sizeof(security_rule_t) * max_rules);
	memset(monitor->access_logs, 0, sizeof(access_log_t) * max_logs);
	memset(monitor->threats, 0, sizeof(threat_intel_t) * 512);
	memset(monitor->alerts, 0, sizeof(ids_alert_t) * 256);
	memset(monitor->profiles, 0, sizeof(behavior_profile_t) * 256);

	printf("[Security Monitor] Initialized: rules=%u, logs=%u\n", max_rules, max_logs);

	return monitor;
}

/* Destroy security monitor */
int security_monitor_destroy(security_monitor_t *monitor)
{
	if (!monitor)
		return -1;

	if (monitor->enabled)
		security_monitor_disable(monitor);

	free(monitor->rules);
	free(monitor->access_logs);
	free(monitor->threats);
	free(monitor->alerts);
	free(monitor->profiles);
	free(monitor);

	printf("[Security Monitor] Destroyed\n");
	return 0;
}

/* Enable monitoring */
int security_monitor_enable(security_monitor_t *monitor)
{
	if (!monitor)
		return -1;

	monitor->enabled = 1;
	printf("[Security Monitor] Enabled\n");
	return 0;
}

/* Disable monitoring */
int security_monitor_disable(security_monitor_t *monitor)
{
	if (!monitor)
		return -1;

	monitor->enabled = 0;
	printf("[Security Monitor] Disabled\n");
	return 0;
}

/* Set audit level */
int security_monitor_set_audit_level(security_monitor_t *monitor, uint32_t level)
{
	if (!monitor || level > 3)
		return -1;

	monitor->audit_level = level;
	printf("[Security Monitor] Audit level set to %u\n", level);
	return 0;
}

/* Add security rule */
int security_add_rule(security_monitor_t *monitor, security_rule_t *rule)
{
	if (!monitor || !rule || monitor->rule_count >= 512)
		return -1;

	rule->rule_id = monitor->rule_count;
	monitor->rules[monitor->rule_count] = *rule;
	monitor->rule_count++;

	printf("[Security Monitor] Added rule %u: type=%d, policy=%d\n",
	       rule->rule_id, rule->type, rule->policy);

	return 0;
}

/* Remove security rule */
int security_remove_rule(security_monitor_t *monitor, uint32_t rule_id)
{
	uint32_t i;

	if (!monitor || rule_id >= monitor->rule_count)
		return -1;

	for (i = rule_id; i < monitor->rule_count - 1; i++) {
		monitor->rules[i] = monitor->rules[i + 1];
		monitor->rules[i].rule_id = i;
	}

	monitor->rule_count--;
	printf("[Security Monitor] Removed rule %u\n", rule_id);
	return 0;
}

/* Update security rule */
int security_update_rule(security_monitor_t *monitor, security_rule_t *rule)
{
	if (!monitor || !rule || rule->rule_id >= monitor->rule_count)
		return -1;

	monitor->rules[rule->rule_id] = *rule;
	printf("[Security Monitor] Updated rule %u\n", rule->rule_id);
	return 0;
}

/* Find security rule */
security_rule_t *security_find_rule(security_monitor_t *monitor, uint32_t rule_id)
{
	if (!monitor || rule_id >= monitor->rule_count)
		return NULL;

	return &monitor->rules[rule_id];
}

/* Check access against policies */
int security_check_access(security_monitor_t *monitor, uint32_t subject,
			  uint32_t resource, access_control_type_t type)
{
	uint32_t i;
	security_rule_t *rule;

	if (!monitor || !monitor->enabled)
		return 1; /* Allow if not monitoring */

	/* Search for matching rule */
	for (i = 0; i < monitor->rule_count; i++) {
		rule = &monitor->rules[i];

		if (rule->type == type &&
		    (rule->subject_id == subject || rule->subject_id == 0) &&
		    (rule->object_id == resource || rule->object_id == 0)) {

			switch (rule->policy) {
			case SEC_POLICY_ALLOW:
				return 1;
			case SEC_POLICY_DENY:
				return 0;
			case SEC_POLICY_AUDIT:
			case SEC_POLICY_ALERT:
				return 1;
			default:
				return 0;
			}
		}
	}

	return 1; /* Default allow */
}

/* Log access attempt */
int security_log_access(security_monitor_t *monitor, access_log_t *log)
{
	if (!monitor || !log || monitor->log_count >= 1024)
		return -1;

	monitor->access_logs[monitor->log_count] = *log;
	monitor->log_count++;

	if (monitor->audit_level >= 2) {
		printf("[Security Monitor] Access logged: subject=%u, resource=%u, "
		       "type=%d, allowed=%d\n",
		       log->subject, log->resource, log->type, log->allowed);
	}

	return 0;
}

/* Deny access */
int security_deny_access(security_monitor_t *monitor, uint32_t subject,
			 uint32_t resource)
{
	access_log_t log = {
		.subject = subject,
		.resource = resource,
		.allowed = 0,
		.timestamp = 0,
	};

	return security_log_access(monitor, &log);
}

/* Add threat to database */
int security_add_threat(security_monitor_t *monitor, threat_intel_t *threat)
{
	if (!monitor || !threat || monitor->threat_count >= 512)
		return -1;

	threat->threat_id = monitor->threat_count;
	monitor->threats[monitor->threat_count] = *threat;
	monitor->threat_count++;

	printf("[Security Monitor] Added threat: %s (level=%d, confidence=%.2f)\n",
	       threat->threat_name, threat->level, threat->confidence);

	return 0;
}

/* Update threat data */
int security_update_threat(security_monitor_t *monitor, threat_intel_t *threat)
{
	if (!monitor || !threat || threat->threat_id >= monitor->threat_count)
		return -1;

	monitor->threats[threat->threat_id] = *threat;
	printf("[Security Monitor] Updated threat %u\n", threat->threat_id);
	return 0;
}

/* Find threat by ID */
threat_intel_t *security_find_threat(security_monitor_t *monitor, uint32_t threat_id)
{
	if (!monitor || threat_id >= monitor->threat_count)
		return NULL;

	return &monitor->threats[threat_id];
}

/* Report threat occurrence */
int security_report_threat(security_monitor_t *monitor, uint32_t threat_id)
{
	if (!monitor || threat_id >= monitor->threat_count)
		return -1;

	monitor->threats[threat_id].occurrences++;
	monitor->threats[threat_id].last_seen = 0; /* Use actual timestamp */

	printf("[Security Monitor] Threat reported: %s (occurrences=%u)\n",
	       monitor->threats[threat_id].threat_name,
	       monitor->threats[threat_id].occurrences);

	return 0;
}

/* Raise security alert */
int security_raise_alert(security_monitor_t *monitor, ids_alert_t *alert)
{
	if (!monitor || !alert || monitor->alert_count >= 256)
		return -1;

	alert->alert_id = monitor->alert_count;
	alert->confirmed = 0;
	monitor->alerts[monitor->alert_count] = *alert;
	monitor->alert_count++;

	printf("[Security Monitor] ALERT: %s (severity=%d, pid=%u)\n",
	       alert->description, alert->severity, alert->process_id);

	return (int)alert->alert_id;
}

/* Confirm alert as valid threat */
int security_confirm_alert(security_monitor_t *monitor, uint32_t alert_id)
{
	if (!monitor || alert_id >= monitor->alert_count)
		return -1;

	monitor->alerts[alert_id].confirmed = 1;
	printf("[Security Monitor] Alert %u confirmed\n", alert_id);
	return 0;
}

/* Dismiss alert */
int security_dismiss_alert(security_monitor_t *monitor, uint32_t alert_id)
{
	if (!monitor || alert_id >= monitor->alert_count)
		return -1;

	monitor->alerts[alert_id].confirmed = 0;
	printf("[Security Monitor] Alert %u dismissed\n", alert_id);
	return 0;
}

/* Get alert by ID */
ids_alert_t *security_get_alert(security_monitor_t *monitor, uint32_t alert_id)
{
	if (!monitor || alert_id >= monitor->alert_count)
		return NULL;

	return &monitor->alerts[alert_id];
}

/* Create behavior profile for process */
int security_create_profile(security_monitor_t *monitor, uint32_t process_id)
{
	if (!monitor || monitor->profile_count >= 256)
		return -1;

	behavior_profile_t *profile = &monitor->profiles[monitor->profile_count];
	profile->process_id = process_id;
	profile->syscall_count = 0;
	profile->memory_accesses = 0;
	profile->file_operations = 0;
	profile->cpu_time_percent = 0.0f;
	profile->memory_percent = 0.0f;
	profile->baseline_set = 0;
	profile->last_updated = 0;

	monitor->profile_count++;

	printf("[Security Monitor] Created profile for process %u\n", process_id);
	return 0;
}

/* Update process behavior profile */
int security_update_profile(security_monitor_t *monitor, behavior_profile_t *profile)
{
	uint32_t i;

	if (!monitor || !profile)
		return -1;

	for (i = 0; i < monitor->profile_count; i++) {
		if (monitor->profiles[i].process_id == profile->process_id) {
			monitor->profiles[i] = *profile;
			printf("[Security Monitor] Updated profile for process %u\n",
			       profile->process_id);
			return 0;
		}
	}

	return -1;
}

/* Get process profile */
behavior_profile_t *security_get_profile(security_monitor_t *monitor, uint32_t process_id)
{
	uint32_t i;

	if (!monitor)
		return NULL;

	for (i = 0; i < monitor->profile_count; i++) {
		if (monitor->profiles[i].process_id == process_id)
			return &monitor->profiles[i];
	}

	return NULL;
}

/* Detect anomalies in process behavior */
int security_detect_anomaly(security_monitor_t *monitor, uint32_t process_id)
{
	behavior_profile_t *profile = security_get_profile(monitor, process_id);

	if (!profile || !profile->baseline_set)
		return 0; /* No baseline to compare */

	/* Simple anomaly detection: check for deviation from baseline */
	if (profile->cpu_time_percent > 90.0f || profile->memory_percent > 95.0f) {
		printf("[Security Monitor] ANOMALY DETECTED: Process %u using excessive resources\n",
		       process_id);
		return 1;
	}

	return 0;
}

/* Enable AI analysis integration */
int security_enable_ai_analysis(security_monitor_t *monitor, void *ai_daemon)
{
	if (!monitor)
		return -1;

	monitor->ai_daemon = ai_daemon;
	printf("[Security Monitor] AI analysis enabled\n");
	return 0;
}

/* Check process with AI threat analysis */
int security_ai_threat_check(security_monitor_t *monitor, uint32_t process_id)
{
	if (!monitor || !monitor->ai_daemon)
		return -1;

	/* AI daemon would perform threat analysis */
	printf("[Security Monitor] AI threat check for process %u\n", process_id);
	return 0;
}

/* Generate security report */
int security_generate_report(security_monitor_t *monitor, const char *filename)
{
	FILE *f;
	uint32_t i;

	if (!monitor || !filename)
		return -1;

	f = fopen(filename, "w");
	if (!f)
		return -1;

	fprintf(f, "=== Security Monitor Report ===\n");
	fprintf(f, "Enabled: %s\n", monitor->enabled ? "yes" : "no");
	fprintf(f, "Audit Level: %u\n", monitor->audit_level);
	fprintf(f, "\n=== Policy Rules ===\n");
	fprintf(f, "Total Rules: %u\n", monitor->rule_count);

	fprintf(f, "\n=== Threats ===\n");
	fprintf(f, "Known Threats: %u\n", monitor->threat_count);
	for (i = 0; i < monitor->threat_count && i < 10; i++) {
		threat_intel_t *t = &monitor->threats[i];
		fprintf(f, "  %u. %s (level=%d, occurrences=%u)\n",
		       t->threat_id, t->threat_name, t->level, t->occurrences);
	}

	fprintf(f, "\n=== Alerts ===\n");
	fprintf(f, "Active Alerts: %u\n", monitor->alert_count);
	for (i = 0; i < monitor->alert_count && i < 10; i++) {
		ids_alert_t *a = &monitor->alerts[i];
		fprintf(f, "  %u. %s (severity=%d, confirmed=%d)\n",
		       a->alert_id, a->description, a->severity, a->confirmed);
	}

	fprintf(f, "\n=== Access Log ===\n");
	fprintf(f, "Total Log Entries: %u\n", monitor->log_count);

	fclose(f);
	printf("[Security Monitor] Report generated: %s\n", filename);

	return 0;
}

/* Export access logs */
int security_export_logs(security_monitor_t *monitor, const char *filename)
{
	FILE *f;
	uint32_t i;

	if (!monitor || !filename)
		return -1;

	f = fopen(filename, "w");
	if (!f)
		return -1;

	fprintf(f, "=== Access Control Logs ===\n");
	fprintf(f, "Total Entries: %u\n\n", monitor->log_count);

	for (i = 0; i < monitor->log_count; i++) {
		access_log_t *log = &monitor->access_logs[i];
		fprintf(f, "Entry %u: subject=%u, resource=%u, type=%d, allowed=%d, rule=%u\n",
		       i, log->subject, log->resource, log->type, log->allowed, log->rule_matched);
	}

	fclose(f);
	printf("[Security Monitor] Logs exported: %s\n", filename);

	return 0;
}

/* Get threat count */
int security_get_threat_count(security_monitor_t *monitor)
{
	if (!monitor)
		return 0;

	return monitor->threat_count;
}

/* Get alert count */
int security_get_alert_count(security_monitor_t *monitor)
{
	if (!monitor)
		return 0;

	return monitor->alert_count;
}

/* Calculate overall risk score */
float security_get_risk_score(security_monitor_t *monitor)
{
	float risk = 0.0f;
	uint32_t i;

	if (!monitor)
		return 0.0f;

	/* Risk based on active threats and alerts */
	for (i = 0; i < monitor->threat_count; i++) {
		threat_intel_t *t = &monitor->threats[i];
		risk += (t->confidence * t->level);
	}

	for (i = 0; i < monitor->alert_count; i++) {
		ids_alert_t *a = &monitor->alerts[i];
		if (a->confirmed)
			risk += (a->severity * 10);
	}

	return (risk > 100.0f) ? 100.0f : risk;
}
