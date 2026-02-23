/*
 * gesture_sim.c - Gesture Recognition Simulator
 *
 * Simulates spatial gestures like pinch, swipe, and rotate for
 * holographic interaction.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

/* Gesture types */
typedef enum {
	GESTURE_PINCH,
	GESTURE_SWIPE,
	GESTURE_ROTATE,
	GESTURE_GRAB,
	GESTURE_POINT,
} gesture_type_t;

/* Hand/finger position */
typedef struct {
	float x, y, z;
	uint32_t timestamp;
	uint8_t is_valid;
} hand_position_t;

/* Gesture event */
typedef struct {
	gesture_type_t type;
	hand_position_t start;
	hand_position_t end;
	float magnitude;		/* Intensity of gesture */
	uint32_t duration_ms;		/* How long gesture lasted */
	uint32_t target_object_id;	/* Object affected */
} gesture_event_t;

/* Gesture recognizer context */
typedef struct {
	hand_position_t prev_pos;
	hand_position_t curr_pos;
	gesture_event_t last_gesture;
	uint32_t gesture_count;
	uint8_t tracking_active;
} gesture_recognizer_t;

/* Initialize gesture recognizer */
gesture_recognizer_t *gesture_init(void)
{
	gesture_recognizer_t *rec = (gesture_recognizer_t *)malloc(sizeof(gesture_recognizer_t));
	if (!rec)
		return NULL;

	rec->prev_pos = (hand_position_t){0, 0, 0, 0, 0};
	rec->curr_pos = (hand_position_t){0, 0, 0, 0, 0};
	rec->gesture_count = 0;
	rec->tracking_active = 0;

	printf("[Gesture Recognizer] Initialized\n");

	return rec;
}

/* Detect pinch gesture (closing distance between two points) */
gesture_event_t gesture_detect_pinch(gesture_recognizer_t *rec, 
				     float start_distance, float end_distance)
{
	gesture_event_t event = {0};

	if (!rec || start_distance <= 0)
		return event;

	event.type = GESTURE_PINCH;
	event.magnitude = (start_distance - end_distance) / start_distance;
	event.duration_ms = 500;

	if (event.magnitude > 0.3f) {
		printf("[Gesture] Pinch detected: magnitude=%.2f (zoom out)\n", event.magnitude);
	} else if (event.magnitude < -0.3f) {
		printf("[Gesture] Spread detected: magnitude=%.2f (zoom in)\n", event.magnitude);
	}

	rec->gesture_count++;
	rec->last_gesture = event;

	return event;
}

/* Detect swipe gesture (fast movement in direction) */
gesture_event_t gesture_detect_swipe(gesture_recognizer_t *rec,
				     float start_x, float start_y,
				     float end_x, float end_y)
{
	gesture_event_t event = {0};
	float dx, dy, distance;

	if (!rec)
		return event;

	dx = end_x - start_x;
	dy = end_y - start_y;
	distance = (float)sqrt(dx * dx + dy * dy);

	if (distance > 1.0f) { /* Minimum swipe distance */
		event.type = GESTURE_SWIPE;
		event.start = (hand_position_t){start_x, start_y, 0, 0, 1};
		event.end = (hand_position_t){end_x, end_y, 0, 0, 1};
		event.magnitude = distance;

		if (dx > dy) {
			printf("[Gesture] Swipe right: distance=%.2f\n", distance);
		} else {
			printf("[Gesture] Swipe down: distance=%.2f\n", distance);
		}

		rec->gesture_count++;
		rec->last_gesture = event;
	}

	return event;
}

/* Detect rotation gesture */
gesture_event_t gesture_detect_rotate(gesture_recognizer_t *rec, float angle_degrees)
{
	gesture_event_t event = {0};

	if (!rec || angle_degrees == 0)
		return event;

	event.type = GESTURE_ROTATE;
	event.magnitude = angle_degrees;

	printf("[Gesture] Rotate detected: %.1f degrees\n", angle_degrees);

	rec->gesture_count++;
	rec->last_gesture = event;

	return event;
}

/* Detect grab gesture (grasp on object) */
gesture_event_t gesture_detect_grab(gesture_recognizer_t *rec, 
				    uint32_t object_id, float grip_strength)
{
	gesture_event_t event = {0};

	if (!rec || grip_strength <= 0)
		return event;

	event.type = GESTURE_GRAB;
	event.target_object_id = object_id;
	event.magnitude = grip_strength;

	printf("[Gesture] Grab detected: object=%u, strength=%.2f\n", object_id, grip_strength);

	rec->gesture_count++;
	rec->last_gesture = event;

	return event;
}

/* Detect point gesture (finger pointing at object) */
gesture_event_t gesture_detect_point(gesture_recognizer_t *rec,
				     uint32_t object_id, float confidence)
{
	gesture_event_t event = {0};

	if (!rec || confidence < 0.5f)
		return event;

	event.type = GESTURE_POINT;
	event.target_object_id = object_id;
	event.magnitude = confidence;

	printf("[Gesture] Point detected: object=%u, confidence=%.2f\n", object_id, confidence);

	rec->gesture_count++;
	rec->last_gesture = event;

	return event;
}

/* Update hand tracking */
int gesture_update_position(gesture_recognizer_t *rec, float x, float y, float z)
{
	if (!rec)
		return -1;

	rec->prev_pos = rec->curr_pos;
	rec->curr_pos = (hand_position_t){x, y, z, 0, 1};
	rec->tracking_active = 1;

	return 0;
}

/* Get last detected gesture */
gesture_event_t gesture_get_last_event(gesture_recognizer_t *rec)
{
	if (!rec)
		return (gesture_event_t){0};

	return rec->last_gesture;
}

/* Stop tracking */
int gesture_stop_tracking(gesture_recognizer_t *rec)
{
	if (!rec)
		return -1;

	rec->tracking_active = 0;
	return 0;
}

/* Cleanup */
int gesture_destroy(gesture_recognizer_t *rec)
{
	if (!rec)
		return -1;

	printf("[Gesture Recognizer] Destroyed (total gestures: %u)\n", rec->gesture_count);

	free(rec);
	return 0;
}

/* Demo */
#ifdef GESTURE_DEMO
int main()
{
	gesture_recognizer_t *rec = gesture_init();

	printf("\n[Demo] Detecting gestures...\n");

	gesture_detect_pinch(rec, 5.0f, 3.0f);
	gesture_detect_swipe(rec, 0.0f, 0.0f, 5.0f, 0.0f);
	gesture_detect_rotate(rec, 45.0f);
	gesture_detect_grab(rec, 1, 0.9f);
	gesture_detect_point(rec, 2, 0.95f);

	gesture_destroy(rec);
	return 0;
}
#endif
