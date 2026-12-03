#include "helper.h"

static void decode_i20_type(void) {
	op_src2->type = OP_TYPE_IMM;
	op_src2->imm = (instr >> 5) & 0xfffff;
	op_src2->val = op_src2->imm << 12;

	op_dest->type = OP_TYPE_REG;
	op_dest->reg = instr & 0x1f;
}

make_helper(lu12i_w) {
	decode_i20_type();
	reg_write(pc, op_dest->reg, op_src2->val);
	print_asm("lu12i.w\t%s,\t0x%05x", REG_NAME(op_dest->reg), op_src2->imm);
}

make_helper(pcaddu12i) {
	decode_i20_type();
	reg_write(pc, op_dest->reg, pc + op_src2->val);
	print_asm("pcaddu12i\t%s,\t0x%05x", REG_NAME(op_dest->reg), op_src2->imm);
}
