#include "helper.h"
#include <stdlib.h>

static void decode_i12_type(void) {
	op_src1->type = OP_TYPE_REG;
	op_src1->reg = (instr >> 5) & 0x1f;
	op_src1->val = reg_read(op_src1->reg);

	op_src2->type = OP_TYPE_IMM;
	op_src2->imm = (instr >> 10) & 0xfff;
	op_src2->val = op_src2->imm;

	op_dest->type = OP_TYPE_REG;
	op_dest->reg = instr & 0x1f;
}

static void compare_immediate(uint32_t pc, const char *mnemonic, bool is_signed) {
	decode_i12_type();
	int32_t immediate = sign_extend(op_src2->imm, 12);
	uint32_t left = op_src1->val;
	uint32_t right = (uint32_t)immediate;
	bool result = is_signed ? signed_less_than(left, right) : left < right;
	reg_write(pc, op_dest->reg, result);
	print_asm("%s\t%s,\t%s,\t%d", mnemonic, REG_NAME(op_dest->reg),
		REG_NAME(op_src1->reg), immediate);
}

make_helper(slti) {
	compare_immediate(pc, "slti", true);
}

make_helper(sltui) {
	compare_immediate(pc, "sltui", false);
}

make_helper(addi_w) {
	decode_i12_type();
	int32_t immediate = sign_extend(op_src2->imm, 12);
	reg_write(pc, op_dest->reg, op_src1->val + (uint32_t)immediate);
	print_asm("addi.w\t%s,\t%s,\t%d", REG_NAME(op_dest->reg),
		REG_NAME(op_src1->reg), immediate);
}

make_helper(andi) {
	decode_i12_type();
	reg_write(pc, op_dest->reg, op_src1->val & op_src2->val);
	print_asm("andi\t%s,\t%s,\t0x%03x", REG_NAME(op_dest->reg),
		REG_NAME(op_src1->reg), op_src2->imm);
}

make_helper(ori) {
	decode_i12_type();
	reg_write(pc, op_dest->reg, op_src1->val | op_src2->val);
	print_asm("ori\t%s,\t%s,\t0x%03x", REG_NAME(op_dest->reg),
		REG_NAME(op_src1->reg), op_src2->imm);
}

static void access_memory(uint32_t pc, const char *mnemonic, size_t width, bool store) {
	decode_i12_type();
	int32_t offset = sign_extend(op_src2->imm, 12);
	uint32_t address = op_src1->val + (uint32_t)offset;
	unsigned int data_reg = op_dest->reg;

	if ((address & (width - 1)) != 0) {
		fprintf(stderr, "Unaligned %s at address 0x%08x\n", mnemonic, address);
		exit(EXIT_FAILURE);
	}

	if (store) {
		mem_write(address, width, reg_read(data_reg));
	}
	else {
		uint32_t value = mem_read(address, width);
		if (width == 1) {
			value = (uint32_t)sign_extend(value, 8);
		}
		reg_write(pc, data_reg, value);
	}
	print_asm("%s\t%s,\t%s,\t%d", mnemonic, REG_NAME(data_reg),
		REG_NAME(op_src1->reg), offset);
}

make_helper(ld_b) {
	access_memory(pc, "ld.b", 1, false);
}

make_helper(ld_w) {
	access_memory(pc, "ld.w", 4, false);
}

make_helper(st_b) {
	access_memory(pc, "st.b", 1, true);
}

make_helper(st_w) {
	access_memory(pc, "st.w", 4, true);
}
