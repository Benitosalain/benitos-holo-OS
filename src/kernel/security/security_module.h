/*
 * security_module.h - Security Module Header
 *
 * Organizes security monitoring, threat detection, and access control.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_SECURITY_MODULE_H__
#define __KERNEL_SECURITY_MODULE_H__

#include <stdint.h>

/* Forward declaration */
typedef struct security_monitor security_monitor_t;

/* Security module context */
typedef struct {
	security_monitor_t *monitor;	/* Security monitor */
	uint8_t initialized;		/* Initialization flag */
	uint32_t threat_level;		/* Current threat level (0-100) */
} security_module_t;

/* Module lifecycle */
security_module_t *security_module_init(uint32_t max_rules, uint32_t max_logs);
int security_module_destroy(security_module_t *mod);
int security_module_enable(security_module_t *mod);
int security_module_disable(security_module_t *mod);

/* Access to monitor */
security_monitor_t *security_module_get_monitor(security_module_t *mod);

/* Module control */
int security_module_set_threat_level(security_module_t *mod, uint32_t level);
uint32_t security_module_get_threat_level(security_module_t *mod);

/* Module statistics */
void security_module_dump_stats(security_module_t *mod);

#endif /* __KERNEL_SECURITY_MODULE_H__ */
