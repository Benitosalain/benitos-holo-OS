/*
 * security_monitor.h - Kernel Security Monitoring Definitions
 *
 * Defines security monitoring subsystem for real-time threat detection,
 * anomaly analysis, and security policy enforcement.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_SECURITY_MONITOR_H__
#define __KERNEL_SECURITY_MONITOR_H__

#include <stdint.h>

/* Security policy types */
typedef enum {
	SEC_POLICY_ALLOW,		/* Allow operation */
	SEC_POLICY_DENY,		/* Deny operation */
	SEC_POLICY_AUDIT,		/* Log and allow */
	SEC_POLICY_ALERT,		/* Alert and allow */
} security_policy_t;

/* Access control type */
typedef enum {
	AC_TYPE_SYSCALL,		/* System call access */
	AC_TYPE_MEMORY,			/* Memory access */
	AC_TYPE_FILE,			/* File system access */
	AC_TYPE_NETWORK,		/* Network access */
	AC_TYPE_RESOURCE,		/* Resource access */
	AC_TYPE_PRIVILEGE,		/* Privilege escalation */
} access_control_type_t;

/* Threat severity levels */
typedef enum {
	THREAT_LOW = 1,		/* Low threat level */
	THREAT_MEDIUM = 2,	/* Medium threat level */
	THREAT_HIGH = 3,	/* High threat level */
	THREAT_CRITICAL = 4,	/* Critical threat level */
} threat_level_t;

/* Security policy rule */
typedef struct {
	uint32_t rule_id;		/* Unique rule identifier */
	access_control_type_t type;	/* Type of access control */
	uint32_t subject_id;		/* Subject (process/user ID) */
	uint32_t object_id;		/* Object ID */
	security_policy_t policy;	/* Policy action */
	uint32_t priority;		/* Rule priority */
} security_rule_t;

/* Access control entry */
typedef struct {
	uint32_t subject;		/* Requesting entity */
	uint32_t resource;		/* Target resource */
	access_control_type_t type;	/* Access type */
	uint32_t timestamp;		/* When access occurred */
	uint8_t allowed;		/* Was access allowed */
	uint32_t rule_matched;		/* Matched rule ID */
} access_log_t;

/* Threat intel data */
typedef struct {
	uint32_t threat_id;		/* Threat identifier */
	char threat_name[128];		/* Threat name/description */
	threat_level_t level;		/* Severity level */
	uint32_t signature;		/* Threat signature */
	uint32_t occurrences;		/* Times detected */
	uint32_t last_seen;		/* Last detection timestamp */
	float confidence;		/* Detection confidence */
} threat_intel_t;

/* Intrusion detection system data */
typedef struct {
	uint32_t alert_id;		/* Alert identifier */
	threat_level_t severity;	/* Alert severity */
	uint32_t detection_type;	/* How threat was detected */
	uint32_t timestamp;		/* Detection timestamp */
	uint32_t process_id;		/* Affected process */
	char description[256];		/* Alert description */
	uint8_t confirmed;		/* Verified threat */
} ids_alert_t;

/* Behavior profile for anomaly detection */
typedef struct {
	uint32_t process_id;		/* Process being monitored */
	uint32_t syscall_count;		/* Total syscalls made */
	uint32_t memory_accesses;	/* Memory access count */
	uint32_t file_operations;	/* File operations count */
	float cpu_time_percent;		/* CPU time percentage */
	float memory_percent;		/* Memory usage percentage */
	uint32_t baseline_set;		/* Baseline established flag */
	uint64_t last_updated;		/* Last profile update */
} behavior_profile_t;

/* Security monitor context */
typedef struct {
	security_rule_t *rules;		/* Security policy rules */
	uint32_t rule_count;		/* Number of rules */
	access_log_t *access_logs;	/* Access control logs */
	uint32_t log_count;		/* Number of log entries */
	threat_intel_t *threats;	/* Known threat database */
	uint32_t threat_count;		/* Number of threats */
	ids_alert_t *alerts;		/* IDS alerts */
	uint32_t alert_count;		/* Number of alerts */
	behavior_profile_t *profiles;	/* Process behavior profiles */
	uint32_t profile_count;		/* Number of profiles */
	uint32_t enabled;		/* Monitor enabled flag */
	uint32_t audit_level;		/* Audit verbosity (0-3) */
	void *ai_daemon;		/* AI daemon reference */
} security_monitor_t;

/* Function declarations */

/* Lifecycle management */
security_monitor_t *security_monitor_init(uint32_t max_rules, uint32_t max_logs);
int security_monitor_destroy(security_monitor_t *monitor);
int security_monitor_enable(security_monitor_t *monitor);
int security_monitor_disable(security_monitor_t *monitor);
int security_monitor_set_audit_level(security_monitor_t *monitor, uint32_t level);

/* Policy management */
int security_add_rule(security_monitor_t *monitor, security_rule_t *rule);
int security_remove_rule(security_monitor_t *monitor, uint32_t rule_id);
int security_update_rule(security_monitor_t *monitor, security_rule_t *rule);
security_rule_t *security_find_rule(security_monitor_t *monitor, uint32_t rule_id);

/* Access control */
int security_check_access(security_monitor_t *monitor, uint32_t subject,
			  uint32_t resource, access_control_type_t type);
int security_log_access(security_monitor_t *monitor, access_log_t *log);
int security_deny_access(security_monitor_t *monitor, uint32_t subject,
			 uint32_t resource);

/* Threat management */
int security_add_threat(security_monitor_t *monitor, threat_intel_t *threat);
int security_update_threat(security_monitor_t *monitor, threat_intel_t *threat);
threat_intel_t *security_find_threat(security_monitor_t *monitor, uint32_t threat_id);
int security_report_threat(security_monitor_t *monitor, uint32_t threat_id);

/* IDS and alerting */
int security_raise_alert(security_monitor_t *monitor, ids_alert_t *alert);
int security_confirm_alert(security_monitor_t *monitor, uint32_t alert_id);
int security_dismiss_alert(security_monitor_t *monitor, uint32_t alert_id);
ids_alert_t *security_get_alert(security_monitor_t *monitor, uint32_t alert_id);

/* Behavior profiling */
int security_create_profile(security_monitor_t *monitor, uint32_t process_id);
int security_update_profile(security_monitor_t *monitor, behavior_profile_t *profile);
behavior_profile_t *security_get_profile(security_monitor_t *monitor, uint32_t process_id);
int security_detect_anomaly(security_monitor_t *monitor, uint32_t process_id);

/* AI integration */
int security_enable_ai_analysis(security_monitor_t *monitor, void *ai_daemon);
int security_ai_threat_check(security_monitor_t *monitor, uint32_t process_id);

/* Reporting and analysis */
int security_generate_report(security_monitor_t *monitor, const char *filename);
int security_export_logs(security_monitor_t *monitor, const char *filename);
int security_get_threat_count(security_monitor_t *monitor);
int security_get_alert_count(security_monitor_t *monitor);
float security_get_risk_score(security_monitor_t *monitor);

#endif /* __KERNEL_SECURITY_MONITOR_H__ */
