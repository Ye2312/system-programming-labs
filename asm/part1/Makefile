SHELL := /bin/sh
BUILD ?= build
GCC ?= gcc
CLANG ?= clang
LD_X86 ?= ld
OBJDUMP ?= objdump
GDB ?= gdb
RVCC ?= riscv64-linux-gnu-gcc
RVQEMU ?= qemu-riscv64
RUN ?=
SEED ?= 9
CHECK_SEED ?= $(SEED)
TARGET_CFLAGS := -O2 -march=x86-64 -mgeneral-regs-only -ffreestanding -fno-stack-protector -fno-pie -fno-asynchronous-unwind-tables
ASFLAGS_X86 := -g -march=x86-64 -fno-pie
LD_FLAGS := -m elf_x86_64 -static -no-pie -z noexecstack -e _start
RVFLAGS := -g -nostdlib -static -no-pie -march=rv64i -mabi=lp64 -mno-relax -Wl,--no-relax,-e,_start,-z,noexecstack
REF_OBJS := $(BUILD)/gcc.o $(BUILD)/clang.o

.PHONY: all test check metrics clean rv-test versions
all: $(BUILD)/lab1 $(BUILD)/lab1-print $(BUILD)/self-$(SEED)

$(BUILD):
	mkdir -p $@

$(BUILD)/x86.o: x86.S state.inc | $(BUILD)
	$(GCC) $(ASFLAGS_X86) -c $< -o $@

$(BUILD)/lab1: $(BUILD)/x86.o
	$(LD_X86) $(LD_FLAGS) -o $@ $<

$(BUILD)/print.o: x86.S state.inc | $(BUILD)
	$(GCC) $(ASFLAGS_X86) -DPRINT_RESULT -c $< -o $@

$(BUILD)/lab1-print: $(BUILD)/print.o
	$(LD_X86) $(LD_FLAGS) -o $@ $<

$(BUILD)/self-%.o: x86.S state.inc | $(BUILD)
	$(GCC) $(ASFLAGS_X86) -DSELFTEST -DSEED=$* -c $< -o $@

$(BUILD)/self-%: $(BUILD)/self-%.o
	$(LD_X86) $(LD_FLAGS) -o $@ $<

test: all $(BUILD)/self-$(SEED).o
	$(OBJDUMP) -d -M intel $(BUILD)/x86.o $(BUILD)/print.o $(BUILD)/self-$(SEED).o > $(BUILD)/isa.lst
	python3 ../part2/check_isa.py --no-simd $(BUILD)/isa.lst
	$(RUN) $(BUILD)/lab1
	$(RUN) $(BUILD)/self-$(SEED)
	LC_ALL=C python3 check_print.py $(BUILD)/lab1-print $(RUN)
	@echo "65 536 слов и 256 байтов прошли самопроверку"

check: $(BUILD)/lab1
	DEBUGINFOD_URLS= LAB1_ACTION=check CHECK_SEED=$(CHECK_SEED) $(GDB) -q -nx -batch $< -x debug.py > $(BUILD)/check.log 2>&1 || { cat $(BUILD)/check.log; exit 1; }
	@grep -E '^make check:' $(BUILD)/check.log

$(BUILD)/gcc.o: reference.c | $(BUILD)
	$(GCC) $(TARGET_CFLAGS) -DNAME=ref_gcc -c $< -o $@

$(BUILD)/clang.o: reference.c | $(BUILD)
	$(CLANG) $(TARGET_CFLAGS) -DNAME=ref_clang -c $< -o $@

$(BUILD)/for-metrics: $(BUILD)/x86.o $(REF_OBJS)
	$(LD_X86) $(LD_FLAGS) -o $@ $^

metrics: $(BUILD)/for-metrics
	$(GCC) --version | head -1
	$(CLANG) --version | head -1
	$(OBJDUMP) -d -M intel $(BUILD)/x86.o > $(BUILD)/x86.lst
	$(OBJDUMP) -d -M intel $(BUILD)/gcc.o > $(BUILD)/gcc.lst
	$(OBJDUMP) -d -M intel $(BUILD)/clang.o > $(BUILD)/clang.lst
	$(CLANG) $(TARGET_CFLAGS) -fno-unroll-loops -DNAME=ref_clang -c reference.c -o $(BUILD)/clang-loop.o
	$(OBJDUMP) -d -M intel $(BUILD)/clang-loop.o > $(BUILD)/clang-loop.lst
	DEBUGINFOD_URLS= LAB1_ACTION=metrics $(GDB) -q -nx -batch $< -x debug.py > $(BUILD)/metrics.log 2>&1 || { cat $(BUILD)/metrics.log; exit 1; }
	@grep -E '^(symbol |solve_base |solve_mod |ref_gcc |ref_clang )' $(BUILD)/metrics.log

$(BUILD)/rv-lab1: rv64.S state.inc | $(BUILD)
	$(RVCC) $(RVFLAGS) $< -o $@

$(BUILD)/rv-self-%: rv64.S state.inc | $(BUILD)
	$(RVCC) $(RVFLAGS) -DSELFTEST -DSEED=$* $< -o $@

rv-test: $(BUILD)/rv-lab1 $(BUILD)/rv-self-$(SEED)
	$(RVQEMU) $(BUILD)/rv-lab1
	$(RVQEMU) $(BUILD)/rv-self-$(SEED)
	@echo "RV64I: 65 536 слов и 256 байтов прошли самопроверку"

versions:
	$(GCC) --version | head -1
	$(CLANG) --version | head -1
	$(LD_X86) --version | head -1
	$(GDB) --version | head -1
	as --version | head -1

clean:
	$(RM) -r $(BUILD)
