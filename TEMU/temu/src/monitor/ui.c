#include "monitor.h"
#include "temu.h"
#include "expr.h"
#include "watchpoint.h"
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <stdlib.h>

static char *skip_spaces(char *text) {
	while (isspace((unsigned char)*text)) {
		text++;
	}
	return text;
}

static char *take_word(char **text) {
	char *word = *text;
	char *end = word;
	while (*end != '\0' && !isspace((unsigned char)*end)) {
		end++;
	}
	if (*end != '\0') {
		*end++ = '\0';
	}
	*text = skip_spaces(end);
	return word;
}

static bool take_number(char **text, uint32_t *value) {
	if (!isdigit((unsigned char)**text)) {
		return false;
	}
	char *end;
	errno = 0;
	uintmax_t number = strtoumax(*text, &end, 10);
	if (errno != 0 || number > UINT32_MAX || (*end != '\0' && !isspace((unsigned char)*end))) {
		return false;
	}
	*text = skip_spaces(end);
	*value = (uint32_t)number;
	return true;
}

static bool evaluate(const char *text, uint32_t *value) {
	bool valid;
	*value = expr(text, &valid);
	if (!valid) {
		printf("Invalid expression: %s\n", text);
	}
	return valid;
}

static int cmd_c(char *args) {
	cpu_exec(UINT32_MAX);
	return 0;
}

static int cmd_q(char *args) {
	return -1;
}

static int cmd_si(char *args) {
	uint32_t count = 1;
	if (*args != '\0' && (!take_number(&args, &count) || count == 0 || *args != '\0')) {
		puts("Usage: si [N]");
		return 0;
	}
	cpu_exec(count);
	return 0;
}

static int cmd_info(char *args) {
	const char *kind = take_word(&args);
	if (*args != '\0' || (strcmp(kind, "r") != 0 && strcmp(kind, "w") != 0)) {
		puts("Usage: info r|w");
		return 0;
	}
	if (strcmp(kind, "r") == 0) {
		display_reg();
		return 0;
	}

	const WP *point = watchpoint_list();
	if (point == NULL) {
		puts("No watchpoints.");
	}
	for (; point != NULL; point = point->next) {
		printf("Watchpoint %u: %s = ", point->id, point->expression);
		if (point->valid) {
			printf("0x%08" PRIx32 "\n", point->value);
		}
		else {
			puts("unavailable");
		}
	}
	return 0;
}

static int cmd_p(char *args) {
	uint32_t value;
	if (evaluate(args, &value)) {
		printf("0x%08" PRIx32 " (%" PRIu32 ")\n", value, value);
	}
	return 0;
}

static int cmd_x(char *args) {
	uint32_t count, address;
	if (!take_number(&args, &count) || count == 0 || *args == '\0') {
		puts("Usage: x N EXPR");
		return 0;
	}
	if (!evaluate(args, &address)) {
		return 0;
	}
	if (!mem_range_valid(address, 4ull * count)) {
		puts("Memory range is outside physical memory.");
		return 0;
	}

	for (uint32_t i = 0; i < count; i++, address += 4) {
		printf("0x%08" PRIx32 ": 0x%08" PRIx32 "\n", address, mem_read(address, 4));
	}
	return 0;
}

static int cmd_w(char *args) {
	const WP *point;
	switch (watchpoint_add(args, &point)) {
		case WATCHPOINT_OK:
			printf("Watchpoint %u set: %s = 0x%08" PRIx32 "\n",
				point->id, point->expression, point->value);
			break;
		case WATCHPOINT_INVALID_EXPRESSION:
			printf("Invalid expression: %s\n", args);
			break;
		case WATCHPOINT_FULL:
			puts("Watchpoint pool is full.");
			break;
		case WATCHPOINT_NO_MEMORY:
			puts("Cannot allocate watchpoint expression.");
			break;
	}
	return 0;
}

static int cmd_d(char *args) {
	uint32_t id;
	if (!take_number(&args, &id) || *args != '\0') {
		puts("Usage: d N");
	}
	else if (watchpoint_remove(id)) {
		printf("Watchpoint %" PRIu32 " deleted.\n", id);
	}
	else {
		printf("No watchpoint %" PRIu32 ".\n", id);
	}
	return 0;
}

static int cmd_help(char *args);

static const struct {
	const char *name;
	const char *usage;
	const char *description;
	int (*handler)(char *);
} commands[] = {
	{"help", "help [COMMAND]", "Show command help", cmd_help},
	{"c", "c", "Continue program execution", cmd_c},
	{"q", "q", "Exit TEMU", cmd_q},
	{"si", "si [N]", "Execute N instructions, defaulting to one", cmd_si},
	{"info", "info r|w", "Show registers or watchpoints", cmd_info},
	{"p", "p EXPR", "Evaluate an expression", cmd_p},
	{"x", "x N EXPR", "Read N consecutive words", cmd_x},
	{"w", "w EXPR", "Set a watchpoint", cmd_w},
	{"d", "d N", "Delete watchpoint N", cmd_d},
};

#define NR_COMMANDS (sizeof(commands) / sizeof(commands[0]))

static int cmd_help(char *args) {
	const char *name = take_word(&args);
	if (*args != '\0') {
		puts("Usage: help [COMMAND]");
		return 0;
	}

	for (size_t i = 0; i < NR_COMMANDS; i++) {
		if (*name == '\0' || strcmp(name, commands[i].name) == 0) {
			printf("%s - %s\n", commands[i].usage, commands[i].description);
			if (*name != '\0') {
				return 0;
			}
		}
	}
	if (*name != '\0') {
		printf("Unknown command '%s'\n", name);
	}
	return 0;
}

static int run_command(char *text) {
	const char *name = take_word(&text);
	for (size_t i = 0; i < NR_COMMANDS; i++) {
		if (strcmp(name, commands[i].name) == 0) {
			return commands[i].handler(text);
		}
	}
	printf("Unknown command '%s'\n", name);
	return 0;
}

void ui_mainloop(void) {
	char *line;
	while ((line = readline("(temu) ")) != NULL) {
		char *text = skip_spaces(line);
		int status = 0;
		if (*text != '\0') {
			add_history(text);
			status = run_command(text);
		}
		free(line);
		if (status < 0) {
			break;
		}
	}
	clear_history();
}
