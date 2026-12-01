#include "helper.h"
#include "all-instr.h"

typedef void (*instruction_handler)(uint32_t);

Operands ops_decoded;
uint32_t instr;

static const instruction_handler register_opcodes[128] = {
	[0x20] = add_w,
	[0x2a] = or,
	[0x2b] = xor,
};

static const instruction_handler immediate_opcodes[16] = {
	[0x0a] = addi_w,
	[0x0d] = andi,
	[0x0e] = ori,
};

static const instruction_handler memory_opcodes[16] = {
	[0x00] = ld_b,
	[0x02] = ld_w,
	[0x04] = st_b,
	[0x06] = st_w,
};

static instruction_handler decode(uint32_t word) {
	switch (word >> 26) {
		case 0x00: {
			unsigned int opcode = (word >> 22) & 0xf;
			if (opcode == 0) {
				return register_opcodes[(word >> 15) & 0x7f];
			}
			return immediate_opcodes[opcode];
		}
		case 0x05:
			return (word >> 25) == 0x0a ? lu12i_w : NULL;
		case 0x07:
			return (word >> 25) == 0x0e ? pcaddu12i : NULL;
		case 0x0a:
			return memory_opcodes[(word >> 22) & 0xf];
		case 0x16:
			return beq;
		case 0x17:
			return bne;
		case 0x20:
			return word == 0x80000000u ? temu_trap : NULL;
		default:
			return NULL;
	}
}

make_helper(exec) {
	instr = instr_fetch(pc, 4);
	instruction_handler handler = decode(instr);

	cpu.pc = pc + 4;
	if (handler == NULL) {
		inv(pc);
		return;
	}
	handler(pc);
}
