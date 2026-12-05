#include "web-worker.h"
#include "monitor.h"
#include "helper.h"
#include "expr.h"
#include "watchpoint.h"
#include "golden-trace.h"
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <unistd.h>

#define PROGRAM_ROWS 10
#define MEMORY_ROWS 5

static uint32_t memory_address = DATA_START;

static void json_string(FILE *out, const char *text) {
	fputc('"', out);
	for (const unsigned char *ch = (const unsigned char *)text; *ch != '\0'; ch++) {
		if (*ch == '"' || *ch == '\\') {
			fprintf(out, "\\%c", *ch);
		}
		else if (*ch < 0x20) {
			fprintf(out, "\\u%04x", (unsigned int)*ch);
		}
		else {
			fputc(*ch, out);
		}
	}
	fputc('"', out);
}

static void send_error(FILE *out, const char *message) {
	fputs("{\"error\":", out);
	json_string(out, message);
	fputs("}\n", out);
}

static const char *program_status(void) {
	if (temu_state == END) {
		return "ended";
	}
	for (const WP *point = watchpoint_list(); point != NULL; point = point->next) {
		if (point->triggered) {
			return "watchpoint";
		}
	}
	return "ready";
}

static void write_program(FILE *out) {
	size_t words = program_text_size() / 4;
	size_t center = physical_address(cpu.pc) / 4;
	size_t first = center > 3 ? center - 3 : 0;
	if (first + PROGRAM_ROWS > words) {
		first = words > PROGRAM_ROWS ? words - PROGRAM_ROWS : 0;
	}
	for (size_t i = first; i < words && i < first + PROGRAM_ROWS; i++) {
		uint32_t address = ENTRY_START + (uint32_t)(i * 4);
		uint32_t word = mem_read(address, 4);
		char decoded[ASSEMBLY_SIZE];
		disassemble(word, address, decoded, sizeof(decoded));
		fprintf(out, "%s[%" PRIu32 ",%" PRIu32 ",", i == first ? "" : ",", address, word);
		json_string(out, decoded);
		fputc(']', out);
	}
}

static void write_watchpoints(FILE *out) {
	for (const WP *point = watchpoint_list(); point != NULL; point = point->next) {
		fprintf(out, "{\"id\":%u,\"expression\":", point->id);
		json_string(out, point->expression);
		fputs(",\"value\":", out);
		if (point->valid) {
			fprintf(out, "%" PRIu32, point->value);
		}
		else {
			fputs("null", out);
		}
		fprintf(out, ",\"triggered\":%s}%s", point->triggered ? "true" : "false",
			point->next == NULL ? "" : ",");
	}
}

static void write_snapshot(FILE *out) {
	fprintf(out, "{\"status\":\"%s\",\"pc\":%" PRIu32 ",\"steps\":%" PRIu64 ",\"registers\":[",
		program_status(), cpu.pc, instructions_executed);
	for (unsigned int i = 0; i < 32; i++) {
		fprintf(out, "%s%" PRIu32, i == 0 ? "" : ",", reg_read(i));
	}

	fputs("],\"program\":[", out);
	write_program(out);
	fprintf(out, "],\"memoryAddress\":%" PRIu32 ",\"memory\":[", memory_address);
	for (unsigned int i = 0; i < MEMORY_ROWS && mem_range_valid(memory_address, 4ull * (i + 1)); i++) {
		uint32_t address = memory_address + 4 * i;
		fprintf(out, "%s[%" PRIu32 ",%" PRIu32 "]", i == 0 ? "" : ",", address, mem_read(address, 4));
	}

	fputs("],\"watchpoints\":[", out);
	write_watchpoints(out);
	fprintf(out, "],\"traceCount\":%" PRIu64 ",\"trace\":[", golden_trace_count());
	GoldenTraceEntry entries[GOLDEN_TRACE_TAIL];
	size_t length = golden_trace_tail(entries);
	for (size_t i = 0; i < length; i++) {
		fprintf(out, "%s[%" PRIu32 ",%u,%" PRIu32 "]", i == 0 ? "" : ",",
			entries[i].pc, entries[i].index, entries[i].value);
	}
	fputs("]}\n", out);
}

static bool number_argument(const char *text, uint32_t *value) {
	if (*text < '0' || *text > '9') {
		return false;
	}
	char *end;
	errno = 0;
	uintmax_t number = strtoumax(text, &end, 10);
	if (errno != 0 || *end != '\0' || number > UINT32_MAX) {
		return false;
	}
	*value = (uint32_t)number;
	return true;
}

static void run_command(FILE *out, char *line) {
	char *argument = strchr(line, ' ');
	if (argument == NULL) {
		argument = line + strlen(line);
	}
	else {
		*argument++ = '\0';
	}

	uint32_t number;
	bool valid;
	if (strcmp(line, "state") == 0) {
		write_snapshot(out);
	}
	else if (strcmp(line, "execute") == 0 && number_argument(argument, &number) && number > 0 && number <= 256) {
		cpu_exec(number);
		write_snapshot(out);
	}
	else if (strcmp(line, "reset") == 0) {
		restart();
		memory_address = DATA_START;
		write_snapshot(out);
	}
	else if (strcmp(line, "expression") == 0 || strcmp(line, "memory") == 0) {
		number = expr(argument, &valid);
		if (!valid) {
			send_error(out, "Invalid expression.");
		}
		else if (strcmp(line, "expression") == 0) {
			fprintf(out, "{\"value\":%" PRIu32 "}\n", number);
		}
		else if (mem_range_valid(number, 4)) {
			memory_address = number;
			write_snapshot(out);
		}
		else {
			send_error(out, "Memory address is outside physical memory.");
		}
	}
	else if (strcmp(line, "watch") == 0) {
		const WP *point;
		switch (watchpoint_add(argument, &point)) {
			case WATCHPOINT_OK:
				write_snapshot(out);
				break;
			case WATCHPOINT_INVALID_EXPRESSION:
				send_error(out, "Invalid expression.");
				break;
			case WATCHPOINT_FULL:
				send_error(out, "Watchpoint pool is full.");
				break;
			case WATCHPOINT_NO_MEMORY:
				send_error(out, "Cannot allocate watchpoint expression.");
				break;
		}
	}
	else if (strcmp(line, "delete") == 0 && number_argument(argument, &number)) {
		if (watchpoint_remove(number)) {
			write_snapshot(out);
		}
		else {
			send_error(out, "Watchpoint does not exist.");
		}
	}
	else {
		send_error(out, "Invalid worker command.");
	}
}

int web_worker(void) {
	int protocol_fd = dup(STDOUT_FILENO);
	if (protocol_fd < 0) {
		return EXIT_FAILURE;
	}
	FILE *protocol = fdopen(protocol_fd, "w");
	if (protocol == NULL) {
		close(protocol_fd);
		return EXIT_FAILURE;
	}
	if (dup2(STDERR_FILENO, STDOUT_FILENO) < 0) {
		fclose(protocol);
		return EXIT_FAILURE;
	}
	setvbuf(stdout, NULL, _IONBF, 0);
	init_monitor(0, NULL);
	restart();

	char *line = NULL;
	size_t capacity = 0;
	ssize_t length;
	while ((length = getline(&line, &capacity, stdin)) > 0) {
		if (line[length - 1] == '\n') {
			line[length - 1] = '\0';
		}
		run_command(protocol, line);
		if (fflush(protocol) != 0) {
			break;
		}
	}
	free(line);
	close_monitor();
	fclose(protocol);
	return EXIT_SUCCESS;
}
