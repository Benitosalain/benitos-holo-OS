/*
 * voice_sim.c - Voice Command Simulator
 *
 * Simulates voice recognition and natural language processing
 * for spatial UI control.
 *
 * Copyright (C) 2026 Benitos Project
 * SPDX-License-Identifier: GPL-2.0+
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Voice command types */
typedef enum {
	VOICE_CMD_OPEN,
	VOICE_CMD_CLOSE,
	VOICE_CMD_MOVE,
	VOICE_CMD_ARRANGE,
	VOICE_CMD_ZOOM,
	VOICE_CMD_SELECT,
	VOICE_CMD_UNKNOWN,
} voice_command_type_t;

/* Voice command structure */
typedef struct {
	voice_command_type_t type;
	char target[64];		/* Target app/object */
	float param1, param2, param3; /* Command parameters */
	float confidence;		/* Recognition confidence (0-1) */
} voice_command_t;

/* Voice recognizer context */
typedef struct {
	uint32_t command_count;
	float accuracy;
	uint8_t listening;
} voice_recognizer_t;

/* Initialize voice recognizer */
voice_recognizer_t *voice_init(void)
{
	voice_recognizer_t *rec = (voice_recognizer_t *)malloc(sizeof(voice_recognizer_t));
	if (!rec)
		return NULL;

	rec->command_count = 0;
	rec->accuracy = 0.92f; /* 92% baseline accuracy */
	rec->listening = 0;

	printf("[Voice Recognizer] Initialized (accuracy: %.1f%%)\n", rec->accuracy * 100.0f);

	return rec;
}

/* Start listening for voice input */
int voice_start_listening(voice_recognizer_t *rec)
{
	if (!rec)
		return -1;

	rec->listening = 1;
	printf("[Voice] Listening...\n");

	return 0;
}

/* Stop listening */
int voice_stop_listening(voice_recognizer_t *rec)
{
	if (!rec)
		return -1;

	rec->listening = 0;
	printf("[Voice] Stopped listening\n");

	return 0;
}

/* Parse voice input and extract command */
voice_command_t voice_parse_command(voice_recognizer_t *rec, const char *input)
{
	voice_command_t cmd = {0};

	if (!rec || !input)
		return cmd;

	cmd.confidence = 0.85f; /* Default confidence */

	/* Simple keyword matching */
	if (strstr(input, "open") != NULL) {
		cmd.type = VOICE_CMD_OPEN;

		if (strstr(input, "calculator") != NULL) {
			strcpy(cmd.target, "Calculator");
		} else if (strstr(input, "browser") != NULL) {
			strcpy(cmd.target, "Browser");
		} else if (strstr(input, "terminal") != NULL) {
			strcpy(cmd.target, "Terminal");
		} else if (strstr(input, "mail") != NULL) {
			strcpy(cmd.target, "Mail");
		} else {
			strcpy(cmd.target, "Unknown");
			cmd.confidence = 0.60f;
		}

		printf("[Voice] Recognized: OPEN %s (confidence: %.2f)\n", cmd.target, cmd.confidence);
	} else if (strstr(input, "close") != NULL) {
		cmd.type = VOICE_CMD_CLOSE;
		cmd.confidence = 0.95f;
		printf("[Voice] Recognized: CLOSE (confidence: %.2f)\n", cmd.confidence);
	} else if (strstr(input, "move") != NULL || strstr(input, "position") != NULL) {
		cmd.type = VOICE_CMD_MOVE;

		if (strstr(input, "left") != NULL) {
			cmd.param1 = -2.0f;
		} else if (strstr(input, "right") != NULL) {
			cmd.param1 = 2.0f;
		} else if (strstr(input, "up") != NULL) {
			cmd.param2 = 1.0f;
		} else if (strstr(input, "down") != NULL) {
			cmd.param2 = -1.0f;
		}

		printf("[Voice] Recognized: MOVE (params: %.1f, %.1f)\n", cmd.param1, cmd.param2);
	} else if (strstr(input, "arrange") != NULL) {
		cmd.type = VOICE_CMD_ARRANGE;
		cmd.confidence = 0.98f;
		printf("[Voice] Recognized: ARRANGE (confidence: %.2f)\n", cmd.confidence);
	} else if (strstr(input, "zoom") != NULL) {
		cmd.type = VOICE_CMD_ZOOM;

		if (strstr(input, "in") != NULL) {
			cmd.param1 = 1.2f;
		} else if (strstr(input, "out") != NULL) {
			cmd.param1 = 0.8f;
		}

		printf("[Voice] Recognized: ZOOM (factor: %.2f)\n", cmd.param1);
	} else if (strstr(input, "select") != NULL) {
		cmd.type = VOICE_CMD_SELECT;

		if (strstr(input, "all") != NULL) {
			strcpy(cmd.target, "all");
		}

		printf("[Voice] Recognized: SELECT\n");
	} else {
		cmd.type = VOICE_CMD_UNKNOWN;
		cmd.confidence = 0.30f;
		printf("[Voice] Unknown command (confidence: %.2f): %s\n", cmd.confidence, input);
	}

	rec->command_count++;
	return cmd;
}

/* Text-to-speech feedback */
int voice_speak(voice_recognizer_t *rec, const char *text)
{
	if (!rec || !text)
		return -1;

	printf("[Voice Output] 🔊 \"%s\"\n", text);

	return 0;
}

/* Confirm command with audio feedback */
int voice_confirm(voice_recognizer_t *rec, const char *action)
{
	if (!rec || !action)
		return -1;

	printf("[Voice] Confirmed: %s\n", action);
	return 0;
}

/* Advanced: Natural language understanding */
void voice_analyze_intent(voice_command_t *cmd)
{
	if (!cmd)
		return;

	printf("[NLP Analysis] ");

	switch (cmd->type) {
	case VOICE_CMD_OPEN:
		printf("Intent: APPLICATION_LAUNCH, Target: %s\n", cmd->target);
		break;
	case VOICE_CMD_CLOSE:
		printf("Intent: APPLICATION_CLOSE\n");
		break;
	case VOICE_CMD_MOVE:
		printf("Intent: WINDOW_MANIPULATION, Direction: (%.1f, %.1f)\n",
		       cmd->param1, cmd->param2);
		break;
	case VOICE_CMD_ARRANGE:
		printf("Intent: WORKSPACE_ORGANIZATION\n");
		break;
	case VOICE_CMD_ZOOM:
		printf("Intent: VIEW_SCALE, Factor: %.2f\n", cmd->param1);
		break;
	case VOICE_CMD_SELECT:
		printf("Intent: SELECTION_ACTION\n");
		break;
	default:
		printf("Intent: UNKNOWN\n");
		break;
	}
}

/* Cleanup */
int voice_destroy(voice_recognizer_t *rec)
{
	if (!rec)
		return -1;

	printf("[Voice Recognizer] Destroyed (total commands: %u)\n", rec->command_count);

	free(rec);
	return 0;
}

/* Demo */
#ifdef VOICE_DEMO
int main()
{
	voice_recognizer_t *rec = voice_init();

	printf("\n[Demo] Processing voice commands...\n\n");

	voice_command_t cmd1 = voice_parse_command(rec, "open calculator");
	voice_analyze_intent(&cmd1);

	voice_command_t cmd2 = voice_parse_command(rec, "move window left");
	voice_analyze_intent(&cmd2);

	voice_command_t cmd3 = voice_parse_command(rec, "arrange all windows");
	voice_analyze_intent(&cmd3);

	voice_command_t cmd4 = voice_parse_command(rec, "zoom in");
	voice_analyze_intent(&cmd4);

	voice_destroy(rec);
	return 0;
}
#endif
