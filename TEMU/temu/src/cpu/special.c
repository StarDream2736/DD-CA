#include "helper.h"
#include "monitor.h"

make_helper(inv) {

	uint32_t temp;
	temp = instr_fetch(pc, 4);

	printf("invalid opcode(pc = 0x%08x): %02x %02x %02x %02x ...\n\n",
			pc, temp >> 24, (temp >> 16) & 0xff, (temp >> 8) & 0xff, temp & 0xff);

	printf("There are two cases which will trigger this unexpected exception:\n\
1. The instruction at pc = 0x%08x is not implemented.\n\
2. Something is implemented incorrectly.\n", pc);
	printf("Find this pc value(0x%08x) in the disassembling result to distinguish which case it is.\n\n", pc);

	assert(0);
}

make_helper(temu_trap) {
	printf("\33[1;31mtemu: HIT GOOD TRAP\33[0m at $pc = 0x%08x\n\n", pc);
	print_asm("temu_trap");
	temu_state = END;
}

