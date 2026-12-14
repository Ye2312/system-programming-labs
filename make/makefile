CC = gcc
SRC ?= src
BIN ?= bin
PROGRAM ?= max9
compile_flags ?= -O2 -g
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic
INPUT ?= random
TYPE ?= signed
LOG ?= 0
ARGS ?=

machine := $(shell $(CC) -dumpmachine)
has_asm := $(and $(filter x86_64%,$(machine)),$(findstring linux,$(machine)))
IMPL ?= $(if $(has_asm),asm,c)

ifeq ($(filter random stdin file,$(INPUT)),)
$(error INPUT must be random, stdin or file)
endif
ifeq ($(filter signed unsigned,$(TYPE)),)
$(error TYPE must be signed or unsigned)
endif
ifeq ($(filter 0 1,$(LOG)),)
$(error LOG must be 0 or 1)
endif
ifeq ($(filter asm c,$(IMPL)),)
$(error IMPL must be asm or c)
endif
ifneq ($(words $(INPUT) $(TYPE) $(LOG) $(IMPL)),4)
$(error Select one value for each option)
endif
ifeq ($(IMPL)$(has_asm),asm)
$(error IMPL=asm requires a Linux x86-64 compiler)
endif
valid_names := $(shell printf '%s\n' '$(subst ','"'"',$(SRC) $(BIN) $(PROGRAM))' | grep -E '^[A-Za-z0-9_./ -]+$$')
ifeq ($(valid_names),)
$(error Unsupported character in SRC, BIN or PROGRAM)
endif
ifneq ($(filter .. -%,$(subst /, ,$(SRC) $(BIN) $(PROGRAM))),)
$(error Parent directories and names starting with a dash are not supported)
endif
ifneq ($(filter . ..,$(PROGRAM)),)
$(error Invalid program name)
endif
ifneq ($(words $(SRC) $(BIN) $(PROGRAM)),3)
$(error SRC, BIN and PROGRAM must each be one nonempty name)
endif
ifneq ($(notdir $(PROGRAM)),$(PROGRAM))
$(error Set the directory with BIN, not PROGRAM)
endif
ifeq ($(abspath $(SRC)),$(abspath $(BIN)))
$(error SRC and BIN must be separate directories)
endif
ifneq ($(filter clean,$(MAKECMDGOALS)),)
ifneq ($(words $(MAKECMDGOALS)),1)
$(error Run make clean separately)
endif
endif

target := $(BIN)/$(PROGRAM)
sources := $(wildcard $(SRC)/*.c)
ifeq ($(IMPL),asm)
sources := $(filter-out $(SRC)/ref.c,$(sources)) $(wildcard $(SRC)/*.S)
endif
objects := $(patsubst $(SRC)/%,$(BIN)/%.o,$(basename $(sources)))
mode := -DINPUT_$(INPUT) -DLOG_ENABLED=$(LOG)
mode += -DSIGNED_MODE=$(if $(filter signed,$(TYPE)),1,0)
mode += -DSOLVER=$(if $(filter asm,$(IMPL)),lab_asm,lab_ref)

.PHONY: all run clean test demo FORCE
.DELETE_ON_ERROR:

all: $(target)

run: $(target)
	$(target) $(ARGS)

$(target): $(objects) $(BIN)/.link
	$(CC) $(compile_flags) $(LDFLAGS) $(objects) $(LDLIBS) -o $@
	@touch "$(BIN)/.built-$(PROGRAM)"

$(BIN):
	mkdir -p "$@"

$(BIN)/main.o: $(BIN)/.mode
$(BIN)/main.o: local_flags := $(mode)

$(BIN)/%.o: $(SRC)/%.c $(BIN)/.compile | $(BIN)
	$(CC) $(CPPFLAGS) $(local_flags) $(CFLAGS) $(compile_flags) -MMD -MP -c $< -o $@

$(BIN)/%.o: $(SRC)/%.S $(BIN)/.compile | $(BIN)
	$(CC) $(CPPFLAGS) $(ASFLAGS) $(compile_flags) -MMD -MP -c $< -o $@

compile_settings := $(CC) $(CPPFLAGS) $(CFLAGS) $(ASFLAGS) $(compile_flags) $(SRC)
link_settings := $(objects) $(LDFLAGS) $(LDLIBS)

ifneq ($(shell cat "$(BIN)/.compile" 2>/dev/null),$(compile_settings))
$(objects) $(target) $(BIN)/.compile: FORCE
endif
ifneq ($(shell cat "$(BIN)/.mode" 2>/dev/null),$(mode))
$(BIN)/main.o $(target) $(BIN)/.mode: FORCE
endif
ifneq ($(shell cat "$(BIN)/.link" 2>/dev/null),$(link_settings))
$(target) $(BIN)/.link: FORCE
endif

$(BIN)/.compile: settings := $(compile_settings)
$(BIN)/.mode: settings := $(mode)
$(BIN)/.link: settings := $(link_settings)
$(BIN)/.compile $(BIN)/.mode $(BIN)/.link: | $(BIN)
	@printf '%s\n' '$(subst ','"'"',$(settings))' > "$@.tmp"
	@mv -f "$@.tmp" "$@"

test demo:
	+python3 check.py $@ "$(MAKE)" "$(CC)"

all_objects := $(patsubst $(SRC)/%,$(BIN)/%.o,$(basename $(wildcard $(SRC)/*.c $(SRC)/*.S)))
stamps := $(BIN)/.compile $(BIN)/.mode $(BIN)/.link
clean:
	@if test -f "$(BIN)/.built-$(PROGRAM)"; then $(RM) "$(target)" "$(BIN)/.built-$(PROGRAM)"; fi
	@if test -f "$(BIN)/.compile"; then $(RM) $(all_objects) $(all_objects:.o=.d) $(stamps) $(addsuffix .tmp,$(stamps)); fi
	@rmdir "$(BIN)" 2>/dev/null || true

-include $(objects:.o=.d)
