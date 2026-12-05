include loongarch_sc/src/Makefile.testcase

.PHONY: all run web clean clean-temu
.DELETE_ON_ERROR:

INCLUDE_DIR ?= ./temu/include
SRC_DIR ?= ./temu/src
BUILD_DIR ?= ../artifacts/temu/bin
TESTCASE_BUILD_DIR ?= ../artifacts/temu/programs/$(USER_PROGRAM)
DEBUG ?= false
WEB_PORT ?= 8765
WEB_OPEN ?= 1

CC := gcc
CFLAGS := -I$(INCLUDE_DIR) -I$(INCLUDE_DIR)/cpu -I$(INCLUDE_DIR)/memory -I$(INCLUDE_DIR)/monitor -Wall -Werror
LDLIBS := -lreadline

ifeq ($(DEBUG),true)
CFLAGS += -g
endif

SRCS := $(wildcard $(SRC_DIR)/*.c $(SRC_DIR)/*/*.c)
HEADERS := $(wildcard $(INCLUDE_DIR)/*.h $(INCLUDE_DIR)/*/*.h)
TEMU_TARGET := $(BUILD_DIR)/temu

all: $(TEMU_TARGET)

$(TEMU_TARGET): $(SRCS) $(HEADERS) Makefile
	@mkdir -p "$(@D)"
	$(CC) $(CFLAGS) $(LDFLAGS) -o "$@" $(SRCS) $(LDLIBS)

run: $(TEMU_TARGET)
	@cd "$(TESTCASE_BUILD_DIR)" && "$(abspath $(TEMU_TARGET))" "$(USER_PROGRAM)"

web: $(TEMU_TARGET)
	python3 gui/web.py --temu "$(abspath $(TEMU_TARGET))" --port "$(WEB_PORT)" $(if $(filter 1,$(WEB_OPEN)),--open)

clean-temu:
	rm -f "$(TEMU_TARGET)"

clean: clean-temu
	$(MAKE) -C loongarch_sc TESTCASE_BUILD_DIR="$(abspath $(TESTCASE_BUILD_DIR))" clean
