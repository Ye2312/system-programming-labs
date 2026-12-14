CC = gcc
CLANG ?= clang
RV_CC ?= riscv64-linux-gnu-gcc
RV_RUN ?= qemu-riscv64
CFLAGS ?= -O2 -g
BASE = -std=c11 -Wall -Wextra -Wpedantic -march=x86-64 -masm=intel -Ipart2
FREE = -ffreestanding -fno-builtin -fno-stack-protector -fno-pie
CLI = cli/driver.c
PART2_SRC = part2/core.S part2/ref.c part2/inline.c
PART2_HDR = $(filter-out part2/abi.h,$(wildcard part2/*.h))
CLI_HDR = cli/platform.h
CLI_PRODUCTS = build/lab9-static build/lab9-shared build/lab9-nolibc
SEED ?= 9

.PHONY: all test check clean evidence bench fuzz fuzz-mutations extras rv-test valgrind sanitize part1 part2
all: part1 part2 $(CLI_PRODUCTS)
part1:
	$(MAKE) -C part1 BUILD=build all SEED=$(SEED)
part2: part2/build/liblab.a part2/build/liblab.so
part2/build/liblab.a part2/build/liblab.so &: $(PART2_SRC) $(PART2_HDR) part2/Makefile
	$(MAKE) -C part2 BUILD=build all
build:
	mkdir -p $@
build/lab9-static: $(CLI) cli/host.c $(CLI_HDR) $(PART2_HDR) part2/build/liblab.a | build
	$(CC) $(BASE) $(CFLAGS) $(LDFLAGS) $(CLI) cli/host.c part2/build/liblab.a -o $@
build/lab9-shared: $(CLI) cli/host.c $(CLI_HDR) $(PART2_HDR) part2/build/liblab.so | build
	$(CC) $(BASE) $(CFLAGS) $(LDFLAGS) $(CLI) cli/host.c -Lpart2/build -llab -Wl,-rpath,'$$ORIGIN/../part2/build' -o $@
build/lab9-nolibc: $(CLI) cli/start.S cli/nolibc.c $(CLI_HDR) $(PART2_SRC) $(PART2_HDR) | build
	$(CC) $(BASE) $(CFLAGS) $(FREE) -nostdlib -static -no-pie -Wl,-z,noexecstack $(CLI) cli/start.S cli/nolibc.c $(PART2_SRC) -o $@
build/check-cli: cli/check.c | build
	$(CC) $(BASE) $(CFLAGS) $< -o $@
test: all build/check-cli
	$(MAKE) -C part1 BUILD=build test SEED=$(SEED)
	$(MAKE) -C part2 BUILD=build test SEED=$(SEED)
	./build/check-cli $(SEED) $(CLI_PRODUCTS)
check:
	$(MAKE) -C part1 BUILD=build check CHECK_SEED=$(SEED)
sanitize: | build
	$(MAKE) -C part2 BUILD=build sanitize SEED=$(SEED)
	$(CC) $(BASE) -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer $(CLI) cli/host.c $(PART2_SRC) -o build/lab9-sanitize
	$(CC) $(BASE) -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer cli/check.c -o build/check-cli-sanitize
	./build/check-cli-sanitize $(SEED) build/lab9-sanitize
valgrind:
	$(MAKE) -C part2 BUILD=build valgrind SEED=$(SEED)
evidence:
	sh experiments/evidence.sh
bench:
	sh experiments/bench.sh
build/lab9-fuzz: experiments/fuzz.c part2/ref.c part2/core.S $(PART2_HDR) | build
	$(CLANG) $(BASE) -O1 -g -fsanitize=fuzzer,address,undefined experiments/fuzz.c part2/ref.c part2/core.S -o $@
fuzz: build/lab9-fuzz
	mkdir -p build/fuzz-corpus
	./build/lab9-fuzz build/fuzz-corpus -seed=$(SEED) -max_total_time=600 -max_len=128 -print_final_stats=1 > build/fuzz.log 2>&1
	tail -8 build/fuzz.log
build/lab9-mutations: experiments/fuzz.c experiments/mutate.c part2/ref.c part2/core.S $(PART2_HDR) | build
	$(CC) $(BASE) $(CFLAGS) experiments/fuzz.c experiments/mutate.c part2/ref.c part2/core.S -o $@
fuzz-mutations: build/lab9-mutations
	./build/lab9-mutations 600
extras:
	$(MAKE) -C extras mixed inspect mixed-linux-test ffi
build/lab9-rv: $(CLI) cli/host.c $(CLI_HDR) $(PART2_SRC) $(PART2_HDR) | build
	$(RV_CC) -std=c11 -Wall -Wextra -Wpedantic -march=rv64gc -mabi=lp64d -Ipart2 -static $(CFLAGS) $(CLI) cli/host.c $(PART2_SRC) -o $@
rv-test: build/lab9-rv build/check-cli
	$(MAKE) -C part1 BUILD=build RVCC=$(RV_CC) RVQEMU=$(RV_RUN) rv-test SEED=$(SEED)
	$(MAKE) -C part2 BUILD=build rv-test SEED=$(SEED) RV_CC=$(RV_CC) RV_RUN=$(RV_RUN)
	LAB_RUNNER=$(RV_RUN) ./build/check-cli $(SEED) build/lab9-rv
clean:
	$(MAKE) -C part1 BUILD=build clean
	$(MAKE) -C part2 BUILD=build clean
	$(MAKE) -C extras clean
	$(RM) -r build
