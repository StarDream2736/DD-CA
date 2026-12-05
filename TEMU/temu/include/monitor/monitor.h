#ifndef __MONITOR_H__
#define __MONITOR_H__

#include "common.h"

#define ENTRY_START 0x80000000u
#define DATA_START 0x80010000u
#define SEGMENT_SIZE 0x10000u

enum { STOP, RUNNING, END };
extern int temu_state;
extern uint64_t instructions_executed;

void init_monitor(int argc, char *argv[]);
void restart(void);
size_t program_text_size(void);
void close_monitor(void);
void cpu_exec(uint32_t n);
void ui_mainloop(void);

#endif
