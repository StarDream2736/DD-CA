#include "helper.h"

enum branch_comparison {
	BRANCH_EQUAL,
	BRANCH_SIGNED_LESS_THAN,
	BRANCH_UNSIGNED_LESS_THAN,
};

static void branch(uint32_t pc, enum branch_comparison comparison, bool take_if_true) {
	unsigned int rj = (instr >> 5) & 0x1f;
	unsigned int rd = instr & 0x1f;
	int32_t offset = sign_extend((instr >> 10) & 0xffff, 16) * 4;
	uint32_t target = pc + (uint32_t)offset;

	uint32_t left = reg_read(rj);
	uint32_t right = reg_read(rd);
	bool result = left < right;
	if (comparison == BRANCH_EQUAL) {
		result = left == right;
	}
	else if (comparison == BRANCH_SIGNED_LESS_THAN) {
		result = signed_less_than(left, right);
	}

	if (result == take_if_true) {
		cpu.pc = target;
	}
}

make_helper(beq) {
	branch(pc, BRANCH_EQUAL, true);
}

make_helper(bne) {
	branch(pc, BRANCH_EQUAL, false);
}

make_helper(blt) {
	branch(pc, BRANCH_SIGNED_LESS_THAN, true);
}

make_helper(bge) {
	branch(pc, BRANCH_SIGNED_LESS_THAN, false);
}

make_helper(bltu) {
	branch(pc, BRANCH_UNSIGNED_LESS_THAN, true);
}

make_helper(bgeu) {
	branch(pc, BRANCH_UNSIGNED_LESS_THAN, false);
}
