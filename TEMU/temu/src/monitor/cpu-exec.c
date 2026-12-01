#include "monitor.h"
#include "helper.h"

#define MAX_INSTR_TO_PRINT 10

int temu_state = STOP;
char assembly[80];

void exec(uint32_t);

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
#ifdef DEBUG
		strcat(asm_buf, assembly);
		Log_write("%s\n", asm_buf);
		if (requested < MAX_INSTR_TO_PRINT) {
			puts(asm_buf);
		}
#endif
	}

	if (temu_state == RUNNING) {
		temu_state = STOP;
	}
}
