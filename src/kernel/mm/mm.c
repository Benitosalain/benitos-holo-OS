/*
 * mm.c - Memory Management Module Implementation
 *
 * Provides kernel memory allocation and page management.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "mm.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define DEFAULT_HEAP_SIZE	(4 * 1024 * 1024) /* 4MB default */
#define BLOCK_SIZE		64		/* 64-byte blocks */
#define MAX_BLOCKS		(DEFAULT_HEAP_SIZE / BLOCK_SIZE)

/* Memory block descriptor */
typedef struct {
	size_t size;			/* Block size */
	uint8_t used;			/* Is block used */
} mem_block_t;

/* Global memory module instance */
static mm_module_t *_mm_module = NULL;

/* Initialize memory management module */
mm_module_t *mm_module_init(uint32_t heap_size)
{
	mm_module_t *mm = (mm_module_t *)malloc(sizeof(mm_module_t));
	if (!mm)
		return NULL;

	if (heap_size == 0)
		heap_size = DEFAULT_HEAP_SIZE;

	mm->heap_base = malloc(heap_size);
	if (!mm->heap_base) {
		free(mm);
		return NULL;
	}

	mm->heap_size = heap_size;
	mm->initialized = 1;
	memset(&mm->stats, 0, sizeof(mm_stats_t));
	mm->stats.total_memory = heap_size;
	mm->stats.free = heap_size;

	_mm_module = mm;

	printf("[MM Module] Initialized: heap_size=%u KB\n", heap_size / 1024);

	return mm;
}

/* Destroy memory management module */
int mm_module_destroy(mm_module_t *mm)
{
	if (!mm)
		return -1;

	if (mm->heap_base)
		free(mm->heap_base);

	free(mm);
	_mm_module = NULL;

	printf("[MM Module] Destroyed\n");
	return 0;
}

/* Kernel memory allocate */
void *kmalloc(size_t size)
{
	void *ptr;

	if (!_mm_module || !_mm_module->initialized)
		return NULL;

	ptr = malloc(size);
	if (ptr) {
		_mm_module->stats.allocated += size;
		_mm_module->stats.alloc_count++;

		if (_mm_module->stats.allocated > _mm_module->stats.peak_usage)
			_mm_module->stats.peak_usage = _mm_module->stats.allocated;

		_mm_module->stats.free = _mm_module->stats.total_memory -
					 _mm_module->stats.allocated;
	}

	return ptr;
}

/* Kernel memory allocate and zero */
void *kzalloc(size_t size)
{
	void *ptr = kmalloc(size);
	if (ptr)
		memset(ptr, 0, size);
	return ptr;
}

/* Kernel memory reallocate */
void *krealloc(void *ptr, size_t size)
{
	void *new_ptr;

	if (!_mm_module || !_mm_module->initialized)
		return NULL;

	new_ptr = realloc(ptr, size);
	if (new_ptr) {
		_mm_module->stats.alloc_count++;
	}

	return new_ptr;
}

/* Kernel memory free */
void kfree(void *ptr)
{
	if (!_mm_module || !_mm_module->initialized)
		return;

	if (ptr) {
		free(ptr);
		_mm_module->stats.free_count++;
	}
}

/* Get memory statistics */
mm_stats_t *mm_get_stats(mm_module_t *mm)
{
	if (!mm)
		return NULL;

	return &mm->stats;
}

/* Dump memory statistics */
void mm_dump_stats(mm_module_t *mm)
{
	if (!mm)
		return;

	printf("\n=== Memory Management Statistics ===\n");
	printf("Total Memory: %u KB\n", mm->stats.total_memory / 1024);
	printf("Allocated: %u KB\n", mm->stats.allocated / 1024);
	printf("Free: %u KB\n", mm->stats.free / 1024);
	printf("Peak Usage: %u KB\n", mm->stats.peak_usage / 1024);
	printf("Allocations: %u\n", mm->stats.alloc_count);
	printf("Frees: %u\n", mm->stats.free_count);
	printf("Utilization: %.1f%%\n",
	       (float)mm->stats.allocated / mm->stats.total_memory * 100.0f);
}
