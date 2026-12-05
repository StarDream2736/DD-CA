#include "temu.h"
#include "monitor.h"
#include "watchpoint.h"
#include "golden-trace.h"
#include <stdlib.h>

static const char *exec_file;
static size_t text_size;

void init_ddr3(void);

FILE *log_fp = NULL;

static void init_log() {
	log_fp = fopen("log.txt", "w");
	Assert(log_fp, "Can not open 'log.txt'");
}

static void welcome() {
	printf("Welcome to TEMU!\nThe executable is %s.\nFor help, type \"help\"\n",
			exec_file);
}

void init_monitor(int argc, char *argv[]) {
	exec_file = argc > 1 ? argv[1] : "inst.bin";
	init_log();
	init_wp_pool();
	welcome();
}

void close_monitor(void) {
	golden_trace_close();
	init_wp_pool();
	if (log_fp != NULL) {
		fclose(log_fp);
		log_fp = NULL;
	}
}

static size_t load_image(const char *path, uint32_t address, bool allow_empty) {
	FILE *fp = fopen(path, "rb");
	if (fp == NULL) {
		perror(path);
		exit(EXIT_FAILURE);
	}

	uint8_t *segment = hw_mem + physical_address(address);
	size_t size = fread(segment, 1, SEGMENT_SIZE, fp);
	int extra = fgetc(fp);
	int read_error = ferror(fp);
	fclose(fp);
	if (read_error) {
		fprintf(stderr, "Cannot read '%s'\n", path);
		exit(EXIT_FAILURE);
	}
	if (extra != EOF) {
		fprintf(stderr, "Image '%s' exceeds %u bytes\n", path, (unsigned)SEGMENT_SIZE);
		exit(EXIT_FAILURE);
	}
	if (!allow_empty && size == 0) {
		fprintf(stderr, "Image '%s' is empty\n", path);
		exit(EXIT_FAILURE);
	}
	memset(segment + size, 0, SEGMENT_SIZE - size);
	return size;
}

void restart(void) {
	text_size = load_image("inst.bin", ENTRY_START, false);
	load_image("data.bin", DATA_START, true);
	cpu = (CPU_state){.pc = ENTRY_START};
	temu_state = STOP;
	instructions_executed = 0;
	init_ddr3();
	golden_trace_reset();
	watchpoints_refresh();
}

size_t program_text_size(void) {
	return text_size;
}
