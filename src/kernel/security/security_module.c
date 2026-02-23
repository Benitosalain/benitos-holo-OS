/*
 * security_module.c - Security Module Implementation
 *
 * Integrates security monitoring as unified module.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "security_module.h"
#include "../../../include/security_monitor.h"
#include <stdlib.h>
#include <stdio.h>

/* Initialize security module */
security_module_t *security_module_init(uint32_t max_rules, uint32_t max_logs)
{
	security_module_t *mod = (security_module_t *)malloc(sizeof(security_module_t));
	if (!mod)
		return NULL;

	mod->monitor = security_monitor_init(max_rules, max_logs);
	if (!mod->monitor) {
		free(mod);
		return NULL;
	}

	mod->initialized = 1;
	mod->threat_level = 0;

	printf("[Security Module] Initialized: rules=%u, logs=%u\n", max_rules, max_logs);

	return mod;
}

/* Destroy security module */
int security_module_destroy(security_module_t *mod)
{
	if (!mod)
		return -1;

	if (mod->monitor)
		security_monitor_destroy(mod->monitor);

	free(mod);

	printf("[Security Module] Destroyed\n");
	return 0;
}

/* Enable security monitoring */
int security_module_enable(security_module_t *mod)
{
	if (!mod || !mod->monitor)
		return -1;

	security_monitor_enable(mod->monitor);
	printf("[Security Module] Enabled\n");
	return 0;
}

/* Disable security monitoring */
int security_module_disable(security_module_t *mod)
{
	if (!mod || !mod->monitor)
		return -1;

	security_monitor_disable(mod->monitor);
	printf("[Security Module] Disabled\n");
	return 0;
}

/* Get monitor instance */
security_monitor_t *security_module_get_monitor(security_module_t *mod)
{
	if (!mod)
		return NULL;

	return mod->monitor;
}

/* Set threat level */
int security_module_set_threat_level(security_module_t *mod, uint32_t level)
{
	if (!mod || level > 100)
		return -1;

	mod->threat_level = level;

	if (level > 75) {
		security_monitor_set_audit_level(mod->monitor, 3);
	} else if (level > 50) {
		security_monitor_set_audit_level(mod->monitor, 2);
	} else {
		security_monitor_set_audit_level(mod->monitor, 1);
	}

	printf("[Security Module] Threat level set to %u\n", level);
	return 0;
}

/* Get threat level */
uint32_t security_module_get_threat_level(security_module_t *mod)
{
	if (!mod)
		return 0;

	return mod->threat_level;
}

/* Dump module statistics */
void security_module_dump_stats(security_module_t *mod)
{
	if (!mod || !mod->monitor)
		return;

	printf("\n=== Security Module Statistics ===\n");
	printf("Initialized: %s\n", mod->initialized ? "yes" : "no");
	printf("Threat Level: %u/100\n", mod->threat_level);
	printf("Risk Score: %.1f\n", security_get_risk_score(mod->monitor));
	printf("Threats Detected: %d\n", security_get_threat_count(mod->monitor));
	printf("Active Alerts: %d\n", security_get_alert_count(mod->monitor));
}
