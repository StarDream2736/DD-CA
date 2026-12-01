#include "helper.h"

static void decode_3r_type(void) {
	op_src1->type = OP_TYPE_REG;
	op_src1->reg = (instr >> 5) & 0x1f;
	op_src1->val = reg_read(op_src1->reg);

	op_src2->type = OP_TYPE_REG;
	op_src2->reg = (instr >> 10) & 0x1f;
	op_src2->val = reg_read(op_src2->reg);

	op_dest->type = OP_TYPE_REG;
	op_dest->reg = instr & 0x1f;
}

static void print_3r(const char *mnemonic) {
	print_asm("%s\t%s,\t%s,\t%s", mnemonic, REG_NAME(op_dest->reg),
		REG_NAME(op_src1->reg), REG_NAME(op_src2->reg));
}

make_helper(add_w) {
	decode_3r_type();
	reg_write(op_dest->reg, op_src1->val + op_src2->val);
	print_3r("add.w");
}

make_helper(or) {
	decode_3r_type();
	reg_write(op_dest->reg, op_src1->val | op_src2->val);
	print_3r("or");
}

make_helper(xor) {
	decode_3r_type();
	reg_write(op_dest->reg, op_src1->val ^ op_src2->val);
	print_3r("xor");
}
