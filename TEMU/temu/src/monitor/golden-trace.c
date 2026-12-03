#include "golden-trace.h"
#include <inttypes.h>
#include <stdlib.h>

#define TRACE_PATH "golden_trace.txt"

static FILE *trace_file;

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
}

void golden_trace_write(uint32_t pc, unsigned int index, uint32_t value) {
	if (trace_file != NULL &&
	    (fprintf(trace_file, "%08" PRIx32 " %02x %08" PRIx32 "\n", pc, index, value) < 0 ||
	     fflush(trace_file) != 0)) {
		trace_error();
	}
}
