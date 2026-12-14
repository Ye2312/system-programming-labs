SHELL = /bin/sh
EXTRAS_OUT = build
CLANG ?= clang
LLD ?= ld.lld
LLD_LINK ?= lld-link
DLLTOOL ?= llvm-dlltool
OBJDUMP ?= llvm-objdump
PYTHON ?= python3
CPP_COMPILER ?= clang++
WINE ?= wine
ARCH_LINUX = --target=x86_64-unknown-linux-gnu
ARCH_WIN = --target=x86_64-pc-windows-msvc
CROSSFLAGS = -ffreestanding -fno-stack-protector -march=x86-64 -masm=intel -O2 -Wall -Wextra -Werror
MIX = $(EXTRAS_OUT)/mixed
FFI = $(EXTRAS_OUT)/ffi

.PHONY: all mixed inspect mixed-linux-test mixed-windows-test ffi r3 r3-clang clean
all: mixed
mixed: $(MIX)/linux-test $(MIX)/windows-test.exe
$(MIX) $(FFI):
	mkdir -p $@
$(MIX)/linux-driver.o: mixed/driver.c | $(MIX)
	$(CLANG) $(ARCH_LINUX) $(CROSSFLAGS) -c $< -o $@
$(MIX)/linux-block.o: mixed/max_block.S | $(MIX)
	$(CLANG) $(ARCH_LINUX) -c $< -o $@
$(MIX)/linux-entry.o: mixed/entry.S | $(MIX)
	$(CLANG) $(ARCH_LINUX) -c $< -o $@
$(MIX)/linux-test: $(MIX)/linux-driver.o $(MIX)/linux-block.o $(MIX)/linux-entry.o
	$(LLD) -m elf_x86_64 -static -e _start -o $@ $^
$(MIX)/win-driver.obj: mixed/driver.c | $(MIX)
	$(CLANG) $(ARCH_WIN) $(CROSSFLAGS) -c $< -o $@
$(MIX)/win-block.obj: mixed/max_block.S | $(MIX)
	$(CLANG) $(ARCH_WIN) -c $< -o $@
$(MIX)/kernel32.lib: mixed/kernel32.def | $(MIX)
	$(DLLTOOL) -m i386:x86-64 -d $< -l $@
$(MIX)/windows-test.exe: $(MIX)/win-driver.obj $(MIX)/win-block.obj $(MIX)/kernel32.lib
	$(LLD_LINK) /entry:entry_windows /subsystem:console /machine:x64 /nodefaultlib /out:$@ $^
inspect: mixed
	$(OBJDUMP) -d --x86-asm-syntax=intel $(MIX)/linux-test > $(MIX)/linux.asm
	$(OBJDUMP) -d --x86-asm-syntax=intel $(MIX)/windows-test.exe > $(MIX)/windows.asm
	$(OBJDUMP) -p $(MIX)/windows-test.exe > $(MIX)/windows-headers.txt
mixed-linux-test: $(MIX)/linux-test
	$<
mixed-windows-test: $(MIX)/windows-test.exe
	$(WINE) $<
ffi: | $(FFI)
	$(MAKE) -C ../part2 BUILD=build all
	$(CPP_COMPILER) -std=c++17 -Wall -Wextra -Werror -I../part2 ffi/caller.cpp -L../part2/build -llab -o $(FFI)/caller
	LD_LIBRARY_PATH=../part2/build $(FFI)/caller
	$(PYTHON) ffi/caller.py ../part2/build/liblab.so
r3:
	$(PYTHON) r3/compare.py --output $(EXTRAS_OUT)/r3
r3-clang:
	$(PYTHON) r3/compare.py --clang-only --output $(EXTRAS_OUT)/r3
clean:
	rm -rf $(EXTRAS_OUT)
