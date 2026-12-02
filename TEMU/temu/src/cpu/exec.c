#include "helper.h"
#include "all-instr.h"

typedef void (*instruction_handler)(uint32_t);

Operands ops_decoded;
uint32_t instr;

static const instruction_handler opcodes_17[256] = {
	[0x20] = add_w,
	[0x24] = slt,
	[0x25] = sltu,
	[0x2a] = or,
	[0x2b] = xor,
	[0x2e] = sll_w,
	[0x2f] = srl_w,
	[0x30] = sra_w,
	[0x91] = srai_w,
};

static const instruction_handler immediate_opcodes[16] = {
	[0x08] = slti,
	[0x09] = sltui,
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
			if (opcode <= 1) {
				return opcodes_17[word >> 15];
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
		case 0x18:
			return blt;
		case 0x19:
			return bge;
		case 0x1a:
			return bltu;
		case 0x1b:
			return bgeu;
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
