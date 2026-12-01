#include "memory.h"

uint32_t dram_read(uint32_t, size_t);
void dram_write(uint32_t, size_t, uint32_t);

uint32_t mem_read(uint32_t addr, size_t len) {
	assert(len == 1 || len == 2 || len == 4);
	return dram_read(physical_address(addr), len);
}

void mem_write(uint32_t addr, size_t len, uint32_t data) {
	assert(len == 1 || len == 2 || len == 4);
	dram_write(physical_address(addr), len, data);
}

