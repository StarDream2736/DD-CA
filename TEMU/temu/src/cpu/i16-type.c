#include "helper.h"

static void branch_on_equality(uint32_t pc, bool equal, const char *mnemonic) {
	unsigned int rj = (instr >> 5) & 0x1f;
	unsigned int rd = instr & 0x1f;
	int32_t offset = sign_extend((instr >> 10) & 0xffff, 16) * 4;
	uint32_t target = pc + (uint32_t)offset;

	if ((reg_read(rj) == reg_read(rd)) == equal) {
		cpu.pc = target;
	}
	print_asm("%s\t%s,\t%s,\t0x%08x", mnemonic, REG_NAME(rj), REG_NAME(rd), target);
}

make_helper(beq) {
	branch_on_equality(pc, true, "beq");
}

make_helper(bne) {
	branch_on_equality(pc, false, "bne");
}
