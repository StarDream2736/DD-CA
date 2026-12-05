#include "helper.h"
#include "all-instr.h"

enum instruction_format { REGISTERS, SIGNED12, UNSIGNED12, UPPER20, SHIFT5, BRANCH16, NO_OPERANDS };

typedef struct {
	void (*execute)(uint32_t pc);
	const char *name;
	enum instruction_format format;
} Instruction;

Operands ops_decoded;
uint32_t instr;

static const Instruction opcodes_17[256] = {
	[0x20] = {add_w, "add.w", REGISTERS},
	[0x24] = {slt, "slt", REGISTERS},
	[0x25] = {sltu, "sltu", REGISTERS},
	[0x2a] = {or, "or", REGISTERS},
	[0x2b] = {xor, "xor", REGISTERS},
	[0x2e] = {sll_w, "sll.w", REGISTERS},
	[0x2f] = {srl_w, "srl.w", REGISTERS},
	[0x30] = {sra_w, "sra.w", REGISTERS},
	[0x91] = {srai_w, "srai.w", SHIFT5},
};

static const Instruction immediate_opcodes[16] = {
	[0x08] = {slti, "slti", SIGNED12},
	[0x09] = {sltui, "sltui", SIGNED12},
	[0x0a] = {addi_w, "addi.w", SIGNED12},
	[0x0d] = {andi, "andi", UNSIGNED12},
	[0x0e] = {ori, "ori", UNSIGNED12},
};

static const Instruction memory_opcodes[16] = {
	[0x00] = {ld_b, "ld.b", SIGNED12},
	[0x02] = {ld_w, "ld.w", SIGNED12},
	[0x04] = {st_b, "st.b", SIGNED12},
	[0x06] = {st_w, "st.w", SIGNED12},
};

static const Instruction branch_opcodes[] = {
	{beq, "beq", BRANCH16}, {bne, "bne", BRANCH16},
	{blt, "blt", BRANCH16}, {bge, "bge", BRANCH16},
	{bltu, "bltu", BRANCH16}, {bgeu, "bgeu", BRANCH16},
};

static const Instruction load_upper = {lu12i_w, "lu12i.w", UPPER20};
static const Instruction add_pc_upper = {pcaddu12i, "pcaddu12i", UPPER20};
static const Instruction trap = {temu_trap, "temu_trap", NO_OPERANDS};

static const Instruction *decode(uint32_t word) {
	unsigned int major = word >> 26;
	switch (major) {
		case 0x00: {
			unsigned int opcode = (word >> 22) & 0xf;
			return opcode <= 1 ? &opcodes_17[word >> 15] : &immediate_opcodes[opcode];
		}
		case 0x05:
			return (word >> 25) == 0x0a ? &load_upper : NULL;
		case 0x07:
			return (word >> 25) == 0x0e ? &add_pc_upper : NULL;
		case 0x0a:
			return &memory_opcodes[(word >> 22) & 0xf];
		case 0x16:
		case 0x17:
		case 0x18:
		case 0x19:
		case 0x1a:
		case 0x1b:
			return &branch_opcodes[major - 0x16];
		case 0x20:
			return word == 0x80000000u ? &trap : NULL;
		default:
			return NULL;
	}
}

static void format_instruction(const Instruction *instruction, uint32_t word, uint32_t pc,
		char *buffer, size_t size) {
	if (instruction == NULL || instruction->execute == NULL) {
		snprintf(buffer, size, ".word\t0x%08x", word);
		return;
	}

	const char *name = instruction->name;
	const char *rd = REG_NAME(word & 0x1f);
	const char *rj = REG_NAME((word >> 5) & 0x1f);
	unsigned int rk = (word >> 10) & 0x1f;
	uint32_t immediate = (word >> 10) & 0xfff;
	switch (instruction->format) {
		case REGISTERS:
			snprintf(buffer, size, "%s\t%s,\t%s,\t%s", name, rd, rj, REG_NAME(rk));
			break;
		case SIGNED12:
			snprintf(buffer, size, "%s\t%s,\t%s,\t%d", name, rd, rj, sign_extend(immediate, 12));
			break;
		case UNSIGNED12:
			snprintf(buffer, size, "%s\t%s,\t%s,\t0x%03x", name, rd, rj, immediate);
			break;
		case UPPER20:
			snprintf(buffer, size, "%s\t%s,\t0x%05x", name, rd, (word >> 5) & 0xfffff);
			break;
		case SHIFT5:
			snprintf(buffer, size, "%s\t%s,\t%s,\t%u", name, rd, rj, rk);
			break;
		case BRANCH16: {
			uint32_t target = pc + (uint32_t)(sign_extend((word >> 10) & 0xffff, 16) * 4);
			snprintf(buffer, size, "%s\t%s,\t%s,\t0x%08x", name, rj, rd, target);
			break;
		}
		case NO_OPERANDS:
			snprintf(buffer, size, "%s", name);
			break;
	}
}

void disassemble(uint32_t word, uint32_t pc, char *buffer, size_t size) {
	format_instruction(decode(word), word, pc, buffer, size);
}

make_helper(exec) {
	instr = instr_fetch(pc, 4);
	const Instruction *instruction = decode(instr);
	cpu.pc = pc + 4;
	if (instruction == NULL || instruction->execute == NULL) {
		inv(pc);
		return;
	}
	format_instruction(instruction, instr, pc, assembly, sizeof(assembly));
	instruction->execute(pc);
}
