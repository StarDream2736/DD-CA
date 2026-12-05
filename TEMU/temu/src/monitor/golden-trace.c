#include "golden-trace.h"
#include <inttypes.h>
#include <stdlib.h>

#define TRACE_PATH "golden_trace.txt"

static FILE *trace_file;
static uint64_t count;
static GoldenTraceEntry recent[GOLDEN_TRACE_TAIL];

static void trace_error(void) {
	perror(TRACE_PATH);
	exit(EXIT_FAILURE);
}

void golden_trace_close(void) {
	if (trace_file != NULL) {
		if (fclose(trace_file) != 0) {
			trace_error();
		}
		trace_file = NULL;
	}
}

void golden_trace_reset(void) {
	golden_trace_close();
	trace_file = fopen(TRACE_PATH, "w");
	if (trace_file == NULL) {
		trace_error();
	}
	count = 0;
}

void golden_trace_write(uint32_t pc, unsigned int index, uint32_t value) {
	if (trace_file == NULL) {
		return;
	}
	if (fprintf(trace_file, "%08" PRIx32 " %02x %08" PRIx32 "\n", pc, index, value) < 0 ||
	    fflush(trace_file) != 0) {
		trace_error();
	}
	recent[count % GOLDEN_TRACE_TAIL] = (GoldenTraceEntry){pc, index, value};
	count++;
}

uint64_t golden_trace_count(void) {
	return count;
}

size_t golden_trace_tail(GoldenTraceEntry entries[GOLDEN_TRACE_TAIL]) {
	size_t length = count < GOLDEN_TRACE_TAIL ? (size_t)count : GOLDEN_TRACE_TAIL;
	for (size_t i = 0; i < length; i++) {
		entries[i] = recent[(count - length + i) % GOLDEN_TRACE_TAIL];
	}
	return length;
}
