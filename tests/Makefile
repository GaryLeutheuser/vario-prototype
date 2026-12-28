# Host-side unit tests, built with the native gcc and Unity.
# Run `make test` from the repo root (or `make` in this folder).
#
# Adding tests:
#   - Each tests/test_<name>.c is found automatically and becomes its own
#     executable. Write `void test_<something>(void)` functions in it, starting
#     at the beginning of a line; gen_runner.sh generates main() from them, so
#     there is nothing to register by hand.
#   - setUp() and tearDown() are optional: define them in the test file only
#     if you need them.
#   - List the code under test and any fakes it needs in test_<name>_SRCS
#     below, as paths relative to the repo root.

MAKEFLAGS += --no-builtin-rules

TESTS_DIR := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
ROOT := $(patsubst %/,%,$(dir $(TESTS_DIR)))
BUILD_DIR := $(ROOT)/build/tests

CC := gcc

# Sources linked into each test, besides the test file itself and Unity.
test_ms5611_SRCS := Src/drivers/ms5611.c \
                    tests/fakes/fake_i2c.c \
                    tests/fakes/fake_board.c \
                    tests/fakes/fake_uart.c
test_wait_SRCS := Src/hal/wait.c tests/fakes/fake_board.c

# tests/support comes first so its host stand-ins (e.g. stm32f407xx.h) are
# found instead of the real device headers.
# Src is on the path for drivers' internal headers (e.g.
# drivers/ms5611_internal.h), which only their own .c and tests include.
INCLUDES := -I$(TESTS_DIR)/support -I$(TESTS_DIR)/fakes -I$(ROOT)/Inc \
            -I$(ROOT)/Src -I$(ROOT)/third_party/unity

# Sanitizers catch out-of-bounds accesses and undefined behaviour (e.g. signed
# overflow) while the tests run.
# UNITY_USE_FLUSH_STDOUT flushes after each test, so results printed before a
# sanitizer abort aren't lost in the stdout buffer.
BASE_FLAGS := -std=gnu11 -g -O0 -MMD -MP -fsanitize=address,undefined \
              -fno-omit-frame-pointer -fno-sanitize-recover=undefined \
              -DUNITY_USE_FLUSH_STDOUT
# Same warning set as the firmware, so code under test gets the same scrutiny.
STRICT_WARNINGS := -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow \
                   -Wimplicit-fallthrough -Wundef -Wdouble-promotion \
                   -Wno-unused-parameter
CFLAGS := $(BASE_FLAGS) $(STRICT_WARNINGS) $(INCLUDES)
LDFLAGS := -fsanitize=address,undefined

UNITY_OBJ := $(BUILD_DIR)/obj/third_party/unity/unity.o
# Unity is upstream code: build it without the strict warning set.
$(UNITY_OBJ): CFLAGS := $(BASE_FLAGS) $(INCLUDES)

# Objects for test_<name>_SRCS. A function, so the link rule below can call it
# without a literal % or : in its prerequisite list.
extra_objs = $(addprefix $(BUILD_DIR)/obj/,$(patsubst %.c,%.o,$($(1)_SRCS)))

TEST_FILES := $(wildcard $(TESTS_DIR)/test_*.c)
TEST_NAMES := $(basename $(notdir $(TEST_FILES)))
TEST_BINS := $(TEST_NAMES:%=$(BUILD_DIR)/bin/%)

.DEFAULT_GOAL := test

# Build every test, run them all, and fail if any of them failed.
.PHONY: test
test: $(TEST_BINS)
	@status=0; \
	for t in $(TEST_BINS); do \
	  echo "== $$(basename $$t)"; \
	  $$t || status=1; \
	done; \
	exit $$status

# Build every test without running it (used by the VS Code debug config).
.PHONY: build
build: $(TEST_BINS)

.SECONDEXPANSION:
$(BUILD_DIR)/bin/%: $(BUILD_DIR)/obj/tests/%.o $(BUILD_DIR)/runners/%_runner.o \
                    $(UNITY_OBJ) \
                    $$(call extra_objs,$$*)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) $^ -o $@

# Repo sources (code under test, fakes, tests, Unity), mirrored under obj/.
$(BUILD_DIR)/obj/%.o: $(ROOT)/%.c $(TESTS_DIR)/Makefile
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) $< -o $@

# Generated runners.
$(BUILD_DIR)/runners/%_runner.c: $(TESTS_DIR)/%.c $(TESTS_DIR)/gen_runner.sh
	@mkdir -p $(@D)
	sh $(TESTS_DIR)/gen_runner.sh $< > $@

$(BUILD_DIR)/runners/%_runner.o: $(BUILD_DIR)/runners/%_runner.c $(TESTS_DIR)/Makefile
	$(CC) -c $(CFLAGS) $< -o $@

.PRECIOUS: $(BUILD_DIR)/runners/%_runner.c $(BUILD_DIR)/obj/%.o $(BUILD_DIR)/runners/%_runner.o

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)

-include $(shell find $(BUILD_DIR) -name '*.d' 2>/dev/null)
