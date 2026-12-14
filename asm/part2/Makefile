CC ?= cc
AR ?= ar
OBJDUMP ?= objdump
BUILD ?= build
CFLAGS ?= -O2 -g
ARCH_FLAGS ?= -march=x86-64 -masm=intel
WARN = -std=c11 -Wall -Wextra -Wpedantic
ASFLAGS ?= -g
SEED ?= 9
RV_CC ?= riscv64-linux-gnu-gcc
RV_AR ?= riscv64-linux-gnu-ar
RV_OBJDUMP ?= riscv64-linux-gnu-objdump
RV_RUN ?= qemu-riscv64
LIB_OBJECTS = $(addprefix $(BUILD)/,core.o inline.o ref.o)
TEST_OBJECTS = $(addprefix $(BUILD)/,test.o abi.o)
.PHONY: all test check-isa sanitize valgrind rv-test clean

all: $(BUILD)/liblab.a $(BUILD)/liblab.so

$(BUILD):
	mkdir -p $@

$(BUILD)/test.o: abi.h

$(BUILD)/%.o: %.c lab.h common.h layout.h rng.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(ARCH_FLAGS) $(WARN) -fPIC -c $< -o $@

$(BUILD)/core.o: core.S layout.h asm_platform.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(ASFLAGS) $(ARCH_FLAGS) -fPIC -c $< -o $@

$(BUILD)/abi.o: abi.S abi_x86.inc abi_rv.inc asm_platform.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(ASFLAGS) $(ARCH_FLAGS) -c $< -o $@

$(BUILD)/liblab.a: $(LIB_OBJECTS)
	$(AR) rcs $@ $^

$(BUILD)/liblab.so: $(LIB_OBJECTS)
	$(CC) $(LDFLAGS) -shared -Wl,-z,noexecstack,-soname,liblab.so -o $@ $^

$(BUILD)/test-static: $(TEST_OBJECTS) $(BUILD)/liblab.a
	$(CC) $(LDFLAGS) -o $@ $^

$(BUILD)/test-shared: $(TEST_OBJECTS) $(BUILD)/liblab.so
	$(CC) $(LDFLAGS) -o $@ $(TEST_OBJECTS) -L$(BUILD) -llab -Wl,-rpath,'$$ORIGIN'

check-isa: $(BUILD)/core.o $(BUILD)/abi.o
	$(OBJDUMP) -d -M intel $^ > $(BUILD)/asm.lst
	python3 check_isa.py $(BUILD)/asm.lst

test: $(BUILD)/test-static $(BUILD)/test-shared check-isa
	./$(BUILD)/test-static $(SEED)
	./$(BUILD)/test-shared $(SEED)

sanitize:
	$(MAKE) BUILD=$(BUILD)-san CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined' test

valgrind: $(BUILD)/test-static
	valgrind --error-exitcode=1 --leak-check=full --track-origins=yes ./$(BUILD)/test-static $(SEED)

rv-test:
	$(MAKE) BUILD=$(BUILD)-rv CC=$(RV_CC) AR=$(RV_AR) ARCH_FLAGS='-march=rv64gc -mabi=lp64d' LDFLAGS=-static $(BUILD)-rv/test-static
	$(RV_RUN) ./$(BUILD)-rv/test-static $(SEED)
	$(RV_OBJDUMP) -dr $(BUILD)-rv/core.o > $(BUILD)-rv/core.lst
	$(RV_OBJDUMP) -r $(BUILD)-rv/core.o > $(BUILD)-rv/relocations.txt

clean:
	$(RM) -r $(BUILD) $(BUILD)-san $(BUILD)-rv
