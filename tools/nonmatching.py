#!/usr/bin/env python3
"""Check the NON_MATCHING near misses in src/ against the original.

    tools/nonmatching.py [--check] [<v>] [src/<object>.c ...]

A function whose C is close but doesn't match stays INCLUDE_ASM in the
build, its C beside it (docs/DECOMPILING.md, "Near misses"):

    #ifdef NON_MATCHING
    /* 3 differing words (us 3, eu 4): the loads of the heap's top swap */
    s32 func_800584B8(...) { ... }
    #else
    INCLUDE_ASM("asm/nonmatchings/48A24", func_800584B8);
    #endif

This compiles every src/ file that has such a block with -DNON_MATCHING
(tools/cc.sh, the Makefile's pipeline) and compares each block's function
with the original's bytes, word by word: relocated fields (addresses the
linker fills in, j/jal targets) are left out.  It prints the count per
function; --check fails when a file doesn't compile, a block has no count
for the version, or the function differs in more words than recorded.
The version is the one asm/ is extracted for (.version) unless given; the
original's address of a function is its name's (us) or vermap.eu.txt's.
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fdiff  # noqa: E402
import layout  # noqa: E402

ROOT = layout.ROOT
BLOCK = re.compile(r"^#ifdef NON_MATCHING\s*\n\s*/\*(.*?)\*/\s*\n(.*?)^#else\s*\n\s*INCLUDE_ASM\(\"[^\"]*\",\s*(\w+)\);\s*\n#endif",
                   re.M | re.S)
COUNT = re.compile(r"\b(us|eu)\s+(\d+)")


def blocks(path):
    """[(function, {version: recorded count}, comment)]"""
    out = []
    for m in BLOCK.finditer(open(path).read()):
        out.append((m.group(3), {v: int(n) for v, n in COUNT.findall(m.group(1))}, m.group(1).strip()))
    return out


def readelf(args, path):
    return subprocess.run(["mips-linux-gnu-readelf", *args, path], capture_output=True, text=True,
                          check=True).stdout


def functions(obj):
    """{name: (offset, size)} of the .text symbols of an object, and the
    set of relocated .text offsets with their masks."""
    sects = {}
    for line in readelf(["-SW"], obj).splitlines():
        m = re.match(r"\s*\[\s*(\d+)\]\s+(\S+)\s+\S+\s+[0-9a-f]+\s+([0-9a-f]+)\s+([0-9a-f]+)", line)
        if m:
            sects[int(m.group(1))] = (m.group(2), int(m.group(3), 16), int(m.group(4), 16))
    text = next(i for i, s in sects.items() if s[0] == ".text")
    syms = []
    for line in readelf(["-sW"], obj).splitlines():
        f = line.split()
        if len(f) == 8 and f[6] == str(text) and f[3] in ("FUNC", "NOTYPE") and not f[7].startswith("."):
            syms.append((int(f[1], 16), f[7]))
    syms.sort()
    end = sects[text][2]
    out = {}
    starts = sorted({off for off, _ in syms} | {end})
    for off, name in syms:
        nxt = next(x for x in starts if x > off) if off < end else end
        out[name] = (off, nxt - off)
    masks = {}
    cur = None
    for line in readelf(["-rW"], obj).splitlines():
        if line.startswith("Relocation section"):
            cur = line.split("'")[1]
            continue
        m = fdiff.RELOC.match(line)
        if m and cur == ".rel.text" and m.group(2) in fdiff.MASKS:
            masks[int(m.group(1), 16)] = fdiff.MASKS[m.group(2)]
    return out, masks, sects[text][1]


def differing(v, obj_path, fn, names, image, t_addr):
    funcs, masks, text_off = functions(obj_path)
    if fn not in funcs:
        return None, f"{fn} isn't in the -DNON_MATCHING object"
    off, size = funcs[fn]
    with open(obj_path, "rb") as f:
        f.seek(text_off + off)
        mine = f.read(size)
    o = fdiff.original_address(v, fn, names)
    if o is None:
        return None, f"no address for {fn} in {v}"
    # the original's length: the build has the function INCLUDE_ASM, so the
    # map has it at its own length (up to the next symbol)
    syms = fdiff.read_map(os.path.join(ROOT, "build", v, f"sr.{v}.map"))
    at = {n: a for a, n in syms}
    if fn not in at:
        return None, f"{fn} isn't in build/{v}/sr.{v}.map: make VERSION={v}"
    # (not the .L labels an INCLUDE_ASM'd function's jump table points at)
    later = [a for a, n in syms if a > at[fn] and not n.startswith(".L")]
    o_size = (later[0] - at[fn]) if later else size
    start = o - t_addr + 0x800
    orig = image[start:start + o_size]
    words = lambda b: [int.from_bytes(b[i:i + 4], "little") for i in range(0, len(b) - 3, 4)]  # noqa: E731
    ow, mw = words(orig), words(mine)
    diff = abs(len(ow) - len(mw))
    for i in range(min(len(ow), len(mw))):
        a, b = ow[i], mw[i]
        mask = masks.get(off + 4 * i)
        if a >> 26 in (2, 3) and b >> 26 in (2, 3):
            mask = 0x3FFFFFF
        if mask:
            a &= ~mask
            b &= ~mask
        if a != b:
            diff += 1
    return diff, None


def main():
    args = sys.argv[1:]
    check = "--check" in args
    args = [a for a in args if a != "--check"]
    have = open(os.path.join(ROOT, ".version")).read().strip() if os.path.exists(os.path.join(ROOT, ".version")) else "us"
    v = args.pop(0) if args and args[0] in layout.VERSIONS else have
    paths = args or sorted(os.path.join(d, f) for d, _, fs in os.walk(os.path.join(ROOT, "src"))
                           for f in fs if f.endswith(".c"))
    names = fdiff.name_addresses(v)
    image = open(os.path.join(ROOT, "assets", "disc", "files", layout.EXE[v]), "rb").read()
    t_addr = layout.analyse(v)["t_addr"]
    bad = []
    seen = 0
    for path in paths:
        bl = blocks(path)
        if not bl:
            continue
        rel = os.path.relpath(path, ROOT)
        out = os.path.join(ROOT, "build", "nonmatching", v, os.path.relpath(path, os.path.join(ROOT, "src")) + ".o")
        os.makedirs(os.path.dirname(out), exist_ok=True)
        r = subprocess.run([os.path.join(ROOT, "tools", "cc.sh"), "-DNON_MATCHING",
                            f"-DVERSION_{v.upper()}=1", path, "-o", out], capture_output=True, text=True)
        if r.returncode:
            bad.append(f"{rel}: doesn't compile with -DNON_MATCHING:\n{r.stderr}")
            continue
        for fn, counts, _ in bl:
            seen += 1
            n, err = differing(v, out, fn, names, image, t_addr)
            if err:
                bad.append(f"{rel}: {err}")
                continue
            want = counts.get(v)
            note = f"(recorded {want})" if want is not None else "(no count recorded for this version)"
            print(f"{v} {rel} {fn}: {n} differing words {note}")
            if want is None:
                bad.append(f"{rel}: {fn} has no `{v} N` count in its comment")
            elif n > want:
                bad.append(f"{rel}: {fn} differs in {n} words, more than the {want} recorded")
    if not seen:
        print(f"{v}: no NON_MATCHING blocks")
    if bad and check:
        sys.exit("\n".join(bad))
    for b in bad:
        print(b, file=sys.stderr)


if __name__ == "__main__":
    main()
