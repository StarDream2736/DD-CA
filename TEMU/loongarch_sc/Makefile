include src/Makefile.testcase

.PHONY: all clean
.DELETE_ON_ERROR:

CROSS_COMPILE ?= loongarch32r-linux-gnusf-
TESTCASE_SRC_DIR ?= src
TESTCASE_BUILD_DIR ?= ../../artifacts/temu/programs/$(USER_PROGRAM)
DEBUG ?= false

CC := $(CROSS_COMPILE)gcc
LD := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
CFLAGS := -nostdinc -nostdlib -fno-builtin -mabi=ilp32s -Iinclude

ifeq ($(DEBUG),true)
CFLAGS += -g
endif

PROGRAM := $(TESTCASE_BUILD_DIR)/$(USER_PROGRAM)
INST_BIN := $(TESTCASE_BUILD_DIR)/inst.bin
DATA_BIN := $(TESTCASE_BUILD_DIR)/data.bin
INST_COE := $(PROGRAM)_inst.coe
DATA_COE := $(PROGRAM)_data.coe
CONVERTER := $(TESTCASE_BUILD_DIR)/convert

all: $(PROGRAM).asm $(INST_BIN) $(DATA_BIN) $(INST_COE) $(DATA_COE)

$(TESTCASE_BUILD_DIR):
	mkdir -p "$@"

$(PROGRAM).o: $(TESTCASE_SRC_DIR)/$(USER_PROGRAM).S $(wildcard include/*.h) Makefile | $(TESTCASE_BUILD_DIR)
	$(CC) $(CFLAGS) -c "$<" -o "$@"

$(PROGRAM): $(PROGRAM).o default.ld
	$(LD) -T default.ld "$<" -o "$@"

$(PROGRAM).asm: $(PROGRAM)
	$(OBJDUMP) -alD "$<" > "$@"

$(INST_BIN): $(PROGRAM)
	$(OBJCOPY) -O binary -j .text "$<" "$@"

$(DATA_BIN): $(PROGRAM)
	$(OBJCOPY) -O binary -j .data "$<" "$@"

$(CONVERTER): convert.c Makefile | $(TESTCASE_BUILD_DIR)
	gcc -Wall -Werror "$<" -o "$@"

$(INST_COE) $(DATA_COE) &: $(INST_BIN) $(DATA_BIN) $(CONVERTER)
	"$(CONVERTER)" "$(INST_BIN)" "$(INST_COE)" "$(DATA_BIN)" "$(DATA_COE)"

clean:
	rm -f "$(PROGRAM)" "$(PROGRAM).o" "$(PROGRAM).asm" "$(INST_BIN)" "$(DATA_BIN)" "$(INST_COE)" "$(DATA_COE)" "$(CONVERTER)" "$(TESTCASE_BUILD_DIR)/log.txt" "$(TESTCASE_BUILD_DIR)/golden_trace.txt"
