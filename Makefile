BASENAME  = sr
# bash for pipefail (the C pipeline), wherever it is
SHELL     := $(shell command -v bash)
.SHELLFLAGS := -o pipefail -c
VERSION  := us

VERSIONS  := us eu
ifeq ($(filter $(VERSION),$(VERSIONS)),)
$(error Unknown VERSION '$(VERSION)'; expected one of $(VERSIONS))
endif

# asm/ and assets/ hold one version at a time; leftovers from another
# VERSION would link in silently and only show as a sha1 mismatch.
ifneq ($(filter-out clean distclean setup selftest,$(or $(MAKECMDGOALS),all)),)
TREE_VERSION := $(shell cat .version 2>/dev/null)
ifneq ($(TREE_VERSION),)
ifneq ($(TREE_VERSION),$(VERSION))
$(error tree holds $(TREE_VERSION) output; run 'make clean' first)
endif
endif
endif

DISC_NAME_us := Steel Reign (USA)
DISC_NAME_eu := Steel Reign (Europe)
EXE_us       := SCUS_949.02
EXE_eu       := SCES_010.23
DISC_NAME    := $(DISC_NAME_$(VERSION))
EXE          := $(EXE_$(VERSION))

# SHIFT=1: the same objects linked with SHIFT_PAD bytes of zeros at the
# start of .rdata, .text and .data (tools/ld_shift.py), into build/<v>-shift/;
# not sha1-checked.  Proves nothing depends on where things are.
SHIFT     ?= 0
SHIFT_PAD ?= 0x10
OBJ_DIR   = build/$(VERSION)
BUILD_DIR = build/$(VERSION)$(if $(filter-out 0,$(SHIFT)),-shift)
TOOLS_DIR = tools
VENV      = .env
PYTHON    = $(VENV)/bin/python3

CROSS     = mips-linux-gnu-
AS        = $(CROSS)as
LD        = $(CROSS)ld

# The PlayStation's R3000A: MIPS I, little-endian, no $gp-relative data
# but what the asm says (-G0), and the GTE's instructions as macros.
ASFLAGS   = -EL -march=r3000 -mtune=r3000 -mabi=32 -no-pad-sections -G0 -I include

# The compiler, for the game's own code (docs/DECOMPILING.md, "The
# compiler"): Psy-Q's GCC 2.7.2 (cc1psx) at -O2 -G8, its output through
# maspsx in place of Psy-Q's assembler, ASPSX 2.56, then GNU as.  cc1 takes
# preprocessed C.  --use-comm-section keeps a tentative definition (`int
# x;`) a common, as ccpsx did: the asm or the C object that places it
# defines it (docs/DECOMPILING.md, "Data"); --macro-inc lets the
# INCLUDE_ASM functions' .s use splat's macros.
VERSION_DEFINE := -DVERSION_$(shell echo $(VERSION) | tr a-z A-Z)=1
CPP          = cpp -P -undef -nostdinc
CPPFLAGS     = -I include -I src $(VERSION_DEFINE)
CC1          = $(TOOLS_DIR)/gcc/2.7.2/cc1
CFLAGS       = -quiet -G8
OPT_FLAGS    = -O2
MASPSX       = $(PYTHON) $(TOOLS_DIR)/maspsx/maspsx.py
MASPSX_FLAGS = --aspsx-version=2.56 --expand-div -G8 --use-comm-section --macro-inc

CONFIG    = $(BASENAME).$(VERSION).yaml
LD_SCRIPT = $(BASENAME).$(VERSION).ld
ELF       = $(BUILD_DIR)/$(BASENAME).$(VERSION).elf
ifneq ($(SHIFT),0)
LINK_LD   = $(BUILD_DIR)/$(BASENAME).$(VERSION).ld
EXE_FLAGS = --fit
else
LINK_LD   = $(LD_SCRIPT)
EXE_FLAGS =
endif
EXE_OUT   = $(BUILD_DIR)/$(EXE)
TRACK1    = $(BUILD_DIR)/$(BASENAME).$(VERSION).01.bin
CUE       = $(BUILD_DIR)/$(BASENAME).$(VERSION).cue

# splat writes the linker script; every object it names is built below.
LD_OBJS  := $(shell grep -o 'build/[^ ()]*\.o' $(LD_SCRIPT) 2>/dev/null)
O_FILES  := $(LD_OBJS)
C_OBJS   := $(sort $(filter %.c.o,$(O_FILES)))

# sector framing in C (tools/cdsector.py falls back to Python)
CDSECTOR_LIB = build/tools/libcdsector.so

.PHONY: all setup check extract exe disc clean distclean selftest layout-check find-abs gpu-check \
	shift-check shift-build symbols progress nonmatching-check port-equiv-check \
	gte-check gte-oracle-check

all: disc

setup:
	git submodule update --init --recursive
	test -d $(VENV) || python3 -m venv $(VENV)
	$(VENV)/bin/pip install -q -r requirements.txt
	$(TOOLS_DIR)/get_gcc.sh
	$(TOOLS_DIR)/get_psyq_sigs.sh
	$(MAKE) $(CDSECTOR_LIB)

# The disc images come from the zips in this directory (Redump's names);
# every track is sha1-checked against sr.<v>.sha1.
check: .disc.$(VERSION).ok

.disc.$(VERSION).ok: $(BASENAME).$(VERSION).sha1
	@test -f "disc/$(VERSION)/$(DISC_NAME).cue" || { \
		test -f "$(DISC_NAME).zip" || { echo "need '$(DISC_NAME).zip' (or its tracks in disc/$(VERSION)/)"; exit 1; }; \
		mkdir -p disc/$(VERSION) && unzip -q -o "$(DISC_NAME).zip" -d disc/$(VERSION); }
	cd disc/$(VERSION) && sha1sum -c --quiet ../../$<
	@touch $@

stamp:
	@echo $(VERSION) > .version

# The data track becomes assets/disc/ (checked to rebuild), its config is
# generated from the executable, and splat splits the executable into asm/.
extract: check stamp $(CDSECTOR_LIB)
	$(PYTHON) $(TOOLS_DIR)/disc.py extract $(VERSION)
	$(PYTHON) $(TOOLS_DIR)/layout.py $(VERSION)
	$(PYTHON) -m splat split $(CONFIG) 2>&1 | grep -vE '%\||it/s\]' | grep -v "^File split suggestions" || true
	$(PYTHON) $(TOOLS_DIR)/postsplit.py $(VERSION)

# addresses in the image left without a relocation (should be 0)
find-abs: $(ELF)
	$(PYTHON) $(TOOLS_DIR)/find_abs.py $(VERSION) $(ELF)

# Psy-Q's library names (symbol_addrs.<v>.txt, below its marker) and
# objects (lib_objects.<v>.txt), from the signatures (docs/LIBRARIES.md);
# needs <v>'s executable in assets/.  Then extract again for splat to use them.
symbols:
	$(TOOLS_DIR)/get_psyq_sigs.sh
	$(PYTHON) $(TOOLS_DIR)/gen_symbols.py $(VERSION)

# sr.<v>.yaml and objects.<v>.txt are what the tools write (objects.py reads
# both versions' executables; without one it says so and checks nothing)
layout-check:
	$(PYTHON) $(TOOLS_DIR)/layout.py --check $(VERSION)
	$(PYTHON) $(TOOLS_DIR)/objects.py --check
	$(PYTHON) $(TOOLS_DIR)/vermap.py --check
	$(PYTHON) $(TOOLS_DIR)/structs.py --check

# how much of the game's text and data is C (docs/DECOMPILING.md)
progress: $(ELF)
	$(PYTHON) $(TOOLS_DIR)/progress.py $(VERSION) -v

# the near misses (#ifdef NON_MATCHING) differ in no more words than their
# comments record
nonmatching-check: $(ELF)
	$(PYTHON) $(TOOLS_DIR)/nonmatching.py --check $(VERSION)

# The executable: assembled, linked, made a PS-X EXE, sha1-checked
# against the original (sr.<v>.yaml's sha1).
exe: $(EXE_OUT)

$(OBJ_DIR)/%.s.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

# C (src/<object>.c, docs/DECOMPILING.md): cpp, cc1, maspsx, as.  The
# functions not yet C are INCLUDE_ASM'd from asm/nonmatchings/; as --MD
# lists them, cpp -MMD the headers.  GCC puts read-only data in .rdata,
# which maspsx calls .rodata, as splat's linker script does.
$(OBJ_DIR)/src/%.c.o: src/%.c
	@mkdir -p $(dir $@)
	$(CPP) $(CPPFLAGS) -MMD -MP -MT $@ -MF $(@:.o=.d) $< \
		| $(CC1) $(CFLAGS) $(OPT_FLAGS) -o - \
		| $(MASPSX) $(MASPSX_FLAGS) \
		| $(AS) $(ASFLAGS) --MD $(@:.o=.asd) -o $@
	@sed -i -e 's/ stdin\b//' $(@:.o=.asd)
	@tr ' \\' '\n\n' < $(@:.o=.asd) | grep -v ':$$' | grep . | sed 's/$$/:/' >> $(@:.o=.asd)

-include $(C_OBJS:.o=.d) $(C_OBJS:.o=.asd)

### Per-file flags (paths under src/, the same in every version), e.g.
#   $(OBJ_DIR)/src/12345.c.o: OPT_FLAGS = -O1
#   $(OBJ_DIR)/src/12345.c.o: MASPSX_FLAGS += --aspsx-version=2.79
# so far every object is -O2 with the flags above.

$(BUILD_DIR)/$(BASENAME).$(VERSION).ld: $(LD_SCRIPT) $(TOOLS_DIR)/ld_shift.py
	@mkdir -p $(dir $@)
	$(PYTHON) $(TOOLS_DIR)/ld_shift.py $< $@ $(SHIFT_PAD)

# Before the link: every C object's data is where data_split.txt places it
# (nothing else in a section it isn't placed in), and what the C defines is
# taken out of splat's undefined_syms_auto (an assignment there would win
# over the C's definition, and stay where it is in a shifted build).
UNDEF_SYMS = $(OBJ_DIR)/undefined_syms.$(VERSION).txt

$(UNDEF_SYMS): $(C_OBJS) undefined_syms_auto.$(VERSION).txt data_split.txt $(TOOLS_DIR)/data_split.py
	$(PYTHON) $(TOOLS_DIR)/data_split.py $(VERSION) --prelink $@ $(C_OBJS)

$(ELF): $(O_FILES) $(LINK_LD) $(UNDEF_SYMS) undefined_funcs_auto.$(VERSION).txt
	$(LD) -EL -T $(UNDEF_SYMS) -T undefined_funcs_auto.$(VERSION).txt \
		-T $(LINK_LD) -Map $(BUILD_DIR)/$(BASENAME).$(VERSION).map --no-check-sections --emit-relocs -o $@

$(EXE_OUT): $(ELF) $(TOOLS_DIR)/psxexe.py $(CONFIG)
	$(PYTHON) $(TOOLS_DIR)/psxexe.py $(VERSION) $< $@ $(EXE_FLAGS)
ifeq ($(SHIFT),0)
	@echo "$$(grep '^sha1:' $(CONFIG) | cut -d' ' -f2)  $@" | sha1sum -c --quiet && echo "$@: OK"
endif

# The disc: the data track rebuilt from assets/disc/ with the built
# executable in it, the audio tracks as they are, and a cue sheet naming
# them; every track sha1-checked (build/<v>/sr.<v>.cue is the image).
disc: $(CUE)

$(TRACK1): $(EXE_OUT) $(TOOLS_DIR)/disc.py $(TOOLS_DIR)/cdsector.py assets/disc/layout.yaml
	$(PYTHON) $(TOOLS_DIR)/disc.py build $(VERSION) $@ $(EXE)=$(EXE_OUT)

$(CUE): $(TRACK1) $(BASENAME).$(VERSION).sha1
	$(PYTHON) $(TOOLS_DIR)/disc.py image $(VERSION) $(BUILD_DIR) $(if $(filter-out 0,$(SHIFT)),--no-check)

$(CDSECTOR_LIB): $(TOOLS_DIR)/src/cdsector.c
	@mkdir -p $(dir $@)
	$(CC) -O2 -shared -fPIC -o $@ $<

# The shifted build run against the original, headless, in PCSX-ReARMed
# (libretro's, built by tools/get_psx_core.sh, pinned), driven by
# tools/src/psx_run.c with tools/inputs/mission1.<v>.txt on controller 1:
# every frame's picture and sound, VRAM, SPU RAM and main RAM (through the
# two link maps) compared (tools/shift_check.py, docs/LAYOUT.md).  The
# core's HLE BIOS boots the disc; $$PSX_BIOS names a real one to use instead.
PSX_CORE   = build/tools/pcsx_rearmed/pcsx_rearmed_libretro.so
PSX_RUN    = build/tools/psx_run

shift-check: shift-build $(PSX_RUN)
	$(PYTHON) $(TOOLS_DIR)/shift_check.py $(VERSION) $(SHIFT_CHECK_FLAGS)

shift-build:
	$(MAKE) VERSION=$(VERSION) SHIFT=0
	$(MAKE) VERSION=$(VERSION) SHIFT=1

$(PSX_CORE): $(TOOLS_DIR)/get_psx_core.sh $(TOOLS_DIR)/pcsx_gpulog.patch $(TOOLS_DIR)/pcsx_pchook.patch
	$(TOOLS_DIR)/get_psx_core.sh

$(PSX_RUN): $(TOOLS_DIR)/src/psx_run.c $(PSX_CORE)
	@mkdir -p $(dir $@)
	$(CC) -O2 -Wall -o $@ $< -I build/tools/pcsx_rearmed -ldl

# The port's C for 53BF0, the handwritten object (src/53BF0.c, TARGET_PC
# only), against its asm: tools/src/equiv_53BF0.c runs the original
# executable's 53BF0 in a small R3000A interpreter and the C, built for the
# host with UBSan (trapping: no runtime needed), on the same inputs (docs/DECOMPILING.md,
# "Handwritten code").  Needs the extracted executable (skips without it).
EQUIV_53BF0  = build/tools/equiv_53BF0.$(VERSION)
EQUIV_CFLAGS = -O2 -g -Wall -std=c99 -fsanitize=undefined -fsanitize-trap=all
EQUIV_ADDR_us := 0x800633F0
EQUIV_ADDR_eu := $(shell sed -n 's/^func_800633F0 = \(0x[0-9A-Fa-f]*\);.*/\1/p' vermap.eu.txt)

port-equiv-check: $(EQUIV_53BF0)
	$(EQUIV_53BF0) assets/disc/files/$(EXE) $(EQUIV_ADDR_$(VERSION))

$(EQUIV_53BF0): $(TOOLS_DIR)/src/equiv_53BF0.c src/53BF0.c $(wildcard include/*.h include/game/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(EQUIV_CFLAGS) -DTARGET_PC $(VERSION_DEFINE) -I include -o $@ $(TOOLS_DIR)/src/equiv_53BF0.c src/53BF0.c

# The port's GTE (port/gte/, port/gte/README.md), make gte-check:
# - gte-oracle-check (no disc needed, in selftest): the GTE against two
#   emulators' GTEs, Mednafen's and PCSX-ReARMed's, GTE_CASES random and
#   edge cases (tools/src/gte_oracle.c; their source fetched by
#   tools/get_gte_oracles.sh, test-only); and the port_gte_* functions
#   against include/psyq/gte.h's macros, assembled (tools/gte_macros_asm.py)
#   and run in an R3000A interpreter (tools/src/gte_macros_check.c).
# - libgte's functions in the port (port/gte/libgte.c) against Psy-Q's asm
#   in the version's executable, in the interpreter
#   (tools/src/equiv_libgte.c; skips without the extracted executable).
GTE_ORACLES   = build/tools/gte_oracles
GTE_ORACLE    = build/tools/gte_oracle
GTE_MACROS    = build/tools/gte_macros
GTE_MACROS_CHECK = build/tools/gte_macros_check
EQUIV_LIBGTE  = build/tools/equiv_libgte
GTE_CASES    ?= 1000000
GTE_PCSX_INC  = -I $(GTE_ORACLES)/pcsx/libpcsxcore -I $(GTE_ORACLES)/pcsx/include
GTE_PORT_SRC  = port/gte/gte.c port/gte/gte_macros.c port/gte/libgte.c
GTE_DEPS      = $(wildcard port/gte/*.c port/gte/*.h) $(TOOLS_DIR)/src/r3000_gte.h include/psyq/libgte.h \
		include/psyq/libgpu.h include/common.h
GTE_TOOL_CC   = $(CC) $(EQUIV_CFLAGS) -Wextra -DTARGET_PC $(VERSION_DEFINE) -I include -I port/gte

gte-check: gte-oracle-check $(EQUIV_LIBGTE)
	$(EQUIV_LIBGTE) assets/disc/files/$(EXE) symbol_addrs.$(VERSION).txt

gte-oracle-check: $(GTE_ORACLE) $(GTE_MACROS_CHECK) $(GTE_MACROS).bin
	$(GTE_ORACLE) $(GTE_CASES)
	$(GTE_MACROS_CHECK) $(GTE_MACROS).bin $(GTE_MACROS).txt

$(GTE_ORACLES)/pcsx/libpcsxcore/gte.c: $(TOOLS_DIR)/get_gte_oracles.sh
	$(TOOLS_DIR)/get_gte_oracles.sh

$(GTE_ORACLE): $(TOOLS_DIR)/src/gte_oracle.c $(TOOLS_DIR)/src/gte_oracle_pcsx.c \
		$(TOOLS_DIR)/src/gte_oracle_mednafen.cpp port/gte/gte.c port/gte/gte.h \
		$(GTE_ORACLES)/pcsx/libpcsxcore/gte.c
	@mkdir -p $@.o
	$(CC) -O2 -w -c $(GTE_PCSX_INC) -o $@.o/pcsx_gte.o $(GTE_ORACLES)/pcsx/libpcsxcore/gte.c
	$(CC) -O2 -w -c $(GTE_PCSX_INC) -o $@.o/pcsx_divider.o $(GTE_ORACLES)/pcsx/libpcsxcore/gte_divider.c
	$(CC) -O2 -Wall -c $(GTE_PCSX_INC) -o $@.o/pcsx_shim.o $(TOOLS_DIR)/src/gte_oracle_pcsx.c
	$(CXX) -O2 -w -c -I $(GTE_ORACLES)/mednafen/src/psx -o $@.o/mednafen.o $(TOOLS_DIR)/src/gte_oracle_mednafen.cpp
	$(CC) $(EQUIV_CFLAGS) -Wextra -c -o $@.o/gte.o port/gte/gte.c
	$(CC) $(EQUIV_CFLAGS) -c -I port/gte -o $@.o/main.o $(TOOLS_DIR)/src/gte_oracle.c
	$(CXX) -o $@ $@.o/main.o $@.o/gte.o $@.o/pcsx_gte.o $@.o/pcsx_divider.o $@.o/pcsx_shim.o $@.o/mednafen.o

$(GTE_MACROS).bin: $(TOOLS_DIR)/gte_macros_asm.py include/psyq/gte.h
	@mkdir -p $(dir $@)
	$(PYTHON) $(TOOLS_DIR)/gte_macros_asm.py include/psyq/gte.h $(GTE_MACROS) $(AS)

$(GTE_MACROS_CHECK): $(TOOLS_DIR)/src/gte_macros_check.c $(GTE_DEPS)
	@mkdir -p $(dir $@)
	$(GTE_TOOL_CC) -o $@ $(TOOLS_DIR)/src/gte_macros_check.c $(GTE_PORT_SRC) -lm

$(EQUIV_LIBGTE): $(TOOLS_DIR)/src/equiv_libgte.c $(GTE_DEPS)
	@mkdir -p $(dir $@)
	$(GTE_TOOL_CC) -o $@ $(TOOLS_DIR)/src/equiv_libgte.c $(GTE_PORT_SRC) -lm

# port/gpu's replay test: the original disc run with mission1's input as
# for the shift check, the GPU's input recorded over GPU_FRAMES (psx_run's
# $$PSX_RUN_GPULOG, tools/pcsx_gpulog.patch) into build/<v>/gpu.log (about
# 70 KB a frame: it holds the game's data, never committed), and replayed
# into port/gpu's software renderer, VRAM compared after every frame
# (port/gpu/README.md).
GPU_FRAMES ?= 1-7800
comma      := ,
GPU_REPLAY  = build/tools/gpu_replay
GPU_LOG     = $(BUILD_DIR)/gpu.log

gpu-check: $(PSX_RUN) $(GPU_REPLAY)
	PSX_RUN_GPULOG=$(GPU_LOG) PSX_RUN_GPULOG_FRAMES=$(GPU_FRAMES) nice -n 10 $(PSX_RUN) $(PSX_CORE) $(CUE) \
		$(BUILD_DIR)/gpu-run $(lastword $(subst -, ,$(subst $(comma), ,$(GPU_FRAMES)))) \
		$(TOOLS_DIR)/inputs/mission1.$(VERSION).txt
	$(GPU_REPLAY) $(GPU_REPLAY_FLAGS) $(GPU_LOG)

$(GPU_REPLAY): port/gpu/tools/gpu_replay.c port/gpu/gpu.c port/gpu/gpu_soft.c $(wildcard port/gpu/*.h)
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -O2 -g -Wall -o $@ port/gpu/tools/gpu_replay.c port/gpu/gpu.c port/gpu/gpu_soft.c

# port/gpu's disc-free tests (the rasteriser's rules, libgpu's ordering
# tables), built straight from their sources (port/gpu/README.md)
GPU_TEST     = build/tools/test_gpu
GPU_TEST_SRC = port/gpu/tests/test_gpu.c port/gpu/libgpu.c port/gpu/gpu.c port/gpu/gpu_soft.c

$(GPU_TEST): $(GPU_TEST_SRC) $(wildcard port/gpu/*.h) include/psyq/libgpu.h include/common.h
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -O1 -g -Wall -fno-strict-aliasing -DTARGET_PC -DVERSION_US=1 -I include -I port/gpu \
		-o $@ $(GPU_TEST_SRC)

# The port against the emulator (docs/PORT.md, "Checking the port against
# the emulator"): the original disc in PCSX-ReARMed and the port
# (build/port, port/CMakeLists.txt), both with mission1's input for
# PORT_FRAMES frames, each recording what its GPU is fed (psx_run's
# $$PSX_RUN_GPULOG, the port's --gpulog) into build/<v>/port-check/;
# port_check (port/tools/port_check.c) compares them frame by frame (the
# picture, VRAM) and reports the first frame that differs and how.
# PORT_CHECK_FLAGS goes to port_check (--dump DIR, --align, --list N,
# --offset K, ...); PORT_RUN_FLAGS to the port.  The emulator's recording
# is kept until the disc or the script changes.
PORT_BUILD      = build/port
PORT_EXE        = $(PORT_BUILD)/futuretanksr
PORT_CHECK      = $(PORT_BUILD)/port_check
PORT_FRAMES    ?= 7800
PORT_CHECK_DIR  = $(BUILD_DIR)/port-check
PORT_INPUT      = $(TOOLS_DIR)/inputs/mission1.$(VERSION).txt

.PHONY: port port-check
port:
	test -f $(PORT_BUILD)/CMakeCache.txt || cmake -S port -B $(PORT_BUILD) -G Ninja \
		-DCMAKE_C_COMPILER=clang -DPORT_VERSION=$(VERSION)
	nice -n 10 cmake --build $(PORT_BUILD)

$(PORT_CHECK_DIR)/emu.$(PORT_FRAMES).log: $(CUE) $(PORT_INPUT) | $(PSX_RUN)
	@mkdir -p $(PORT_CHECK_DIR)/emu
	PSX_RUN_GPULOG=$@.part PSX_RUN_GPULOG_FRAMES=1-$(PORT_FRAMES) nice -n 10 $(PSX_RUN) $(PSX_CORE) $(CUE) \
		$(PORT_CHECK_DIR)/emu $(PORT_FRAMES) $(PORT_INPUT)
	mv $@.part $@

port-check: port $(PORT_CHECK_DIR)/emu.$(PORT_FRAMES).log
	nice -n 10 $(PORT_EXE) --headless -q --frames $(PORT_FRAMES) --input $(PORT_INPUT) \
		--gpulog $(PORT_CHECK_DIR)/port.log $(PORT_RUN_FLAGS) disc/$(VERSION)/*.cue
	$(PORT_CHECK) $(PORT_CHECK_FLAGS) $(PORT_CHECK_DIR)/emu.$(PORT_FRAMES).log $(PORT_CHECK_DIR)/port.log

# what CI checks without a disc
selftest: $(CDSECTOR_LIB) $(GPU_TEST) $(GTE_ORACLE) $(GTE_MACROS_CHECK) $(GTE_MACROS).bin
	$(PYTHON) $(TOOLS_DIR)/disc.py selftest
	$(GTE_ORACLE) $(GTE_CASES)
	$(GTE_MACROS_CHECK) $(GTE_MACROS).bin $(GTE_MACROS).txt
	$(PYTHON) -m py_compile $(TOOLS_DIR)/*.py
	$(GPU_TEST)

clean:
	rm -rf asm assets build/us build/eu $(BASENAME).*.ld undefined_*_auto.*.txt .version
	rm -f include/macro.inc include/labels.inc include/gte_macros.inc include/include_asm.h

distclean: clean
	rm -rf build disc .disc.*.ok
