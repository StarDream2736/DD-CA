#include "reg.h"
#include "golden-trace.h"
#include <inttypes.h>

CPU_state cpu;

const char *const regfile[32] = {
	"$zero", "$ra", "$tp", "$sp", "$a0", "$a1", "$a2", "$a3",
	"$a4", "$a5", "$a6", "$a7", "$t0", "$t1", "$t2", "$t3",
	"$t4", "$t5", "$t6", "$t7", "$t8", "$x", "$fp", "$s0",
	"$s1", "$s2", "$s3", "$s4", "$s5", "$s6", "$s7", "$s8",
};

void reg_write(uint32_t pc, unsigned int index, uint32_t value) {
	assert(index < 32);
	if (index != 0) {
		cpu.gpr[index]._32 = value;
		golden_trace_write(pc, index, value);
	}
}

bool reg_lookup(const char *name, size_t length, uint32_t *value) {
	if (length == 2 && memcmp(name, "pc", 2) == 0) {
		*value = cpu.pc;
		return true;
	}

	for (unsigned int i = 0; i < 32; i++) {
		const char *alias = regfile[i] + 1;
		if (strlen(alias) == length && memcmp(name, alias, length) == 0) {
			*value = reg_read(i);
			return true;
		}
	}

	if (length > 0 && name[0] == 'r') {
		name++;
		length--;
	}
	if (length == 0 || length > 2) {
		return false;
	}
	unsigned int index = 0;
	for (size_t i = 0; i < length; i++) {
		if (name[i] < '0' || name[i] > '9') {
			return false;
		}
		index = index * 10 + (name[i] - '0');
	}
	if (index >= 32) {
		return false;
	}
	*value = reg_read(index);
	return true;
}

void display_reg(void) {
	for (unsigned int i = 0; i < 32; i++) {
		uint32_t value = reg_read(i);
		printf("%s\t0x%08" PRIx32 "\t%" PRIu32 "\n", regfile[i], value, value);
	}
	printf("$pc\t0x%08" PRIx32 "\t%" PRIu32 "\n", cpu.pc, cpu.pc);
}
