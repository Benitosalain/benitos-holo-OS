/*
 * mm.h - Memory Management Module Header
 *
 * Provides kernel memory allocation and management services.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_MM_MM_H__
#define __KERNEL_MM_MM_H__

#include <stddef.h>
#include <stdint.h>

/* Memory module statistics */
typedef struct {
	uint32_t total_memory;		/* Total kernel memory */
	uint32_t allocated;		/* Currently allocated */
	uint32_t free;			/* Currently free */
	uint32_t peak_usage;		/* Peak usage seen */
	uint32_t alloc_count;		/* Total allocations */
	uint32_t free_count;		/* Total frees */
} mm_stats_t;

/* Memory module context */
typedef struct {
	void *heap_base;		/* Heap base address */
	uint32_t heap_size;		/* Heap size */
	mm_stats_t stats;		/* Module statistics */
	uint8_t initialized;		/* Initialization flag */
} mm_module_t;

/* Module lifecycle */
mm_module_t *mm_module_init(uint32_t heap_size);
int mm_module_destroy(mm_module_t *mm);

/* Allocation functions */
void *kmalloc(size_t size);
void *kzalloc(size_t size);
void *krealloc(void *ptr, size_t size);
void kfree(void *ptr);

/* Memory statistics */
mm_stats_t *mm_get_stats(mm_module_t *mm);
void mm_dump_stats(mm_module_t *mm);

#endif /* __KERNEL_MM_MM_H__ */
