#ifndef __HELPER_H__
#define __HELPER_H__

#include "temu.h"
#include "operand.h"

#define REG_NAME(index) regfile[index]

#define make_helper(name) void name(uint32_t pc)

static inline uint32_t instr_fetch(uint32_t addr, size_t len) {
	return mem_read(addr, len);
}

static inline int32_t sign_extend(uint32_t value, unsigned int width) {
	uint32_t sign = 1u << (width - 1);
	return (int32_t)(value ^ sign) - (int32_t)sign;
}

static inline bool signed_less_than(uint32_t left, uint32_t right) {
	return (left ^ 0x80000000u) < (right ^ 0x80000000u);
}

extern uint32_t instr;
extern Operands ops_decoded;
extern char assembly[80];

#define op_src1 (&ops_decoded.src1)
#define op_src2 (&ops_decoded.src2)
#define op_dest (&ops_decoded.dest)

#ifdef DEBUG
#define print_asm(...) Assert(snprintf(assembly, 80, __VA_ARGS__) < 80, "buffer overflow!")
#else
#define print_asm(...)
#endif


#endif
