#!/usr/bin/env python3
"""Fix up splat's output so nothing in the image is an absolute address.

    postsplit.py <v>

Run by `make extract` after splat.  splat writes undefined_syms_auto.<v>.txt
with an absolute value for every symbol it saw referenced, including the
many it then defined as labels in asm/: a linker-script assignment wins over
the label, so those would never move.  This:

- drops from undefined_syms_auto.<v>.txt and undefined_funcs_auto.<v>.txt
  every symbol asm/ defines;
- makes the bss end (crt0 clears the bss up to it) the linker's
  `main_BSS_END`;
- writes the constants spimdisasm took for addresses (a lui/addiu pair
  making a mask such as 0x7FFFFF) as numbers;
- rewrites a data word holding an address in the image that spimdisasm
  left as a number (it only symbolizes words that point at a label it
  made: libcd's table of command names points into the middle of
  `.rdata`'s strings) as `.word <nearest label below> + off`;
- replaces a label spimdisasm made only because the code addresses a
  table from below its start (ALIASES: `-tbl[a - 0x800]` is a load from
  tbl - 0x1000) by that expression, and drops the label from the data, so
  the object it fell inside is one piece again;
- leaves what is fixed by the hardware: the kernel's RAM below the
  executable (0x80000000-0x8000FFFF).

`tools/find_abs.py <v>` then checks the link for anything left.
"""

import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fdiff  # noqa: E402
import layout  # noqa: E402

ROOT = layout.ROOT
LABEL = re.compile(r"^\s*(?:glabel|dlabel|alabel|jlabel)\s+(\S+)", re.M)
ADDR = re.compile(r"/\* (?:[0-9A-F]+ )?([0-9A-F]{8})(?: [0-9A-F]{8})? \*/")
WORD = re.compile(r"^(\s*/\* [0-9A-F]+ [0-9A-F]{8} [0-9A-F]{8} \*/ \.word )0x([0-9A-F]{8})$")
REF = re.compile(r"\b(D_[0-9A-F]{8}(?:_eu)?)\b")
SHORT = re.compile(r"^(\s*)/\* ([0-9A-F]+) ([0-9A-F]{8}) \*/ \.short 0x([0-9A-F]{4})$")


def label_addresses():
    """Sorted [(vram, name)] of the global labels in asm/, each placed by the
    address comment of the line after it."""
    out = []
    for p in asm_files():
        with open(p) as f:
            lines = f.read().split("\n")
        for i, line in enumerate(lines):
            m = LABEL.match(line)
            if not m or m.group(1).startswith("."):
                continue
            for nxt in lines[i + 1:i + 4]:
                a = ADDR.search(nxt)
                if a:
                    out.append((int(a.group(1), 16), m.group(1)))
                    break
    out.sort()
    return out


def fix_words(lo, hi):
    import bisect
    labels = label_addresses()
    addrs = [a for a, _ in labels]
    n = 0
    for p in asm_files():
        if "/data/" not in p:
            continue
        with open(p) as f:
            lines = f.read().split("\n")
        changed = False

        def sym(val, where):
            k = bisect.bisect_right(addrs, val) - 1
            assert k >= 0, f"{where}: no label below 0x{val:08X}"
            base, name = labels[k]
            off = val - base
            return f"{name} + 0x{off:X}" if off else name

        for i, line in enumerate(lines):
            m = WORD.match(line)
            if m:
                val = int(m.group(2), 16)
                if lo <= val <= hi:
                    lines[i] = m.group(1) + sym(val, f"{p}:{i + 1}")
                    changed = True
                    n += 1
                continue
            # an address split into two halfwords, where spimdisasm took a
            # table of pointers for part of an array of shorts
            m = SHORT.match(line)
            if not m or int(m.group(3), 16) % 4 or i + 1 >= len(lines):
                continue
            m2 = SHORT.match(lines[i + 1])
            if not m2 or int(m2.group(3), 16) != int(m.group(3), 16) + 2:
                continue
            val = int(m2.group(4) + m.group(4), 16)
            if lo <= val <= hi:
                rom, addr = m.group(2), m.group(3)
                word = int(m.group(4), 16) | int(m2.group(4), 16) << 16
                le = word.to_bytes(4, "little").hex().upper()
                lines[i] = f"{m.group(1)}/* {rom} {addr} {le} */ .word {sym(val, f'{p}:{i + 1}')}"
                lines[i + 1] = ""
                changed = True
                n += 1
        if changed:
            with open(p, "w") as f:
                f.write("\n".join(lines))
    return n


# label -> (the label it is relative to, offset): see the docstring
ALIASES = {
    # game/trig.h: the sine table's second half is read as
    # -D_8008EED0[a - 0x800]; the label falls inside game/display.h's
    # D_80085CE8
    "D_8008DED0": ("D_8008EED0", -0x1000),
}


def fix_aliases():
    for p in asm_files():
        with open(p) as f:
            s = f.read()
        t = s
        for name, (base, off) in ALIASES.items():
            if name not in t:
                continue
            expr = f"{base} - 0x{-off:X}" if off < 0 else f"{base} + 0x{off:X}"
            t = re.sub(r"%(hi|lo)\(" + re.escape(name) + r"\)", lambda m: f"%{m.group(1)}({expr})", t)
            # the label's own piece of data joins the one before it
            m = re.search(r"enddlabel (\S+)\n\nnonmatching " + re.escape(name) + r"\n\ndlabel " + re.escape(name) + r"\n", t)
            if m:
                prev = m.group(1)
                t = t[:m.start()] + t[m.end():]
                t = t.replace(f"enddlabel {name}\n", f"enddlabel {prev}\n")
            if re.search(r"\b" + re.escape(name) + r"\b", t):
                sys.exit(f"{p}: {name} is referenced in a way postsplit.py's ALIASES can't rewrite")
        if t != s:
            with open(p, "w") as f:
                f.write(t)


def asm_files():
    for d, _, fs in os.walk(os.path.join(ROOT, "asm")):
        for f in fs:
            if f.endswith(".s"):
                yield os.path.join(d, f)


def main():
    v = sys.argv[1]
    a = layout.analyse(v)
    lo, hi = a["t_addr"], a["bss_end"]
    fix_aliases()
    defined = set()
    for p in asm_files():
        with open(p) as f:
            defined.update(LABEL.findall(f.read()))

    path = os.path.join(ROOT, f"undefined_syms_auto.{v}.txt")
    keep, rename = [], {}
    with open(path) as f:
        lines = f.readlines()
    # Data the C defines (data_split.txt) has no labels in asm/, but the asm
    # may still refer to it (INCLUDE_ASM'd functions, other objects): those
    # stay, for tools/data_split.py --prelink to resolve against the C
    # objects' symbols when linking (D_801DF9CE = D_801DF9C4 + 0xA).
    c_data = [(addr, addr + size) for _, _, addr, size in layout.data_split(v)]
    sym_re = re.compile(r"(\S+) = (0x[0-9A-Fa-f]+);")
    for line in lines:
        if True:
            m = sym_re.match(line)
            if not m:
                keep.append(line)
                continue
            name, val = m.group(1), int(m.group(2), 16)
            if name in defined or name in ALIASES:
                continue
            if any(b <= val < e for b, e in c_data):
                keep.append(line)
                continue
            if val == a["bss_end"]:
                rename[name] = "main_BSS_END"
            elif val < 0x80000000:
                rename[name] = f"0x{val:X}"
            elif lo <= val <= hi:
                sys.exit(f"{name} = 0x{val:08X} is in the image but no label: give it a rule here")
            else:
                keep.append(line)
    # splat leaves some of those out (word-aligned ones inside a struct the
    # C defines, 49BA0's D_801DE744): every D_ the asm refers to there
    listed = {sym_re.match(x).group(1) for x in keep if sym_re.match(x)}
    refs = set()
    for p in asm_files():
        with open(p) as f:
            refs.update(REF.findall(f.read()))
    names = fdiff.name_addresses(v)
    for name in sorted(refs - listed - defined - set(ALIASES)):
        val = fdiff.original_address(v, name, names)
        if val is not None and any(b <= val < e for b, e in c_data):
            keep.append(f"{name} = 0x{val:08X};\n")
    with open(path, "w") as f:
        f.writelines(keep)
    # the same for functions: a jal from one object to an entry inside a
    # function of another (an `alabel`) is a defined label too
    path = os.path.join(ROOT, f"undefined_funcs_auto.{v}.txt")
    with open(path) as f:
        funcs = f.readlines()
    with open(path, "w") as f:
        for line in funcs:
            m = re.match(r"(\S+) = (0x[0-9A-Fa-f]+);", line)
            if m and m.group(1) in defined:
                continue
            if m and lo <= int(m.group(2), 16) <= hi:
                sys.exit(f"{m.group(1)} = {m.group(2)} is in the image but no label: give it a rule here")
            f.write(line)

    if rename:
        pat = re.compile(r"\b(" + "|".join(map(re.escape, rename)) + r")\b")
        for p in asm_files():
            with open(p) as f:
                s = f.read()
            t = pat.sub(lambda m: rename[m.group(1)], s)
            if t != s:
                with open(p, "w") as f:
                    f.write(t)
    words = fix_words(lo, hi)
    in_c = sum(1 for line in keep if (m := sym_re.match(line))
               and any(b <= int(m.group(2), 16) < e for b, e in c_data))
    print(f"postsplit {v}: {len(keep) - in_c} absolute symbols left (the kernel's), "
          f"{in_c} in C data for the link, "
          f"{len(rename)} references and {words} data words rewritten")


if __name__ == "__main__":
    main()
