.DEFAULT_GOAL := all

TREES := bst avl red_black
MODES := asan ubsan lsan
BUILD := build$(if $(MODE),/$(MODE))

ifeq ($(OS),Windows_NT)
ifeq ($(origin CC),default)
CC := gcc
endif
EXEEXT := .exe
MKDIR_BUILD = if not exist $(subst /,\,$@) mkdir $(subst /,\,$@)
RUN = .\$(subst /,\,$<)
NULL_DEVICE := NUL
else
MKDIR_BUILD = mkdir -p $@
RUN = ./$<
NULL_DEVICE := /dev/null
endif

CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -g
SAN_COMMON := -fno-omit-frame-pointer -fno-sanitize-recover=all
asan_FLAGS := -fsanitize=address $(SAN_COMMON)
ubsan_FLAGS := -fsanitize=undefined $(SAN_COMMON)
lsan_FLAGS := -fsanitize=leak $(SAN_COMMON)
SAN_FLAGS := $($(MODE)_FLAGS)
COMPILE = $(CC) $(CPPFLAGS) -Iinclude $(CFLAGS) $(SAN_FLAGS)
VALGRIND ?= valgrind
VALGRIND_FLAGS ?= --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all --error-exitcode=1
PYTHON ?= python3
BENCH_FLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
BENCHMARK := build/tree_benchmark$(EXEEXT)
BENCHMARK_DEBUG := build/tree_benchmark_debug$(EXEEXT)
LIBRARY := $(addprefix src/,$(addsuffix .c,$(TREES))) $(addprefix include/,$(addsuffix .h,$(TREES)))

DEMOS := $(addprefix $(BUILD)/,$(addsuffix _demo$(EXEEXT),$(TREES)))
DEMO_RUNS := $(addprefix demo-,$(TREES))
TEST_NAMES := $(TREES) height
TEST_RUNS := $(addprefix test-,$(TEST_NAMES))
MEMCHECK_RUNS := $(addprefix memcheck-,$(TEST_NAMES))
PROGRAM_NAMES := $(addsuffix _demo,$(TREES)) $(addprefix test_,$(TEST_NAMES)) \
                 test_bst_sanitize tree_benchmark tree_benchmark_debug
ARTIFACT_NAMES := $(PROGRAM_NAMES) $(addsuffix .exe,$(PROGRAM_NAMES)) avl_test.o red_black_test.o
ARTIFACTS := $(foreach dir,build $(addprefix build/,$(MODES)),$(addprefix $(dir)/,$(ARTIFACT_NAMES)))

.PHONY: all demo test sanitize $(MODES) memcheck clean $(DEMO_RUNS) $(TEST_RUNS) $(MEMCHECK_RUNS)
.PHONY: benchmark benchmark-check benchmark-results benchmark-memcheck

all: $(DEMOS)
demo: $(DEMO_RUNS)
test: $(TEST_RUNS)
sanitize: asan ubsan lsan
memcheck: $(MEMCHECK_RUNS)
benchmark: $(BENCHMARK)

benchmark-check: $(BENCHMARK)
	$(PYTHON) benchmarks/summarize.py --quick $<

benchmark-results: $(BENCHMARK)
	$(PYTHON) benchmarks/summarize.py --run $<

benchmark-memcheck: $(BENCHMARK_DEBUG)
	$(VALGRIND) $(VALGRIND_FLAGS) $< --quick > $(NULL_DEVICE)

$(BENCHMARK): benchmarks/tree_benchmark.c $(LIBRARY) Makefile | build
	$(CC) $(CPPFLAGS) -Iinclude $(BENCH_FLAGS) $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

$(BENCHMARK_DEBUG): benchmarks/tree_benchmark.c $(LIBRARY) Makefile | build
	$(CC) $(CPPFLAGS) -Iinclude $(CFLAGS) $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

asan: export ASAN_OPTIONS = detect_leaks=0
$(MODES):
	$(MAKE) MODE=$@ test

$(DEMO_RUNS): demo-%: $(BUILD)/%_demo$(EXEEXT)
	$(RUN)

$(TEST_RUNS): test-%: $(BUILD)/test_%$(EXEEXT)
	$(RUN)

$(MEMCHECK_RUNS): memcheck-%: build/test_%$(EXEEXT)
	$(VALGRIND) $(VALGRIND_FLAGS) $<

$(BUILD)/%_demo$(EXEEXT): src/%.c examples/%_demo.c include/%.h Makefile | $(BUILD)
	$(COMPILE) $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/test_bst$(EXEEXT): src/bst.c tests/test_bst.c include/bst.h Makefile | $(BUILD)
	$(COMPILE) $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/test_height$(EXEEXT): tests/test_height.c $(LIBRARY) Makefile | $(BUILD)
	$(COMPILE) $(filter %.c,$^) $(LDFLAGS) $(LDLIBS) -o $@

# Compile only the library object with test allocation wrappers.
$(BUILD)/%_test.o: src/%.c include/%.h Makefile | $(BUILD)
	$(COMPILE) -Dmalloc=tree_test_malloc -Dfree=tree_test_free -c $< -o $@

$(BUILD)/test_%$(EXEEXT): tests/test_%.c $(BUILD)/%_test.o include/%.h tests/tree_test_support.h Makefile | $(BUILD)
	$(COMPILE) $(filter %.c %.o,$^) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD):
	$(MKDIR_BUILD)

ifeq ($(OS),Windows_NT)
CLEAN_RUNS := $(addprefix clean/,$(ARTIFACTS))
.PHONY: $(CLEAN_RUNS)
clean: $(CLEAN_RUNS)
$(CLEAN_RUNS): clean/%:
	@if exist "$(subst /,\,$*)" del /f /q "$(subst /,\,$*)"
else
clean:
	$(RM) $(ARTIFACTS)
endif
