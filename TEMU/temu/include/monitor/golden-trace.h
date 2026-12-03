#ifndef GOLDEN_TRACE_H
#define GOLDEN_TRACE_H

#include "common.h"

void golden_trace_reset(void);
void golden_trace_write(uint32_t pc, unsigned int index, uint32_t value);
void golden_trace_close(void);

#endif
