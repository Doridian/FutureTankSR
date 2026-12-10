#!/usr/bin/env python3
"""Run the shifted build against the original and compare what the game does.

  shift_check.py <version> [--input SCRIPT] [--frames N,N,...] [--keep DIR
                 [--compare-only]]

Both discs (build/<v>/sr.<v>.cue and build/<v>-shift/sr.<v>.cue) boot
headless in PCSX-ReARMed (tools/get_psx_core.sh builds it;
tools/src/psx_run.c drives it) with the same pad input
(tools/inputs/mission1.<v>.txt by default: the intro movies skipped, the
title menu, a new one-player game, the first tank, the first mission's
briefing, then the mission played: driving, turning, firing).  The original
is run twice, so that anything that differs between two runs of the same
disc shows up as noise and isn't held against the shifted build (none so
far: the runs are exactly repeatable).  Then:

- every frame: the picture the GPU showed and the sound the SPU made
  (hashes of each frame's image and of its audio samples) must be the same
  in both builds, from power-on to the last checkpoint;
- at each checkpoint (--frames, else the script's `# frames:` line): the
  GPU's VRAM (1 MiB: the frame buffers, the textures) and the SPU's RAM
  (512 KiB: the samples) must be byte for byte the same;
- and main RAM, 2 MiB, word by word: the kernel's RAM below the image
  (0x80000000-0x8000FFFF: the BIOS's tables, the game's interrupt and event
  hooks, the random generator's state) and the stack above the bss at the
  same addresses, and every label of the image (`.rdata`, `.data`,
  `.sdata`, `.sbss`, `.bss`) at its own address in each build, found by its
  name in the two ELFs.  `.text` isn't compared: its relocated
  instructions differ by design (tools/find_abs.py is the static check).  A
  word that is an address of something that moved is translated first: in
  the original it points at `label + off`, so in the shifted build it has
  to point at that label's new address + off.  That holds for KSEG0
  (0x80xxxxxx) and KSEG1 (0xA0xxxxxx) addresses and for the 24-bit
  physical addresses of the GPU's ordering tables and primitive lists (the
  top byte, a primitive's length, kept as it is).  A word that reads the
  same in both builds is the same, even if it looks like an address (level
  data does).  In the kernel's RAM, two more things move with the image:
  the `lui`/`addiu`/`jr` jump the game copies to 0x80000028, and the heap
  InitHeap gave the BIOS (the bss's end + 4, and its size).

Any other difference fails, and is reported by label, but for words that
differ as a value made from an address would (Shift.derived: by how far
something moved, or a stale pointer under a string's terminator), which
turn up now and then in dead stack slots: those are listed, not failed.  At the end, the activity
of the run: at each checkpoint, the screen's size and how many words of
RAM changed since the checkpoint before (an input script that got stuck
shows next to nothing).  --keep DIR keeps each run's dumps and writes each
checkpoint's screen as a PNG (DIR/<run>/<frame>.png), to see where the
script got to; --compare-only compares the dumps already there again.

The game's random numbers are the BIOS's rand() (A0:0x2F), seeded once
with the constant 0x17 by srand() (A0:0x30) in func_8001428C (us), so
there is no seed to pin.  Without $PSX_BIOS (a BIOS dump, used if given;
none is needed or committed) the core's HLE BIOS boots the disc.
"""
import argparse
import bisect
import re
import struct
import subprocess
import sys
import tempfile
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CORE = ROOT / "build/tools/pcsx_rearmed/pcsx_rearmed_libretro.so"
RUNNER = ROOT / "build/tools/psx_run"
RAM_BASE = 0x80000000
RAM_SIZE = 0x200000
KERNEL_END = 0x80010000
# the linker's markers: they share addresses with labels, but RODATA,
# TEXT and DATA_START sit on the other side of a pad in the shifted build
MARKER = re.compile(r"^main_|^_gp$|^__romPos$")


def symbols(elf):
    """{name: address} of the image's labels."""
    out = {}
    objdump = subprocess.run(["mips-linux-gnu-objdump", "-tw", str(elf)], capture_output=True,
                             check=True, text=True).stdout
    for line in objdump.splitlines():
        p = line.split()
        if len(p) >= 5 and len(p[0]) == 8 and p[-3].startswith(".main"):
            name = p[-1]
            if name.startswith(".") or name.endswith(".NON_MATCHING") or MARKER.search(name):
                continue
            out[name] = int(p[0], 16)
    return out


def markers(elf):
    out = {}
    objdump = subprocess.run(["mips-linux-gnu-objdump", "-tw", str(elf)], capture_output=True,
                             check=True, text=True).stdout
    for line in objdump.splitlines():
        p = line.split()
        if len(p) >= 5 and len(p[0]) == 8 and p[-1].startswith("main_"):
            out[p[-1]] = int(p[0], 16)
    return out


class Shift:
    """Original address -> shifted address, by label."""

    def __init__(self, orig, shifted, lo, hi):
        labels = sorted((a, n) for n, a in orig.items() if n in shifted and lo <= a < hi)
        self.addrs = [a for a, _ in labels]
        self.names = [n for _, n in labels]
        self.new = shifted
        self.lo, self.hi = lo, hi
        # how far each part of the image moved (the pads add up)
        self.deltas = {(shifted[n] - a) & 0xFFFFFFFF for a, n in labels}

    def label(self, addr):
        i = bisect.bisect_right(self.addrs, addr) - 1
        return self.names[i], addr - self.addrs[i]

    def addr(self, addr):
        n, off = self.label(addr)
        return self.new[n] + off

    def value(self, v):
        """A word as it should read in the shifted build."""
        seg = v & 0xE0000000
        if seg in (0x80000000, 0xA0000000):
            k0 = 0x80000000 | (v & 0x1FFFFFFF)
            if self.lo <= k0 < self.hi:
                return seg | (self.addr(k0) & 0x1FFFFFFF)
            return v
        return v

    def tagged(self, v):
        """A word read as a 24-bit physical address with a tag in its top
        byte (an ordering table's entry, a primitive's header), as it
        should read in the shifted build."""
        k0 = 0x80000000 | (v & 0xFFFFFF)
        if self.lo <= k0 < self.hi:
            return (v & 0xFF000000) | (self.addr(k0) & 0xFFFFFF)
        return v

    def same(self, a, b):
        """Whether b, in the shifted build, is what a is in the original.  A
        word that reads the same in both is the same: data that looks like
        an address in the image but isn't one (a model's coordinates) stays
        as it is, and an address the build left absolute is
        tools/find_abs.py's to find."""
        return a == b or self.value(a) == b or self.tagged(a) == b

    def derived(self, a, b):
        """Whether b differs from a as a value made from an address would:
        by how far something moved (an address plus or minus something, a
        stale register in a dead stack slot), or as an address whose low
        byte was overwritten (a string's terminator over a stale pointer)."""
        if (b - a) & 0xFFFFFFFF in self.deltas:
            return True
        if a & 0xFF != b & 0xFF:
            return False
        return any(self.value(a & ~0xFF | x) & ~0xFF == b & ~0xFF for x in range(256))

    def same_code(self, a, b):
        """Whether two pairs of instructions are the same `lui rX, %hi(sym);
        addiu rX, rX, %lo(sym)` with sym moved: code the game writes in the
        kernel's RAM at run time (a jump to its own handler)."""
        lui, addiu = a
        r = lui >> 16 & 31
        if lui >> 26 != 0x0F or addiu >> 26 != 0x09 or addiu >> 21 & 31 != r or addiu >> 16 & 31 != r:
            return False
        sym = ((lui & 0xFFFF) << 16) + ((addiu & 0xFFFF) ^ 0x8000) - 0x8000 & 0xFFFFFFFF
        new = self.value(sym)
        hi, lo = (new + 0x8000) >> 16 & 0xFFFF, new & 0xFFFF
        return b == ((lui & 0xFFFF0000) | hi, (addiu & 0xFFFF0000) | lo)


def run(cue, frames, script, out):
    cmd = ["nice", "-n", "10", str(RUNNER), str(CORE), str(cue), str(out),
           ",".join(map(str, frames)), str(script or "")]
    subprocess.run(cmd, check=True)
    return out


def read_frames(path):
    out = {}
    for line in Path(path).read_text().splitlines():
        f, w, h, video, audio = line.split()
        out[int(f)] = (int(w), int(h), video, audio)
    return out


def words(b):
    return struct.unpack(f"<{len(b) // 4}I", b)


def png(img, dst):
    d = Path(img).read_bytes()
    nl = d.index(b"\n")
    w, h, pitch, fmt = map(int, d[:nl].split())
    px = d[nl + 1:]
    rows = []
    for y in range(h):
        r = px[y * pitch:(y + 1) * pitch]
        out = bytearray(b"\0")
        for x in range(w):
            if fmt == 1:  # XRGB8888
                b, g, rr = r[x * 4], r[x * 4 + 1], r[x * 4 + 2]
            else:
                v = r[x * 2] | r[x * 2 + 1] << 8
                if fmt == 2:  # RGB565
                    rr, g, b = (v >> 11) << 3, (v >> 5 & 63) << 2, (v & 31) << 3
                else:  # 0RGB1555
                    rr, g, b = (v >> 10 & 31) << 3, (v >> 5 & 31) << 3, (v & 31) << 3
            out += bytes((rr, g, b))
        rows.append(bytes(out))

    def chunk(t, b):
        return struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
    Path(dst).write_bytes(b"\x89PNG\r\n\x1a\n"
                          + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                          + chunk(b"IDAT", zlib.compress(b"".join(rows)))
                          + chunk(b"IEND", b""))


def compare_ram(ram_o, ram_o2, ram_s, shift, stack_lo, heap):
    """{address: (orig, shifted)} of the words that differ (in the
    original's addresses), {address: (orig, shifted)} of the ones that
    differ as values derived from addresses (Shift.derived), the number of
    words compared, and the number of them that are addresses that moved."""
    wo, wo2, ws = words(ram_o), words(ram_o2), words(ram_s)
    diff, derived = {}, {}
    n = moved = 0

    def at(w, addr):
        i = (addr - RAM_BASE) >> 2
        return w[i] if 0 <= i < len(w) else 0

    # the kernel's RAM and the stack: at the same addresses
    for lo, hi in ((RAM_BASE, KERNEL_END), (stack_lo, RAM_BASE + RAM_SIZE)):
        for addr in range(lo, hi, 4):
            n += 1
            a, b = at(wo, addr), at(ws, addr)
            if a == b or a != at(wo2, addr):
                continue
            moved += 1
            if shift.same(a, b):
                continue
            # code: a lui/addiu pair making a moved address
            if shift.same_code((a, at(wo, addr + 4)), (b, at(ws, addr + 4))) or \
                    shift.same_code((at(wo, addr - 4), a), (at(ws, addr - 4), b)):
                continue
            # InitHeap's arguments, as the BIOS keeps them side by side: the
            # heap's start (the bss's end + 4) and size (from there to the
            # stack), both from where the bss ends
            if (a, b) == heap[0] or (at(wo, addr - 4), at(ws, addr - 4)) == heap[0] \
                    and (a - b) & 0xFFFFFFFF == heap[1]:
                continue
            moved -= 1
            (derived if shift.derived(a, b) else diff)[addr] = (a, b)
    # the image's data: each label at its address in each build
    for i, start in enumerate(shift.addrs):
        end = shift.addrs[i + 1] if i + 1 < len(shift.addrs) else shift.hi
        if shift.text_lo <= start < shift.text_hi:
            continue
        new = shift.new[shift.names[i]]
        for off in range(0, end - start, 4):
            n += 1
            a, b = at(wo, start + off), at(ws, new + off)
            if a == b:
                continue
            if shift.same(a, b):
                moved += 1
            elif a == at(wo2, start + off):
                (derived if shift.derived(a, b) else diff)[start + off] = (a, b)
    return diff, derived, n, moved


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("version")
    ap.add_argument("--input", help="input script (default tools/inputs/mission1.<v>.txt)")
    ap.add_argument("--frames", help="checkpoints, comma-separated (default: the script's "
                    "`# frames:` line)")
    ap.add_argument("--keep", help="keep the runs' dumps here, with PNGs of the screens")
    ap.add_argument("--compare-only", action="store_true",
                    help="don't run anything: compare the dumps already in --keep's DIR")
    a = ap.parse_args()
    if a.compare_only and not a.keep:
        sys.exit("--compare-only needs --keep")
    v = a.version
    script = Path(a.input or ROOT / f"tools/inputs/mission1.{v}.txt")
    frames = a.frames
    if not frames:
        m = re.search(r"^#\s*frames:\s*([0-9,]+)", script.read_text(), re.M)
        if not m:
            sys.exit(f"{script}: no `# frames:` line; give --frames")
        frames = m.group(1)
    frames = sorted({int(x) for x in frames.split(",")})
    for f in (CORE, RUNNER):
        if not f.exists():
            sys.exit(f"{f} missing: run `make {RUNNER.relative_to(ROOT)}` "
                     "(tools/get_psx_core.sh builds the core)")

    orig_dir, shift_dir = ROOT / f"build/{v}", ROOT / f"build/{v}-shift"
    orig_elf, shift_elf = orig_dir / f"sr.{v}.elf", shift_dir / f"sr.{v}.elf"
    orig, shifted = symbols(orig_elf), symbols(shift_elf)
    mo, ms = markers(orig_elf), markers(shift_elf)
    shift = Shift(orig, shifted, mo["main_VRAM"], mo["main_BSS_END"])
    shift.text_lo, shift.text_hi = mo["main_TEXT_START"], mo["main_TEXT_END"]
    stack_lo = max(mo["main_BSS_END"], ms["main_BSS_END"])
    heap = ((mo["main_BSS_END"] + 4, ms["main_BSS_END"] + 4),
            (ms["main_BSS_END"] - mo["main_BSS_END"]) & 0xFFFFFFFF)

    keep = Path(a.keep).resolve() if a.keep else None
    tmp = None
    if keep:
        base = keep
        base.mkdir(parents=True, exist_ok=True)
    else:
        tmp = tempfile.TemporaryDirectory(prefix="shift_check.")
        base = Path(tmp.name)
    runs = {"orig": orig_dir / f"sr.{v}.cue", "orig2": orig_dir / f"sr.{v}.cue",
            "shift": shift_dir / f"sr.{v}.cue"}
    print(f"shift_check {v}: {len(runs)} runs to frame {frames[-1]} with {script.name}",
          flush=True)
    if a.compare_only:
        outs = {r: base / r for r in runs}
    else:
        with ThreadPoolExecutor(len(runs)) as pool:
            outs = dict(zip(runs, pool.map(lambda r: run(runs[r], frames, script, base / r), runs)))

    failed = []
    # every frame's picture and sound
    fr = {r: read_frames(outs[r] / "frames.txt") for r in runs}
    for r in ("orig2", "shift"):
        for f in sorted(fr["orig"]):
            if fr[r].get(f) != fr["orig"][f]:
                what = "picture" if fr[r].get(f, ())[:3] != fr["orig"][f][:3] else "sound"
                print(f"{r}: the {what} differs from the original's from frame {f} on")
                failed.append(f"{r} frames")
                break
    if "shift frames" not in failed:
        print(f"every frame's picture and sound the same, frames 1-{frames[-1]}")

    prev = None
    activity = []
    for f in frames:
        for kind in ("vram", "spu"):
            o, s = ((outs[r] / f"{f}.{kind}").read_bytes() for r in ("orig", "shift"))
            if o != s:
                n = sum(1 for i in range(0, len(o), 4) if o[i:i + 4] != s[i:i + 4])
                print(f"frame {f}: {kind}: {n} words differ")
                failed.append(f"{f} {kind}")
        ram = {r: (outs[r] / f"{f}.ram").read_bytes() for r in runs}
        noise = sum(map(int.__ne__, words(ram["orig"]), words(ram["orig2"])))
        diff, derived, n, moved = compare_ram(ram["orig"], ram["orig2"], ram["shift"], shift,
                                       stack_lo, heap)
        same = f"{f} vram" not in failed and f"{f} spu" not in failed
        print(f"frame {f}: VRAM and SPU RAM {'the same' if same else 'DIFFER'}; main RAM: "
              f"{n} words compared ({moved} of them addresses that moved), {len(diff)} differ ({noise} differ between the original's "
              f"two runs; {len(derived)} differ as values made from addresses)")

        def where(addr):
            if RAM_BASE <= addr < KERNEL_END:
                return "kernel", addr - RAM_BASE
            if addr >= stack_lo:
                return "stack", addr - RAM_BASE
            return shift.label(addr)
        for title, words_ in (("", diff), ("made from addresses: ", derived)):
            by = {}
            for addr, (va, vb) in sorted(words_.items()):
                name, off = where(addr)
                by.setdefault(name, []).append((off, va, vb))
            for name, ds in sorted(by.items(), key=lambda x: -len(x[1]))[:20]:
                print(f"  {title}{name}: {len(ds)} words")
                for off, va, vb in ds[:4]:
                    print(f"    +0x{off:X}: 0x{va:08X} (-> 0x{shift.value(va):08X}) vs 0x{vb:08X}")
        if diff:
            failed.append(f"{f} ram")
        w = words(ram["orig"])
        changed = "-" if prev is None else sum(map(int.__ne__, w, prev))
        size = " ".join(map(str, fr["orig"][f][:2]))
        activity.append(f"  frame {f}: screen {size.replace(' ', 'x')}, {changed}")
        prev = w
        if keep:
            for r in runs:
                png(outs[r] / f"{f}.img", outs[r] / f"{f}.png")

    print("activity of the original's run (words of RAM changed since the checkpoint before):")
    print("\n".join(activity))
    if tmp:
        tmp.cleanup()
    if failed:
        sys.exit(f"shift_check {v}: the shifted build differs from the original: "
                 f"{', '.join(failed)}")
    print(f"shift_check {v}: the shifted build matches the original at every frame and checkpoint")


if __name__ == "__main__":
    main()
