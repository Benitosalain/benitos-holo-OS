/*
 * ipc.c - Inter-Process Communication Module Implementation
 *
 * Implements message passing queues and synchronization primitives.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include "ipc.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Initialize IPC module */
ipc_module_t *ipc_module_init(void)
{
	ipc_module_t *ipc = (ipc_module_t *)malloc(sizeof(ipc_module_t));
	if (!ipc)
		return NULL;

	ipc->queues = (ipc_queue_t *)malloc(sizeof(ipc_queue_t) * IPC_MAX_QUEUES);
	if (!ipc->queues) {
		free(ipc);
		return NULL;
	}

	ipc->semaphores = (ipc_semaphore_t *)malloc(sizeof(ipc_semaphore_t) *
						   IPC_MAX_SEMAPHORES);
	if (!ipc->semaphores) {
		free(ipc->queues);
		free(ipc);
		return NULL;
	}

	ipc->queue_count = 0;
	ipc->semaphore_count = 0;
	ipc->next_msg_id = 1;
	ipc->initialized = 1;

	memset(ipc->queues, 0, sizeof(ipc_queue_t) * IPC_MAX_QUEUES);
	memset(ipc->semaphores, 0, sizeof(ipc_semaphore_t) * IPC_MAX_SEMAPHORES);

	printf("[IPC Module] Initialized\n");

	return ipc;
}

/* Destroy IPC module */
int ipc_module_destroy(ipc_module_t *ipc)
{
	uint32_t i;

	if (!ipc)
		return -1;

	for (i = 0; i < ipc->queue_count; i++) {
		if (ipc->queues[i].messages)
			free(ipc->queues[i].messages);
	}

	free(ipc->queues);
	free(ipc->semaphores);
	free(ipc);

	printf("[IPC Module] Destroyed\n");
	return 0;
}

/* Create message queue */
uint32_t ipc_queue_create(ipc_module_t *ipc, uint32_t max_size)
{
	ipc_queue_t *queue;

	if (!ipc || ipc->queue_count >= IPC_MAX_QUEUES)
		return 0;

	queue = &ipc->queues[ipc->queue_count];
	queue->queue_id = ipc->queue_count;
	queue->max_size = max_size;
	queue->head = 0;
	queue->tail = 0;
	queue->count = 0;

	queue->messages = (ipc_message_t *)malloc(sizeof(ipc_message_t) * max_size);
	if (!queue->messages)
		return 0;

	memset(queue->messages, 0, sizeof(ipc_message_t) * max_size);

	ipc->queue_count++;

	printf("[IPC Module] Created queue %u (max_size=%u)\n", queue->queue_id, max_size);

	return queue->queue_id;
}

/* Destroy message queue */
int ipc_queue_destroy(ipc_module_t *ipc, uint32_t queue_id)
{
	if (!ipc || queue_id >= ipc->queue_count)
		return -1;

	if (ipc->queues[queue_id].messages) {
		free(ipc->queues[queue_id].messages);
		ipc->queues[queue_id].messages = NULL;
	}

	printf("[IPC Module] Destroyed queue %u\n", queue_id);
	return 0;
}

/* Send message to queue */
int ipc_send_message(ipc_module_t *ipc, ipc_message_t *msg)
{
	ipc_queue_t *queue;

	if (!ipc || !msg || msg->receiver_id >= ipc->queue_count)
		return -1;

	queue = &ipc->queues[msg->receiver_id];

	if (queue->count >= queue->max_size) {
		printf("[IPC Module] Queue %u full\n", msg->receiver_id);
		return -1;
	}

	msg->msg_id = ipc->next_msg_id++;
	queue->messages[queue->tail] = *msg;
	queue->tail = (queue->tail + 1) % queue->max_size;
	queue->count++;

	printf("[IPC Module] Message sent: type=%d, from=%u, to=%u\n",
	       msg->type, msg->sender_id, msg->receiver_id);

	return msg->msg_id;
}

/* Receive message from queue */
int ipc_receive_message(ipc_module_t *ipc, uint32_t queue_id, ipc_message_t *msg)
{
	ipc_queue_t *queue;

	if (!ipc || !msg || queue_id >= ipc->queue_count)
		return -1;

	queue = &ipc->queues[queue_id];

	if (queue->count == 0) {
		printf("[IPC Module] Queue %u empty\n", queue_id);
		return -1;
	}

	*msg = queue->messages[queue->head];
	queue->head = (queue->head + 1) % queue->max_size;
	queue->count--;

	printf("[IPC Module] Message received: id=%u, type=%d\n", msg->msg_id, msg->type);

	return 0;
}

/* Get queue size */
uint32_t ipc_queue_size(ipc_module_t *ipc, uint32_t queue_id)
{
	if (!ipc || queue_id >= ipc->queue_count)
		return 0;

	return ipc->queues[queue_id].count;
}

/* Create semaphore */
uint32_t ipc_semaphore_create(ipc_module_t *ipc, int32_t initial_value)
{
	ipc_semaphore_t *sem;

	if (!ipc || ipc->semaphore_count >= IPC_MAX_SEMAPHORES)
		return 0;

	sem = &ipc->semaphores[ipc->semaphore_count];
	sem->sem_id = ipc->semaphore_count;
	sem->count = initial_value;
	sem->waiters = 0;

	ipc->semaphore_count++;

	printf("[IPC Module] Created semaphore %u (initial=%d)\n", sem->sem_id, initial_value);

	return sem->sem_id;
}

/* Wait on semaphore (P operation) */
int ipc_semaphore_wait(ipc_module_t *ipc, uint32_t sem_id)
{
	ipc_semaphore_t *sem;

	if (!ipc || sem_id >= ipc->semaphore_count)
		return -1;

	sem = &ipc->semaphores[sem_id];

	if (sem->count > 0) {
		sem->count--;
		return 0;
	}

	sem->waiters++;
	printf("[IPC Module] Semaphore %u wait (count=%d, waiters=%u)\n",
	       sem_id, sem->count, sem->waiters);

	return 0;
}

/* Signal semaphore (V operation) */
int ipc_semaphore_signal(ipc_module_t *ipc, uint32_t sem_id)
{
	ipc_semaphore_t *sem;

	if (!ipc || sem_id >= ipc->semaphore_count)
		return -1;

	sem = &ipc->semaphores[sem_id];
	sem->count++;

	if (sem->waiters > 0) {
		sem->waiters--;
		printf("[IPC Module] Semaphore %u signal (waking waiter)\n", sem_id);
	}

	return 0;
}

/* Broadcast message to all queues */
int ipc_broadcast_message(ipc_module_t *ipc, ipc_message_t *msg)
{
	uint32_t i;
	int count = 0;

	if (!ipc || !msg)
		return -1;

	for (i = 0; i < ipc->queue_count; i++) {
		msg->receiver_id = i;
		if (ipc_send_message(ipc, msg) >= 0)
			count++;
	}

	printf("[IPC Module] Broadcast message sent to %d queues\n", count);
	return count;
}
