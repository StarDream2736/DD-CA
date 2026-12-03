#ifndef __MONITOR_H__
#define __MONITOR_H__

#include "common.h"

enum { STOP, RUNNING, END };
extern int temu_state;

void init_monitor(int argc, char *argv[]);
void restart(void);
void close_monitor(void);
void cpu_exec(uint32_t n);
void ui_mainloop(void);

#endif
