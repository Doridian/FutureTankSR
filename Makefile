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

.PHONY: all setup check extract exe disc clean distclean selftest layout-check find-abs gpu-check spu-check snd-check \
	shift-check shift-build card-check symbols progress nonmatching-check port-equiv-check \
	gte-check gte-oracle-check port-snapshot port-snapshot-check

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
layout-check: port-snapshot-check
	$(PYTHON) $(TOOLS_DIR)/layout.py --check $(VERSION)
	$(PYTHON) $(TOOLS_DIR)/objects.py --check
	$(PYTHON) $(TOOLS_DIR)/vermap.py --check
	$(PYTHON) $(TOOLS_DIR)/structs.py --check

# The port's snapshot (port/snapshot/<v>: what its build reads of the extract
# and the link, none of the disc's bytes; docs/PORT.md, "The snapshot").
# port-snapshot writes VERSION's from the extract (emcc too: $$EMSDK or the
# PATH); port-snapshot-check checks every version's against the C (no disc
# needed: a stale one fails) and VERSION's against the extract, when the
# tree is extracted (needs clang).  Run port-snapshot again for both
# versions whenever it fails: the C's data, its types or the link changed.
port-snapshot: $(ELF)
	$(PYTHON) port/tools/snapshot.py --version $(VERSION)

port-snapshot-check: $(if $(TREE_VERSION),$(ELF))
	$(PYTHON) port/tools/snapshot.py --check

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

$(PSX_CORE): $(TOOLS_DIR)/get_psx_core.sh $(TOOLS_DIR)/pcsx_gpulog.patch $(TOOLS_DIR)/pcsx_spulog.patch
	$(TOOLS_DIR)/get_psx_core.sh

# The port's memory cards against the emulator's (tools/card_check.py,
# docs/PORT.md "Memory cards"): a game saved in each from a blank card,
# the two cards compared, each loaded in the other.  Needs the port built
# for VERSION (build/port, or PORT=) and gdb.
PORT ?= build/port/futuretanksr

card-check: $(PSX_RUN)
	$(PYTHON) $(TOOLS_DIR)/card_check.py $(VERSION) --port $(PORT)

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

$(GPU_REPLAY): port/gpu/tools/gpu_replay.c port/gpu/gpu.c port/gpu/gpu_soft.c port/gpu/prof.c $(wildcard port/gpu/*.h)
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -O2 -g -Wall -o $@ port/gpu/tools/gpu_replay.c port/gpu/gpu.c port/gpu/gpu_soft.c port/gpu/prof.c

# port/spu's replay test: the original disc run with mission1's input, what
# the SPU is fed recorded over SPU_FRAMES frames from the first (psx_run's
# $$PSX_RUN_SPULOG, tools/pcsx_spulog.patch; CD audio off, it's the CD-ROM's)
# into build/<v>/spu.log (about 7 KB a frame: the game's data, never
# committed), replayed into port/spu's SPU: sound RAM compared at
# checkpoints, the output sample by sample (port/spu/README.md).
SPU_FRAMES ?= 7800
SPU_REPLAY  = build/tools/spu_replay
SPU_LOG     = $(BUILD_DIR)/spu.log

spu-check: $(PSX_RUN) $(SPU_REPLAY)
	PSX_RUN_SPULOG=$(SPU_LOG) nice -n 10 $(PSX_RUN) $(PSX_CORE) $(CUE) $(BUILD_DIR)/spu-run $(SPU_FRAMES) \
		$(TOOLS_DIR)/inputs/mission1.$(VERSION).txt
	$(SPU_REPLAY) $(SPU_REPLAY_FLAGS) $(SPU_LOG)

$(SPU_REPLAY): port/spu/tools/spu_replay.c port/spu/spu.c port/spu/spu.h
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -O2 -g -Wall -I port/spu -o $@ port/spu/tools/spu_replay.c port/spu/spu.c -lm

# port/spu's library replay test (us): the same run, with the game's calls
# into libsnd and libspu recorded (their entries, arguments, main RAM before
# the VAB calls: $$PSX_RUN_SPULOG_CALLS), made again through port/spu's
# libsnd.c and libspu.c, their register writes and transfers compared with
# what the emulator's SPU saw (port/spu/README.md).  The entries are us's:
# libsnd's range, func_80071CC8 (SsInit), func_80072BB4 (SpuQuit), the Ss*
# functions the game calls, _SsTrapIntrVSync (the tick); * marks RAM.
SND_REPLAY = build/tools/snd_replay
SND_LOG    = $(BUILD_DIR)/snd.log
SND_CALLS  = 0x80071CC8-0x80078E88:0x80071CC8,0x80072BB4,0x80073178,0x80072D50,0x80074768,0x80074864,0x80074A44,0x8007342C,0x800784A0*,0x80078C0C*,0x80078DB4,0x800780A0,0x800753BC,0x80074EE8,0x80075580,0x80074C70,0x80072B44,0x80074714,0x80074BEC,0x80074BB0,0x8007346C
SND_SRC    = port/spu/tools/snd_replay.c port/spu/libsnd.c port/spu/libspu.c port/spu/spu.c

snd-check: $(PSX_RUN) $(SND_REPLAY)
	@test "$(VERSION)" = us || { echo "snd-check: us only (its entry points are us's)"; exit 1; }
	PSX_RUN_SPULOG=$(SND_LOG) PSX_RUN_SPULOG_CALLS=$(SND_CALLS) nice -n 10 $(PSX_RUN) $(PSX_CORE) $(CUE) \
		$(BUILD_DIR)/snd-run $(SPU_FRAMES) $(TOOLS_DIR)/inputs/mission1.$(VERSION).txt
	$(SND_REPLAY) $(SND_REPLAY_FLAGS) $(SND_LOG)

$(SND_REPLAY): $(SND_SRC) $(wildcard port/spu/*.h) include/psyq/libsnd.h include/common.h
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -O2 -g -Wall -fno-strict-aliasing -DTARGET_PC -DVERSION_US=1 -I include -I port/spu \
		-o $@ $(SND_SRC) -lm

# The GL renderer's check (port/gpu/README.md, "The GL renderer"):
# gpu-check's recording (build/<v>/gpu.log) fed to the software renderer
# and the GL renderer at once, in an offscreen context (SDL's offscreen
# driver: no display needed), VRAM compared after every frame; once in an
# OpenGL 3.3 core context, once in an OpenGL ES 3.0 one (GLSL ES 3.00, as
# WebGL 2).  GL_CHECK_LIMIT is the pixels allowed to differ in all (0: on
# radeonsi every frame is equal; llvmpipe, LIBGL_ALWAYS_SOFTWARE=1, gives
# its triangles' edge pixels to the neighbour now and then: about 5400 in
# mission1's 7800 frames).  GL_CHECK_FLAGS takes gl_replay's options
# (--scale N, --dump DIR, -v...).
.PHONY: gl-check
GL_REPLAY      = build/tools/gl_replay
GL_CHECK_LIMIT ?= 0
GL_CHECK_FLAGS ?=

gl-check: $(GL_REPLAY)
	@test -f $(GPU_LOG) || { echo "gl-check: no $(GPU_LOG): make VERSION=$(VERSION) gpu-check first"; exit 1; }
	nice -n 10 $(GL_REPLAY) --limit $(GL_CHECK_LIMIT) $(GL_CHECK_FLAGS) $(GPU_LOG)
	nice -n 10 $(GL_REPLAY) --es --limit $(GL_CHECK_LIMIT) $(GL_CHECK_FLAGS) $(GPU_LOG)

GL_REPLAY_SRC  = port/gpu/tools/gl_replay.c port/gpu/gpu_gl.c port/gpu/gl_wide.c port/gpu/gl_precise.c port/gpu/gl_text.c port/gpu/text_fit.c port/gpu/gl_pack.c port/gpu/texpack.c port/gpu/gl_hud.c port/gpu/hud_trace.c \
		port/gpu/gpu.c port/gpu/gpu_soft.c port/gpu/prof.c

$(GL_REPLAY): $(GL_REPLAY_SRC) $(wildcard port/gpu/*.h)
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -O2 -g -Wall -o $@ $(GL_REPLAY_SRC) $$(pkg-config --cflags --libs sdl2 epoxy) -lm

# port/gpu's disc-free tests (the rasteriser's rules, libgpu's ordering
# tables), built straight from their sources (port/gpu/README.md)
GPU_TEST     = build/tools/test_gpu
GPU_TEST_SRC = port/gpu/tests/test_gpu.c port/gpu/libgpu.c port/gpu/gpu.c port/gpu/gpu_soft.c port/gpu/prof.c

$(GPU_TEST): $(GPU_TEST_SRC) $(wildcard port/gpu/*.h) include/psyq/libgpu.h include/common.h
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -O1 -g -Wall -fno-strict-aliasing -DTARGET_PC -DVERSION_US=1 -I include -I port/gpu \
		-o $@ $(GPU_TEST_SRC)

# --hd-text's fitting (port/gpu/text_fit.c) with the built-in font
TEXT_FIT_TEST = build/tools/test_text_fit
HDTEXT_FONT   = port/fonts/Rajdhani-Bold.ttf

$(TEXT_FIT_TEST): port/gpu/tests/test_text_fit.c port/gpu/text_fit.c port/gpu/text_fit.h
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -O1 -g -Wall -ffp-contract=off -I port/gpu -o $@ port/gpu/tests/test_text_fit.c \
		port/gpu/text_fit.c -lm

# --hd-hud's tracing (port/gpu/hud_trace.c)
HUD_TRACE_TEST = build/tools/test_hud_trace

$(HUD_TRACE_TEST): port/gpu/tests/test_hud_trace.c port/gpu/hud_trace.c port/gpu/hud_trace.h
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -O1 -g -Wall -ffp-contract=off -I port/gpu -o $@ port/gpu/tests/test_hud_trace.c \
		port/gpu/hud_trace.c -lm

# The port against the emulator (docs/PORT.md, "Checking the port against
# the emulator"): the original disc in PCSX-ReARMed and the port
# (build/port, port/CMakeLists.txt), both with mission1's input for
# PORT_FRAMES frames, each recording what its GPU is fed (psx_run's
# $$PSX_RUN_GPULOG, the port's --gpulog) into build/<v>/port-check/.  The
# emulator's run also traces the library calls whose answers depend on
# time ($$PSX_RUN_TRACE, the hooks the port lists with --timing-hooks at
# their addresses in the ELF, from the game's code: 3370's text to
# 624C8's), and the port replays them (--timing).  port_check
# (port/tools/port_check.c) compares the two frame by frame (the picture,
# VRAM) and reports the first frame that differs and how.
# PORT_CHECK_FLAGS goes to port_check (--dump DIR, --align, --list N,
# --frames A-B, ...); PORT_RUN_FLAGS to the port (PORT_TIMING= for none).
# The emulator's recording is kept until the disc, the script or the hooks
# change.  The pixels the emulator's GPU plugin is known to draw wrong, where
# the port and Mednafen's GPU agree (port/tools/emu_exceptions/<script>.txt,
# when there is one), are port_check's --exceptions: port-exceptions writes
# the file from the emulator's recording with tools/src/gpu_oracle.c,
# port-exceptions-check says it is still that and that Mednafen draws no
# pixel the port draws differently from the emulator as the emulator does.
# port/tools/emu_exceptions/<script>.timing.txt (written by hand, with
# port_check --emit-exceptions, and its reason) are the pixels where the
# game's own commands differ by a race of the emulator's CPU time with the
# vertical blank inside a function, which the port's timing can't follow.
# PORT_SCRIPT names another script of tools/inputs
# (PORT_SCRIPT=missions checks tools/inputs/missions.<v>.txt in
# build/<v>/port-check-missions/), for as many frames as its "# length: N"
# line says (else 7800); its "#poke" lines go to both sides (psx_run's
# $$PSX_RUN_POKE through tools/script_pokes.py; the port reads them).
PORT_BUILD     ?= build/port
PORT_EXE        = $(PORT_BUILD)/futuretanksr
PORT_CHECK      = $(PORT_BUILD)/port_check
PORT_SCRIPT    ?= mission1
PORT_INPUT      = $(TOOLS_DIR)/inputs/$(PORT_SCRIPT).$(VERSION).txt
PORT_FRAMES    ?= $(or $(shell sed -n 's/^\# length: *\([0-9]*\).*/\1/p' $(PORT_INPUT) 2>/dev/null),7800)
PORT_CHECK_DIR  = $(BUILD_DIR)/port-check$(if $(filter mission1,$(PORT_SCRIPT)),,-$(PORT_SCRIPT))
PORT_EMU_LOG    = $(PORT_CHECK_DIR)/emu.$(PORT_FRAMES).log
PORT_TRACE      = $(PORT_CHECK_DIR)/emu.$(PORT_FRAMES).trace
PORT_HOOKS      = $(PORT_CHECK_DIR)/hooks.txt
PORT_TIMING    ?= --timing $(PORT_TRACE)
PORT_EXC_FILE   = port/tools/emu_exceptions/$(basename $(notdir $(PORT_INPUT))).txt
PORT_EXC_TIMING = $(PORT_EXC_FILE:.txt=.timing.txt)
PORT_EXCEPTIONS = $(if $(wildcard $(PORT_EXC_FILE)),--exceptions $(PORT_EXC_FILE)) \
		  $(if $(wildcard $(PORT_EXC_TIMING)),--exceptions $(PORT_EXC_TIMING))
GPU_ORACLE      = build/tools/gpu_oracle
GPU_ORACLE_MED  = $(AV_ORACLES)/mednafen/src/psx

.PHONY: port port-check port-exceptions port-exceptions-check
port:
	test -f $(PORT_BUILD)/CMakeCache.txt || cmake -S port -B $(PORT_BUILD) -G Ninja \
		-DCMAKE_C_COMPILER=clang -DPORT_VERSION=$(VERSION)
	nice -n 10 cmake --build $(PORT_BUILD)

# (rewritten only when what it holds changes, so that the recording stays)
$(PORT_HOOKS): port $(ELF)
	@mkdir -p $(PORT_CHECK_DIR)
	$(PORT_EXE) --timing-hooks | awk 'NR == FNR { a[$$3] = $$1; next } \
		!($$1 in a) { print "no symbol " $$1 > "/dev/stderr"; exit 1 } { print a[$$1], $$2, $$3 }' \
		<($(CROSS)nm $(ELF)) - >$@.new
	awk '$$1 == "3370" { lo = $$2 } $$1 == "624C8" { hi = $$2 } END { print "callers", lo, hi }' \
		objects.$(VERSION).txt >>$@.new
	if cmp -s $@.new $@; then rm $@.new; else mv $@.new $@; fi

$(PORT_EMU_LOG): $(CUE) $(PORT_INPUT) $(PORT_HOOKS) | $(PSX_RUN)
	@mkdir -p $(PORT_CHECK_DIR)/emu
	PSX_RUN_GPULOG=$@.part PSX_RUN_GPULOG_FRAMES=1-$(PORT_FRAMES) PSX_RUN_TRACE=$(PORT_TRACE) \
		PSX_RUN_POKE="$$($(PYTHON) $(TOOLS_DIR)/script_pokes.py $(PORT_INPUT) $(BUILD_DIR)/$(BASENAME).$(VERSION).map)" \
		PSX_RUN_HOOKS=$(PORT_HOOKS) nice -n 10 $(PSX_RUN) $(PSX_CORE) $(CUE) \
		$(PORT_CHECK_DIR)/emu $(PORT_FRAMES) $(PORT_INPUT)
	mv $@.part $@

port-check: port $(PORT_EMU_LOG)
	nice -n 10 $(PORT_EXE) --headless -q --no-sound --frames $(PORT_FRAMES) --input $(PORT_INPUT) \
		$(PORT_TIMING) --gpulog $(PORT_CHECK_DIR)/port.log $(PORT_RUN_FLAGS) disc/$(VERSION)/*.cue
	$(PORT_CHECK) --frames 8-$(PORT_FRAMES) $(PORT_EXCEPTIONS) $(PORT_CHECK_FLAGS) $(PORT_EMU_LOG) $(PORT_CHECK_DIR)/port.log

$(GPU_ORACLE): $(TOOLS_DIR)/src/gpu_oracle.c $(TOOLS_DIR)/src/gpu_oracle_mednafen.cpp \
		$(wildcard $(TOOLS_DIR)/src/mednafen_shim/*.h) port/gpu/gpu.c port/gpu/gpu_soft.c port/gpu/prof.c $(wildcard port/gpu/*.h) \
		$(AV_ORACLE_SRC)
	@mkdir -p $@.o
	for f in gpu_core gpu_polygon gpu_line gpu_sprite; do \
		$(CXX) -O2 -w -c $(MED_SHIM) -I $(GPU_ORACLE_MED) -o $@.o/$$f.o $(GPU_ORACLE_MED)/$$f.cpp || exit 1; done
	$(CXX) -O2 -w -c $(MED_SHIM) -I $(GPU_ORACLE_MED) -o $@.o/driver.o $(TOOLS_DIR)/src/gpu_oracle_mednafen.cpp
	$(CC) -std=c11 -O2 -g -Wall -o $@ $(TOOLS_DIR)/src/gpu_oracle.c port/gpu/gpu.c port/gpu/gpu_soft.c port/gpu/prof.c \
		$@.o/gpu_core.o $@.o/gpu_polygon.o $@.o/gpu_line.o $@.o/gpu_sprite.o $@.o/driver.o -lstdc++ -lm

port-exceptions: $(GPU_ORACLE) $(PORT_EMU_LOG)
	$(GPU_ORACLE) --frames 8-$(PORT_FRAMES) $(PORT_EMU_LOG)
	{ cat port/tools/emu_exceptions/header.txt; \
	  $(GPU_ORACLE) --frames 8-$(PORT_FRAMES) --exceptions $(PORT_EMU_LOG); } > $(PORT_EXC_FILE)

port-exceptions-check: $(GPU_ORACLE) $(PORT_EMU_LOG)
	$(GPU_ORACLE) --frames 8-$(PORT_FRAMES) $(PORT_EMU_LOG)
	$(GPU_ORACLE) --frames 8-$(PORT_FRAMES) --exceptions $(PORT_EMU_LOG) \
		| diff -u <(grep -v '^#' $(PORT_EXC_FILE) 2>/dev/null) - \
		&& echo "$(PORT_EXC_FILE): Mednafen's GPU draws every pixel listed as the port"

# The port's determinism (docs/PORT.md, "Determinism"): PORT_DET_RUNS runs
# of each renderer at once, ASLR on, mission1's input for PORT_FRAMES
# frames; every run's picture hashes and sound must be the same
# (tools/port_determinism.sh, into build/<v>/port-determinism/).
PORT_DET_RUNS  ?= 2

.PHONY: port-determinism
port-determinism: port
	tools/port_determinism.sh $(PORT_EXE) disc/$(VERSION)/*.cue $(PORT_INPUT) $(PORT_FRAMES) \
		$(PORT_DET_RUNS) $(BUILD_DIR)/port-determinism

# Other hosts (docs/PORT.md, "Big-endian and 32-bit hosts"): the port
# cross-built with zig cc for each of PORT_HOSTS (s390x: big-endian, run
# under qemu-s390x; i386: 32-bit) into build/port-<host>[-eu]; mission1's
# picture hashes, the digest of the game's variables and the sound must be
# this host's (tools/port_hosts_check.sh, into build/<v>/port-hosts/).
PORT_HOSTS     ?= s390x i386

# The committed references (docs/PORT.md, "References"): port/ref/<script>.<v>.txt
# has, for each frame of the script's run (the port alone, headless, the
# software renderer, no sound), the picture's hash and the digest of the
# game's variables (--digest-log): hashes only.  port-ref writes it,
# port-ref-check runs the port and compares.  port-ram-check compares the
# game's variables with the emulator's RAM at the script's checkpoints
# (its `# frames:` line), the port run on the emulator's timing as
# port-check does (port/tools/ram_compare.py; the variables that differ
# for a known reason go in port/ref/ram_known.<v>.txt, none yet).
PORT_REF        = port/ref/$(PORT_SCRIPT).$(VERSION).txt
PORT_REF_RUN    = nice -n 10 $(PORT_EXE) --headless -q --no-sound --renderer soft --frames $(PORT_FRAMES) \
		--input $(PORT_INPUT) --digest-log $(PORT_CHECK_DIR)/ref.txt disc/$(VERSION)/*.cue
PORT_RAM_FRAMES = $(shell sed -n 's/^\# frames: *//p' $(PORT_INPUT))
PORT_RAM_KNOWN  = port/ref/ram_known.$(VERSION).txt

.PHONY: port-hosts-check port-ref port-ref-check port-ram-check
port-hosts-check: port
	tools/port_hosts_check.sh $(PORT_EXE) $(VERSION) disc/$(VERSION)/*.cue $(PORT_INPUT) $(PORT_FRAMES) \
		$(BUILD_DIR)/port-hosts $(PORT_HOSTS)

port-ref: port
	@mkdir -p $(PORT_CHECK_DIR) port/ref
	$(PORT_REF_RUN)
	{ echo "# $(PORT_REF): the port's run of $(PORT_INPUT), $(PORT_FRAMES) frames"; \
	  echo "# (make VERSION=$(VERSION) port-ref): frame, the picture's hash, the digest of"; \
	  echo "# the game's variables (port/host/digest.c). Hashes only."; \
	  cat $(PORT_CHECK_DIR)/ref.txt; } >$(PORT_REF)

port-ref-check: port
	@mkdir -p $(PORT_CHECK_DIR)
	$(PORT_REF_RUN)
	grep -v '^#' $(PORT_REF) | diff -q - $(PORT_CHECK_DIR)/ref.txt >/dev/null \
		|| { grep -v '^#' $(PORT_REF) | paste -d' ' - $(PORT_CHECK_DIR)/ref.txt \
		     | awk '$$2 != $$5 || $$3 != $$6 { print "$(PORT_REF): frame " $$1 " differs (" \
		       ($$2 != $$5 ? "the picture" : "the game'"'"'s variables") ")"; exit }'; exit 1; }
	@echo "$(PORT_REF): $(PORT_FRAMES) frames, every picture and the game's variables the same"

port-ram-check: port $(PORT_HOOKS) | $(PSX_RUN)
	@mkdir -p $(PORT_CHECK_DIR)/ram
	PSX_RUN_TRACE=$(PORT_CHECK_DIR)/ram/emu.trace PSX_RUN_HOOKS=$(PORT_HOOKS) PSX_RUN_RAM_AT=VSync \
		PSX_RUN_POKE="$$($(PYTHON) $(TOOLS_DIR)/script_pokes.py $(PORT_INPUT) $(BUILD_DIR)/$(BASENAME).$(VERSION).map)" \
		nice -n 10 $(PSX_RUN) $(PSX_CORE) $(CUE) $(PORT_CHECK_DIR)/ram $(PORT_RAM_FRAMES) $(PORT_INPUT) >/dev/null
	nice -n 10 $(PORT_EXE) --headless -q --no-sound --frames $$(tail -n 1 $(PORT_CHECK_DIR)/ram/emu.trace | cut -d' ' -f1) \
		--input $(PORT_INPUT) --timing $(PORT_CHECK_DIR)/ram/emu.trace --digest-log $(PORT_CHECK_DIR)/ram/port \
		--digest-at $(PORT_RAM_FRAMES) disc/$(VERSION)/*.cue
	status=0; for f in $(subst $(comma), ,$(PORT_RAM_FRAMES)); do \
		printf 'frame %s: ' $$f; \
		test $(PORT_CHECK_DIR)/ram/port.$$f.ram -nt $(PORT_CHECK_DIR)/ram/$$f.ram \
			|| { echo "the port wrote no RAM image"; status=1; continue; }; \
		$(PYTHON) port/tools/ram_compare.py --gen $(PORT_BUILD)/gen --mask $(PORT_CHECK_DIR)/ram/port.mask \
			$(if $(wildcard $(PORT_RAM_KNOWN)),--allow $(PORT_RAM_KNOWN)) $(PORT_RAM_FLAGS) \
			$(PORT_CHECK_DIR)/ram/$$f.ram $(PORT_CHECK_DIR)/ram/port.$$f.ram || status=1; \
	done; exit $$status

# The port's benchmark (docs/PORT.md, "Performance"): port/tools/bench.py
# runs the port headless over mission1 with --bench in its configurations
# (the software renderer, GL at 1x, 3x 16:9, every enhancement, the
# heaviest), each PORT_BENCH_RUNS times, the best kept, and prints the CPU
# time a frame by part, the GPU's and the draw calls.  At normal priority:
# nothing else heavy should run meanwhile.  PORT_BENCH_FLAGS: --only NAME,...
PORT_BENCH_RUNS ?= 3

.PHONY: port-bench
port-bench: port
	$(PYTHON) port/tools/bench.py --exe $(PORT_EXE) --version $(VERSION) --runs $(PORT_BENCH_RUNS) $(PORT_BENCH_FLAGS)

# Resource packs (docs/PORT.md, "Resource packs"): the GL renderer's
# textures dumped, a tinted pack made of them (port/tools/make_pack.py),
# the port run with and without it; the pack must be drawn, change only
# pictures (the sound the same) toward its tint, and leave the game's
# state alone (--state-log, from PORT_STATE_BUILD: a PORT_STATE_SECTIONS
# build, made here).  Everything it makes, the game's art, stays in
# build/<v>/port-pack-check/ (tools/port_pack_check.py).
PORT_STATE_BUILD ?= build/port-state

.PHONY: port-pack-check
port-pack-check: port
	test -f $(PORT_STATE_BUILD)/CMakeCache.txt || cmake -S port -B $(PORT_STATE_BUILD) -G Ninja \
		-DCMAKE_C_COMPILER=clang -DPORT_VERSION=$(VERSION) -DPORT_STATE_SECTIONS=ON
	nice -n 10 cmake --build $(PORT_STATE_BUILD)
	$(PYTHON) tools/port_pack_check.py $(PORT_EXE) disc/$(VERSION)/*.cue $(PORT_INPUT) $(PORT_FRAMES) \
		$(BUILD_DIR)/port-pack-check --state-exe $(PORT_STATE_BUILD)/futuretanksr

# Mods (docs/PORT.md, "Mods"): trivial mods made from the extract's files
# in build/<v>/port-mod-check/ (tools/port_mod_check.py): read in place of
# the disc's, and the disc's own changes nothing.
.PHONY: port-mod-check
port-mod-check: port
	$(PYTHON) tools/port_mod_check.py $(PORT_EXE) disc/$(VERSION)/*.cue $(PORT_INPUT) $(PORT_FRAMES) \
		$(BUILD_DIR)/port-mod-check

# Online matches (docs/NETPLAY.md, "The checks"): two instances of a build
# with the transport (PORT_NET_BUILD, -DPORT_NETPLAY=ON: CMake finds
# libdatachannel, PORT_NET_CMAKE_FLAGS can name it, e.g.
# -DCMAKE_PREFIX_PATH=..., or -DPORT_NETPLAY=FETCH builds it) play
# tools/inputs/versus.<v>.txt against versus2.<v>.txt over 127.0.0.1
# through port/tools/signal_server.py; their --net-logs must be the same,
# and a PORT_STATE_SECTIONS build's (PORT_NET_STATE_BUILD) two players'
# --state-logs and the split screen's replaying the match's pads too
# (port/tools/net_check.py, into build/<v>/port-net-check/).
PORT_NET_BUILD       ?= build/port-net
PORT_NET_STATE_BUILD ?= build/port-net-state
PORT_NET_FRAMES      ?= 3000
PORT_NET_CMAKE_FLAGS ?=
# PORT_NET_TURN: a TURN server (a PORT_NETPLAY=FETCH build's futuretanksr_turn,
# `cmake --build BUILD --target futuretanksr_turn`): a match only through it too
PORT_NET_TURN        ?=

.PHONY: port-net-check
port-net-check:
	test -f $(PORT_NET_BUILD)/CMakeCache.txt || cmake -S port -B $(PORT_NET_BUILD) -G Ninja \
		-DCMAKE_C_COMPILER=clang -DPORT_VERSION=$(VERSION) -DPORT_NETPLAY=ON $(PORT_NET_CMAKE_FLAGS)
	test -f $(PORT_NET_STATE_BUILD)/CMakeCache.txt || cmake -S port -B $(PORT_NET_STATE_BUILD) -G Ninja \
		-DCMAKE_C_COMPILER=clang -DPORT_VERSION=$(VERSION) -DPORT_NETPLAY=ON -DPORT_STATE_SECTIONS=ON \
		$(PORT_NET_CMAKE_FLAGS)
	nice -n 10 cmake --build $(PORT_NET_BUILD)
	nice -n 10 cmake --build $(PORT_NET_STATE_BUILD)
	$(PYTHON) port/tools/net_check.py $(PORT_NET_BUILD)/futuretanksr disc/$(VERSION)/*.cue \
		$(BUILD_DIR)/port-net-check --version $(VERSION) --frames $(PORT_NET_FRAMES) \
		--state-exe $(PORT_NET_STATE_BUILD)/futuretanksr $(if $(PORT_NET_TURN),--turn-exe $(PORT_NET_TURN))

# Rollback's snapshots (docs/NETPLAY.md, "Rollback"): a -DPORT_ROLLBACK=ON
# build with PORT_STATE_SECTIONS (PORT_RB_BUILD) plays mission1 with
# --rollback-check D (after every frame the state D frames back restored
# and the frames played again, each compared with the first time) and
# without; under setarch -R both runs' --hash and --state-log must be the
# same files, after --rollback-selftest (the switch, a stack put back, the
# libraries' sections).  Linux (setarch); other systems' switches and
# sections: docs/NETPLAY.md, "Rollback".  A match with
# rollback: net_check.py on such a build with the transport, --host-args
# and --join-args "--net-rollback 8" (docs/NETPLAY.md, "Rollback").
PORT_RB_BUILD  ?= build/port-rollback
PORT_RB_DEPTH  ?= 4
PORT_RB_FRAMES ?= 7800

.PHONY: port-rollback-check
port-rollback-check:
	test -f $(PORT_RB_BUILD)/CMakeCache.txt || cmake -S port -B $(PORT_RB_BUILD) -G Ninja \
		-DCMAKE_C_COMPILER=clang -DPORT_VERSION=$(VERSION) -DPORT_ROLLBACK=ON -DPORT_STATE_SECTIONS=ON \
		-DPORT_NETPLAY=OFF
	nice -n 10 cmake --build $(PORT_RB_BUILD)
	nice -n 10 $(PORT_RB_BUILD)/futuretanksr --rollback-selftest
	mkdir -p $(BUILD_DIR)/port-rollback-check
	for r in plain rb; do \
		nice -n 10 setarch -R $(PORT_RB_BUILD)/futuretanksr --headless -q --no-sound --frames $(PORT_RB_FRAMES) \
			--input tools/inputs/mission1.$(VERSION).txt --hash \
			--state-log $(BUILD_DIR)/port-rollback-check/$$r.state \
			$$( [ $$r = rb ] && echo --rollback-check $(PORT_RB_DEPTH) ) disc/$(VERSION)/*.cue \
			> $(BUILD_DIR)/port-rollback-check/$$r.hash || exit 1; \
	done
	cmp $(BUILD_DIR)/port-rollback-check/plain.hash $(BUILD_DIR)/port-rollback-check/rb.hash
	cmp $(BUILD_DIR)/port-rollback-check/plain.state $(BUILD_DIR)/port-rollback-check/rb.state
	@echo "port-rollback-check: $(PORT_RB_FRAMES) frames, each played again $(PORT_RB_DEPTH) times: the same pictures and state"

# The port's movies and CD audio (port/mdec/, port/xa/, their READMEs):
# - test_mdec, test_xa (in selftest): disc-free unit tests.
# - av-oracle-check (in selftest): port/mdec's MDEC and port/xa's decoder
#   and resampler against Mednafen's, on random input (tools/src/
#   mdec_oracle.c, xa_oracle.c; the emulators' source fetched by
#   tools/get_av_oracles.sh, test-only).
# - mdec-check: the tables and DecDCTvlc against the executable's (the asm
#   run in an R3000A interpreter), the MDEC against Mednafen's and
#   PCSX-ReARMed's, for every frame of every movie; then the original disc
#   run with nothing pressed, the GPU's input recorded over MDEC_FRAMES
#   into build/<v>/mdec-gpu.log (never committed), and the intro's frames
#   the emulator uploaded compared with the decoded ones (tools/src/mdec_check.c).
# - xa-check: port/xa against Mednafen on every XA-ADPCM channel of the
#   disc's movies and LEVELS.XA.
MDEC_TEST     = build/tools/test_mdec
XA_TEST       = build/tools/test_xa
MDEC_SRC      = port/mdec/mdec.c port/mdec/vlc.c port/mdec/str.c port/mdec/libpress.c
MDEC_DEPS     = $(MDEC_SRC) $(wildcard port/mdec/*.h) include/psyq/libpress.h include/common.h
XA_DEPS       = port/xa/xa.c port/xa/xa.h
AV_ORACLES    = build/tools/av_oracles
AV_ORACLE_SRC = $(AV_ORACLES)/mednafen/cdc_xa.inc
MDEC_ORACLE   = build/tools/mdec_oracle
XA_ORACLE     = build/tools/xa_oracle
MDEC_CHECK    = build/tools/mdec_check
AV_CFLAGS     = -std=c11 -O2 -g -Wall -Wextra -fno-strict-aliasing -DTARGET_PC -DVERSION_US=1
MED_SHIM      = -I $(TOOLS_DIR)/src/mednafen_shim
MDEC_FRAMES  ?= 1-3000
MDEC_LOG      = $(BUILD_DIR)/mdec-gpu.log
MOVIES        = $(sort $(wildcard assets/disc/files/STEEL/MOVIES/*.STR))
INTRO_STR     = assets/disc/files/STEEL/MOVIES/STEEL.STR

.PHONY: av-oracle-check mdec-check xa-check

$(MDEC_TEST): port/mdec/tests/test_mdec.c $(MDEC_DEPS)
	@mkdir -p $(dir $@)
	$(CC) $(AV_CFLAGS) -fsanitize=undefined -fsanitize-trap=all -I include -I port/mdec -o $@ $< $(MDEC_SRC) -lm

$(XA_TEST): port/xa/tests/test_xa.c $(XA_DEPS)
	@mkdir -p $(dir $@)
	$(CC) $(AV_CFLAGS) -fsanitize=undefined -fsanitize-trap=all -I port/xa -o $@ $< port/xa/xa.c -lm

$(AV_ORACLE_SRC): $(TOOLS_DIR)/get_av_oracles.sh
	$(TOOLS_DIR)/get_av_oracles.sh

$(MDEC_ORACLE): $(TOOLS_DIR)/src/mdec_oracle.c $(TOOLS_DIR)/src/mdec_oracle_mednafen.cpp \
		$(wildcard $(TOOLS_DIR)/src/mednafen_shim/*.h) $(MDEC_DEPS) $(AV_ORACLE_SRC)
	@mkdir -p $@.o
	$(CXX) -O2 -w -c $(MED_SHIM) -I $(AV_ORACLES)/mednafen/src/psx -o $@.o/mednafen.o \
		$(TOOLS_DIR)/src/mdec_oracle_mednafen.cpp
	$(CC) $(AV_CFLAGS) -I port/mdec -o $@ $(TOOLS_DIR)/src/mdec_oracle.c port/mdec/mdec.c $@.o/mednafen.o -lstdc++ -lm

$(XA_ORACLE): $(TOOLS_DIR)/src/xa_oracle.c $(TOOLS_DIR)/src/xa_oracle_mednafen.cpp \
		$(wildcard $(TOOLS_DIR)/src/mednafen_shim/*.h) $(XA_DEPS) $(AV_ORACLE_SRC)
	@mkdir -p $@.o
	$(CXX) -O2 -w -c $(MED_SHIM) -I $(AV_ORACLES)/mednafen -o $@.o/mednafen.o $(TOOLS_DIR)/src/xa_oracle_mednafen.cpp
	$(CC) $(AV_CFLAGS) -I port/xa -o $@ $(TOOLS_DIR)/src/xa_oracle.c port/xa/xa.c $@.o/mednafen.o -lstdc++ -lm

$(MDEC_CHECK): $(TOOLS_DIR)/src/mdec_check.c $(TOOLS_DIR)/src/mdec_oracle_mednafen.cpp \
		$(TOOLS_DIR)/src/mdec_oracle_pcsx.c $(wildcard $(TOOLS_DIR)/src/*_shim/*.h) $(TOOLS_DIR)/src/r3000_gte.h \
		$(MDEC_DEPS) port/gpu/gpu.c port/gpu/gpu.h port/gte/gte.c port/gte/gte_macros.c $(AV_ORACLE_SRC)
	@mkdir -p $@.o
	$(CXX) -O2 -w -c $(MED_SHIM) -I $(AV_ORACLES)/mednafen/src/psx -o $@.o/mednafen.o \
		$(TOOLS_DIR)/src/mdec_oracle_mednafen.cpp
	$(CC) -O2 -w -c -I $(TOOLS_DIR)/src/pcsx_shim -I $(AV_ORACLES)/pcsx/libpcsxcore -o $@.o/pcsx.o \
		$(TOOLS_DIR)/src/mdec_oracle_pcsx.c
	$(CC) $(AV_CFLAGS) -Wno-unused-parameter -Wno-unused-function -I include -I port/gte -I port/mdec -I port/gpu -o $@ \
		$(TOOLS_DIR)/src/mdec_check.c $(MDEC_SRC) port/gpu/gpu.c port/gte/gte.c port/gte/gte_macros.c \
		$@.o/mednafen.o $@.o/pcsx.o -lstdc++ -lm

av-oracle-check: $(MDEC_ORACLE) $(XA_ORACLE)
	$(MDEC_ORACLE) 3000
	$(XA_ORACLE) -n 32

mdec-check: $(MDEC_CHECK) $(PSX_RUN)
	@for m in $(filter-out $(INTRO_STR),$(MOVIES)); do \
		$(MDEC_CHECK) assets/disc/files/$(EXE) symbol_addrs.$(VERSION).txt $$m || exit 1; done
	PSX_RUN_GPULOG=$(MDEC_LOG) PSX_RUN_GPULOG_FRAMES=$(MDEC_FRAMES) nice -n 10 $(PSX_RUN) $(PSX_CORE) $(CUE) \
		$(BUILD_DIR)/mdec-run $(lastword $(subst -, ,$(subst $(comma), ,$(MDEC_FRAMES)))) \
		$(TOOLS_DIR)/inputs/intro.$(VERSION).txt
	$(MDEC_CHECK) assets/disc/files/$(EXE) symbol_addrs.$(VERSION).txt $(INTRO_STR) $(MDEC_LOG) $(MDEC_CHECK_FLAGS)

xa-check: $(XA_ORACLE)
	$(XA_ORACLE) assets/disc/files/STEEL/XA/LEVELS.XA $(MOVIES)

# port/spu's disc-free tests (the Gaussian table, decoding, key-on, libspu's
# initialisation), likewise (port/spu/README.md)
SPU_TEST     = build/tools/test_spu
SPU_TEST_SRC = port/spu/tests/test_spu.c port/spu/libspu.c port/spu/spu.c port/spu/resample.c

$(SPU_TEST): $(SPU_TEST_SRC) $(wildcard port/spu/*.h)
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -O1 -g -Wall -DTARGET_PC -DVERSION_US=1 -I port/spu -o $@ $(SPU_TEST_SRC) -lm

# what CI checks without a disc
selftest: $(CDSECTOR_LIB) $(GPU_TEST) $(TEXT_FIT_TEST) $(HUD_TRACE_TEST) $(SPU_TEST) $(GTE_ORACLE) $(GTE_MACROS_CHECK) $(GTE_MACROS).bin $(MDEC_TEST) $(XA_TEST) \
		av-oracle-check
	$(PYTHON) $(TOOLS_DIR)/disc.py selftest
	$(GTE_ORACLE) $(GTE_CASES)
	$(GTE_MACROS_CHECK) $(GTE_MACROS).bin $(GTE_MACROS).txt
	$(PYTHON) -m py_compile $(TOOLS_DIR)/*.py
	$(GPU_TEST)
	$(TEXT_FIT_TEST) $(HDTEXT_FONT)
	$(HUD_TRACE_TEST)
	$(MDEC_TEST)
	$(XA_TEST)
	$(SPU_TEST)

clean:
	rm -rf asm assets build/us build/eu $(BASENAME).*.ld undefined_*_auto.*.txt .version
	rm -f include/macro.inc include/labels.inc include/gte_macros.inc include/include_asm.h

distclean: clean
	rm -rf build disc .disc.*.ok
