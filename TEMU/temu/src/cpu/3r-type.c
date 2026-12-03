#include "helper.h"

static void decode_register_operands(void) {
	op_src1->type = OP_TYPE_REG;
	op_src1->reg = (instr >> 5) & 0x1f;
	op_src1->val = reg_read(op_src1->reg);

	op_dest->type = OP_TYPE_REG;
	op_dest->reg = instr & 0x1f;
}

static void decode_3r_type(void) {
	decode_register_operands();
	op_src2->type = OP_TYPE_REG;
	op_src2->reg = (instr >> 10) & 0x1f;
	op_src2->val = reg_read(op_src2->reg);
}

static void print_3r(const char *mnemonic) {
	print_asm("%s\t%s,\t%s,\t%s", mnemonic, REG_NAME(op_dest->reg),
		REG_NAME(op_src1->reg), REG_NAME(op_src2->reg));
}

make_helper(add_w) {
	decode_3r_type();
	reg_write(pc, op_dest->reg, op_src1->val + op_src2->val);
	print_3r("add.w");
}

make_helper(slt) {
	decode_3r_type();
	reg_write(pc, op_dest->reg, signed_less_than(op_src1->val, op_src2->val));
	print_3r("slt");
}

make_helper(sltu) {
	decode_3r_type();
	reg_write(pc, op_dest->reg, op_src1->val < op_src2->val);
	print_3r("sltu");
}

make_helper(or) {
	decode_3r_type();
	reg_write(pc, op_dest->reg, op_src1->val | op_src2->val);
	print_3r("or");
}

make_helper(xor) {
	decode_3r_type();
	reg_write(pc, op_dest->reg, op_src1->val ^ op_src2->val);
	print_3r("xor");
}

static uint32_t arithmetic_shift_right(uint32_t value, unsigned int amount) {
	if ((value & 0x80000000u) != 0) {
		return ~(~value >> amount);
	}
	return value >> amount;
}

make_helper(sll_w) {
	decode_3r_type();
	reg_write(pc, op_dest->reg, op_src1->val << (op_src2->val & 0x1f));
	print_3r("sll.w");
}

make_helper(srl_w) {
	decode_3r_type();
	reg_write(pc, op_dest->reg, op_src1->val >> (op_src2->val & 0x1f));
	print_3r("srl.w");
}

make_helper(sra_w) {
	decode_3r_type();
	reg_write(pc, op_dest->reg, arithmetic_shift_right(op_src1->val, op_src2->val & 0x1f));
	print_3r("sra.w");
}

make_helper(srai_w) {
	decode_register_operands();
	op_src2->type = OP_TYPE_IMM;
	op_src2->imm = (instr >> 10) & 0x1f;
	op_src2->val = op_src2->imm;

	reg_write(pc, op_dest->reg, arithmetic_shift_right(op_src1->val, op_src2->val));
	print_asm("srai.w\t%s,\t%s,\t%u", REG_NAME(op_dest->reg),
		REG_NAME(op_src1->reg), op_src2->imm);
}
