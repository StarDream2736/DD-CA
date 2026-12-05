#ifndef GOLDEN_TRACE_H
#define GOLDEN_TRACE_H

#include "common.h"

#define GOLDEN_TRACE_TAIL 16

typedef struct {
	uint32_t pc;
	unsigned int index;
	uint32_t value;
} GoldenTraceEntry;

void golden_trace_reset(void);
void golden_trace_write(uint32_t pc, unsigned int index, uint32_t value);
void golden_trace_close(void);
uint64_t golden_trace_count(void);
size_t golden_trace_tail(GoldenTraceEntry entries[GOLDEN_TRACE_TAIL]);

#endif
