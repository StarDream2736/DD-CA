#ifndef __REG_H__
#define __REG_H__

#include "common.h"

typedef struct {
     union {
	union {
		uint32_t _32;
		uint16_t _16;
		uint8_t _8;
	} gpr[32];

	/* Do NOT change the order of the GPRs' definitions. */
	struct {
		uint32_t zero, ra, tp, sp, a0, a1, a2, a3;
		uint32_t a4, a5, a6, a7, t0, t1, t2, t3;
		uint32_t t4, t5, t6, t7, t8, x, fp, s0;
		uint32_t s1, s2, s3, s4, s5, s6, s7, s8; };
     	};
	uint32_t pc;

} CPU_state;

extern CPU_state cpu;

static inline uint32_t reg_read(unsigned int index) {
	assert(index < 32);
	return index == 0 ? 0 : cpu.gpr[index]._32;
}

void reg_write(uint32_t pc, unsigned int index, uint32_t value);
bool reg_lookup(const char *name, size_t length, uint32_t *value);
void display_reg(void);
extern const char *const regfile[32];

#endif
