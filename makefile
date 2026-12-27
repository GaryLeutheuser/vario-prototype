MAKEFLAGS += --no-builtin-rules

# default build is debug
BUILD ?= debug

BUILD_DIR = build/$(BUILD)
TARGET = $(BUILD_DIR)/VarioPrototype.elf

CC = arm-none-eabi-gcc
SIZE = arm-none-eabi-size

# Where this app's NUSE configuration lives (nuse_config.h, nuse_config.c,
# priority.h - copied from third_party/nuse/nuse/templates/)
NUSE_DIR = third_party/nuse/nuse
NUSE_CONFIG_DIR = nuse_config

CPU_FLAGS = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

# Flags shared by app and NUSE sources
COMMON_FLAGS = -std=gnu11 -ffreestanding -ffunction-sections -fdata-sections -fstack-usage -g3 -MMD -MP \
               -DSTM32F407xx
ifeq ($(BUILD),prod)
  COMMON_FLAGS += -Os
else ifeq ($(BUILD),debug)
  COMMON_FLAGS += -O0 -DDEBUG -DENABLE_PENDSV_TRACE
else
  $(error BUILD must be debug or prod)
endif

# App sources: strict warnings. NUSE headers come in via -isystem so their
# contents (e.g. #if on undefined macros) don't trip -Wundef/-Werror here.
APP_WARNINGS = -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow \
               -Wimplicit-fallthrough -Wundef -Wdouble-promotion -Wno-unused-parameter
CMSIS_INCLUDES = -isystem third_party/cmsis/core -isystem third_party/cmsis/device
APP_INCLUDES = -IInc -I$(NUSE_CONFIG_DIR) $(CMSIS_INCLUDES) -isystem $(NUSE_DIR)

# NUSE sources: upstream code, so no strict warning set.
NUSE_INCLUDES = -I$(NUSE_DIR) -I$(NUSE_CONFIG_DIR) $(CMSIS_INCLUDES)

LINK_FLAGS = -nostdlib -T stm32f407.ld \
             -Wl,--gc-sections,--orphan-handling=warn,-Map=$(BUILD_DIR)/VarioPrototype.map,--print-memory-usage

# Sources
APP_SRCS := $(wildcard Src/*.c) $(wildcard Src/*/*.c)
# Filter out nuse_main.c as it would conflict with the app's main.
# The app's NUSE config is NUSE-style code (function pointers in ADDR tables),
# so it builds with the NUSE flags rather than the strict app set.
NUSE_SRCS := $(filter-out $(NUSE_DIR)/nuse_main.c, $(wildcard $(NUSE_DIR)/*.c)) \
             $(wildcard $(NUSE_CONFIG_DIR)/*.c)
NUSE_ASM_SRCS := $(NUSE_DIR)/port.S

APP_OBJS := $(APP_SRCS:%.c=$(BUILD_DIR)/%.o)
NUSE_OBJS := $(NUSE_SRCS:%.c=$(BUILD_DIR)/%.o) $(NUSE_ASM_SRCS:%.S=$(BUILD_DIR)/%.o)
OBJS := $(APP_OBJS) $(NUSE_OBJS)
DEPS := $(OBJS:.o=.d)

# Per-group flags (target-specific variables)
$(APP_OBJS): CFLAGS = $(COMMON_FLAGS) $(APP_WARNINGS) $(APP_INCLUDES)
$(NUSE_OBJS): CFLAGS = $(COMMON_FLAGS) $(NUSE_INCLUDES)

$(TARGET): $(OBJS) stm32f407.ld makefile
	$(CC) $(CPU_FLAGS) $(LINK_FLAGS) $(filter %.o, $^) -o $@ && $(SIZE) $@

$(BUILD_DIR)/%.o: %.c makefile
	mkdir -p $(@D)
	$(CC) -c $(CFLAGS) $(CPU_FLAGS) $< -o $@

$(BUILD_DIR)/%.o: %.S makefile
	mkdir -p $(@D)
	$(CC) -c $(CFLAGS) $(CPU_FLAGS) $< -o $@

.PHONY: clean
clean:
	rm -rf build/

# Host-side unit tests (see tests/Makefile).
.PHONY: test
test:
	$(MAKE) --no-print-directory -C tests

.PHONY: flash
flash: $(TARGET)
	pyocd flash --target stm32f407vg $<

# Regenerate build/compile_commands.json (clangd, cppcheck) with bear.
.PHONY: compdb
compdb:
	mkdir -p build
	bear --output build/compile_commands.json -- $(MAKE) -B BUILD=$(BUILD)

-include $(DEPS)
