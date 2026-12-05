#include "monitor.h"
#include "helper.h"
#include "watchpoint.h"
#include <inttypes.h>

#define MAX_INSTR_TO_PRINT 10

int temu_state = STOP;
uint64_t instructions_executed;
char assembly[ASSEMBLY_SIZE];

#ifdef DEBUG
static char asm_buf[128];

static void print_bin_instr(uint32_t pc) {
	int length = sprintf(asm_buf, "%08x:   ", pc);
	for (int i = 3; i >= 0; i--) {
		length += sprintf(asm_buf + length, "%02x ", instr_fetch(pc + i, 1));
	}
	sprintf(asm_buf + length, "%8s", "");
}
#endif

static void print_watchpoint_value(bool valid, uint32_t value) {
	if (valid) {
		printf("0x%08" PRIx32, value);
	}
	else {
		fputs("unavailable", stdout);
	}
}

static void report_watchpoint(const WP *point, bool previous_valid, uint32_t previous_value) {
	printf("Watchpoint %u triggered at $pc = 0x%08" PRIx32 ": %s\n",
		point->id, cpu.pc, point->expression);
	fputs("  ", stdout);
	print_watchpoint_value(previous_valid, previous_value);
	fputs(" -> ", stdout);
	print_watchpoint_value(point->valid, point->value);
	putchar('\n');
}

void cpu_exec(uint32_t n) {
	if (temu_state == END) {
		printf("Program execution has ended. To restart the program, exit TEMU and run again.\n");
		return;
	}
	temu_state = RUNNING;

#ifdef DEBUG
	uint32_t requested = n;
#endif

	for (; n > 0 && temu_state == RUNNING; n--) {
		uint32_t pc = cpu.pc;
#ifdef DEBUG
		if ((n & 0xffff) == 0) {
			fputc('.', stderr);
		}
		print_bin_instr(pc);
#endif
		exec(pc);
		instructions_executed++;
#ifdef DEBUG
		strcat(asm_buf, assembly);
		Log_write("%s\n", asm_buf);
		if (requested < MAX_INSTR_TO_PRINT) {
			puts(asm_buf);
		}
#endif
		if (watchpoints_check(report_watchpoint) && temu_state == RUNNING) {
			temu_state = STOP;
		}
	}

	if (temu_state == RUNNING) {
		temu_state = STOP;
	}
}
