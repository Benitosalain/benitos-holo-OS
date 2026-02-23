/*
 * ipc.h - Inter-Process Communication Module Header
 *
 * Provides message passing and synchronization primitives between kernel tasks.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#ifndef __KERNEL_IPC_IPC_H__
#define __KERNEL_IPC_IPC_H__

#include <stdint.h>
#include <stddef.h>

#define IPC_MAX_MESSAGES	256
#define IPC_MAX_QUEUES		32
#define IPC_MAX_SEMAPHORES	64

/* Message types */
typedef enum {
	IPC_MSG_DATA,			/* Data message */
	IPC_MSG_EVENT,			/* Event notification */
	IPC_MSG_COMMAND,		/* Command */
	IPC_MSG_RESPONSE,		/* Command response */
} ipc_msg_type_t;

/* Message structure */
typedef struct {
	uint32_t msg_id;		/* Message identifier */
	ipc_msg_type_t type;		/* Message type */
	uint32_t sender_id;		/* Sender task ID */
	uint32_t receiver_id;		/* Receiver task ID */
	void *data;			/* Message payload */
	size_t data_size;		/* Payload size */
	uint32_t timestamp;		/* Send timestamp */
} ipc_message_t;

/* Message queue structure */
typedef struct {
	uint32_t queue_id;		/* Queue identifier */
	ipc_message_t *messages;	/* Message buffer */
	uint32_t head;			/* Queue head */
	uint32_t tail;			/* Queue tail */
	uint32_t count;			/* Messages in queue */
	uint32_t max_size;		/* Maximum capacity */
} ipc_queue_t;

/* Semaphore for synchronization */
typedef struct {
	uint32_t sem_id;		/* Semaphore identifier */
	int32_t count;			/* Semaphore count */
	uint32_t waiters;		/* Processes waiting */
} ipc_semaphore_t;

/* IPC module context */
typedef struct {
	ipc_queue_t *queues;		/* Message queues */
	uint32_t queue_count;		/* Active queues */
	ipc_semaphore_t *semaphores;	/* Semaphore pool */
	uint32_t semaphore_count;	/* Active semaphores */
	uint32_t next_msg_id;		/* Next message ID */
	uint8_t initialized;		/* Initialization flag */
} ipc_module_t;

/* Module lifecycle */
ipc_module_t *ipc_module_init(void);
int ipc_module_destroy(ipc_module_t *ipc);

/* Queue operations */
uint32_t ipc_queue_create(ipc_module_t *ipc, uint32_t max_size);
int ipc_queue_destroy(ipc_module_t *ipc, uint32_t queue_id);
int ipc_send_message(ipc_module_t *ipc, ipc_message_t *msg);
int ipc_receive_message(ipc_module_t *ipc, uint32_t queue_id, ipc_message_t *msg);
uint32_t ipc_queue_size(ipc_module_t *ipc, uint32_t queue_id);

/* Synchronization primitives */
uint32_t ipc_semaphore_create(ipc_module_t *ipc, int32_t initial_value);
int ipc_semaphore_wait(ipc_module_t *ipc, uint32_t sem_id);
int ipc_semaphore_signal(ipc_module_t *ipc, uint32_t sem_id);

/* Broadcast operations */
int ipc_broadcast_message(ipc_module_t *ipc, ipc_message_t *msg);

#endif /* __KERNEL_IPC_IPC_H__ */
