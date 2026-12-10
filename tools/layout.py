#!/usr/bin/env python3
"""The executable's layout, and splat's config for it (docs/LAYOUT.md, "The executable").

    layout.py <v>            write sr.<v>.yaml from assets/disc/files/<exe>
    layout.py --check <v>    sr.<v>.yaml is what this would write
    layout.py --info <v>     print the layout

Everything comes from the PS-X EXE itself: the header gives the load address
and size; the entry is Psy-Q's crt0 (`__SN_ENTRY_POINT`), the first code
after `.rdata`, and its first instructions give the bss bounds and `$gp`
(`.sdata` starts at `$gp`, and `.sbss`, `.bss` at the bss start).  Psy-Q's
linker puts the sections in the order `.rdata .text .data .sdata .sbss .bss`.
The image runs on past the bss start, zeros to its sector-rounded end; that
tail is `pad` here and `tools/psxexe.py` writes it.

Configs are generated: change this, not the yaml.
"""

import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASENAME = "sr"
EXE = {"us": "SCUS_949.02", "eu": "SCES_010.23"}
JR_RA = 0x03E00008


def exe_path(v):
    return os.path.join(ROOT, "assets", "disc", "files", EXE[v])


def hi_lo(hi, lo):
    """`lui r,hi; addiu r,r,lo` as an address."""
    return ((hi & 0xFFFF) << 16) + struct.unpack("<h", struct.pack("<H", lo & 0xFFFF))[0]


def have_exe(v):
    """Whether exe_bytes(v) can read it."""
    import disc
    return os.path.exists(exe_path(v)) or os.path.exists(disc.track_path(v, 1))


def exe_bytes(v):
    """The executable: assets/disc/files/ once extracted, else read from the
    disc image in disc/<v>/ (so tools can look at a version that isn't the
    tree's)."""
    if os.path.exists(exe_path(v)):
        with open(exe_path(v), "rb") as f:
            return f.read()
    import mmap
    import disc
    with open(disc.track_path(v, 1), "rb") as f:
        m = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
        track = disc.Track(m)
        files, _ = disc.walk_iso(track)
        for path, lba, size in files:
            if path == "/" + EXE[v]:
                return track.user(lba, (size + 2047) // 2048)[:size]
    sys.exit(f"{EXE[v]} not found: run make VERSION={v} extract, or put the disc in disc/{v}/")


def analyse(v, d=None):
    if d is None:
        d = exe_bytes(v)
    assert d[:8] == b"PS-X EXE", "not a PS-X EXE"
    pc0, gp0, t_addr, t_size = struct.unpack_from("<4I", d, 0x10)
    assert gp0 == 0 and len(d) == 0x800 + t_size
    img = d[0x800:]
    words = struct.unpack(f"<{len(img) // 4}I", img)

    def word(addr):
        return words[(addr - t_addr) // 4]

    # crt0: lui v0,hi; addiu v0,lo  (bss start); lui v1,hi; addiu v1,lo (bss end)
    w = [word(pc0 + 4 * i) for i in range(4)]
    assert w[0] >> 16 == 0x3C02 and w[1] >> 16 == 0x2442, "crt0 doesn't start as expected"
    assert w[2] >> 16 == 0x3C03 and w[3] >> 16 == 0x2463
    bss_start = hi_lo(w[0], w[1])
    bss_end = hi_lo(w[2], w[3])
    # lui gp,hi; addiu gp,gp,lo
    gp = None
    for i in range(64):
        a, b = word(pc0 + 4 * i), word(pc0 + 4 * i + 4)
        if a >> 16 == 0x3C1C and b >> 16 == 0x279C:
            gp = hi_lo(a, b)
            break
    assert gp is not None, "no $gp set in crt0"
    # the end of the code: the last `jr ra` (and its delay slot) before the
    # first long run of zero words after the entry
    zero_run = None
    run = 0
    for i in range((pc0 - t_addr) // 4, len(words)):
        run = run + 1 if words[i] == 0 else 0
        if run == 0x400:
            zero_run = t_addr + 4 * (i - run + 1)
            break
    text_end = None
    for i in range((zero_run - t_addr) // 4 - 1, 0, -1):
        if words[i] == JR_RA:
            text_end = t_addr + 4 * (i + 2)
            break
    # Words in the code that aren't code: Psy-Q's library stamps, 8 bytes
    # at the start of some objects' .text: "Ps" (0x50 0x73), the library's
    # number, a date and the version, `36` then `10`/`20` (docs/LIBRARIES.md,
    # "The stamps").  Two of the three decode as a j/jal out of RAM, LIBAPI's
    # as a branch; LIBGTE's is copied elsewhere at run time.
    data_in_text = []
    for i in range((pc0 - t_addr) // 4, (text_end - t_addr) // 4):
        if words[i] & 0xFFFF == 0x7350 and (words[i + 1] >> 16) & 0xFF == 0x36:
            data_in_text.append(t_addr + 4 * i)
    image_end = t_addr + t_size
    assert all(x == 0 for x in words[(bss_start - t_addr) // 4:]), "the image's tail isn't zero"
    return {
        "exe": EXE[v],
        "t_addr": t_addr,
        "t_size": t_size,
        "entry": pc0,
        "rodata": t_addr,
        "text": pc0,
        "text_end": text_end,
        "data_in_text": data_in_text,
        "sdata": gp,
        "gp": gp,
        "bss_start": bss_start,
        "bss_end": bss_end,
        "image_end": image_end,
    }


SECTIONS = ("rdata", "data", "sdata", "sbss", "bss")
SPLAT_TYPE = {"rdata": "rodata", "data": "data", "sdata": "sdata", "sbss": "sbss", "bss": "bss"}


def objects_path(v):
    return os.path.join(ROOT, f"objects.{v}.txt")


def read_objects(v):
    """objects.<v>.txt (tools/objects.py writes it): [(name, text start,
    {section: start})] in text order, or None if it isn't there."""
    p = objects_path(v)
    if not os.path.exists(p):
        return None
    out = []
    with open(p) as f:
        for line in f:
            cols = line.split("#", 1)[0].split()
            if not cols:
                continue
            assert len(cols) == 2 + len(SECTIONS), f"{p}: {line!r}"
            starts = {s: int(x, 16) for s, x in zip(SECTIONS, cols[2:]) if x != "-"}
            out.append((cols[0], int(cols[1], 16) if cols[1] != "-" else None, starts))
    return out


def subsegments(a, objs):
    """splat's subsegments: each object's text (split around the data in
    the libraries' code), then each section's pieces, each named after the
    object whose part it starts."""
    off = lambda addr: addr - a["t_addr"] + 0x800  # noqa: E731
    texts = [(t, name) for name, t, _ in objs if t is not None]
    assert texts[0][0] == a["text"], "the first object isn't at the entry"
    assert all(x[0] < y[0] for x, y in zip(texts, texts[1:])), "text starts out of order"
    pieces = {s: sorted((st[s], name) for name, _, st in objs if s in st) for s in SECTIONS}
    starts = {"rdata": a["rodata"], "data": a["text_end"], "sdata": a["sdata"], "sbss": a["bss_start"]}
    for s, start in starts.items():
        assert pieces[s] and pieces[s][0][0] == start, f"{s}: the first piece isn't at the section's start"
    for s in SECTIONS:
        assert all(x[0] < y[0] for x, y in zip(pieces[s], pieces[s][1:])), f"{s}: two pieces start together"
    lines = []
    for addr, name in pieces["rdata"]:
        lines.append(f"[0x{off(addr):X}, rodata, {name}]")
    bounds = [t for t, _ in texts] + [a["text_end"]]
    for (t, name), end in zip(texts, bounds[1:]):
        stamps = [x for x in a["data_in_text"] if t <= x < end]
        if t not in stamps:
            lines.append(f"[0x{off(t):X}, asm, {name}]")
        for x in stamps:
            # a library's stamp starts its object (docs/LIBRARIES.md)
            if x == t:
                lines.append(f"[0x{off(x):X}, textbin, {name}_stamp]  # data, not code")
                lines.append(f"[0x{off(x + 8):X}, asm, {name}]")
            else:
                lines.append(f"[0x{off(x):X}, textbin, {name}_{x:08X}]  # data, not code")
                lines.append(f"[0x{off(x + 8):X}, asm, {name}_{x + 8:08X}]")
    for s in ("data", "sdata"):
        for addr, name in pieces[s]:
            lines.append(f"[0x{off(addr):X}, {SPLAT_TYPE[s]}, {name}]")
    for s in ("sbss", "bss"):
        for addr, name in pieces[s]:
            lines.append(f"{{ type: {SPLAT_TYPE[s]}, vram: 0x{addr:08X}, name: {name} }}")
    return lines


def config(v):
    a = analyse(v)
    off = lambda addr: addr - a["t_addr"] + 0x800  # noqa: E731
    objs = read_objects(v)
    if objs:
        subs = "\n".join("      - " + x for x in subsegments(a, objs))
    else:
        # no objects.<v>.txt: one piece per section
        text = f"      - [0x{off(a['text']):X}, asm, text]\n"
        for addr in a["data_in_text"]:
            text += f"      - [0x{off(addr):X}, textbin, text_{addr:08X}]  # data, not code\n"
            text += f"      - [0x{off(addr + 8):X}, asm, text_{addr + 8:08X}]\n"
        subs = (f"      - [0x{off(a['rodata']):X}, rodata, rodata]\n"
                + text
                + f"      - [0x{off(a['text_end']):X}, data, data]\n"
                + f"      - [0x{off(a['sdata']):X}, sdata, sdata]\n"
                + f"      - {{ start: 0x{off(a['bss_start']):X}, type: bss, vram: 0x{a['bss_start']:08X} }}")
    lines = f"""\
# Generated by tools/layout.py from {a['exe']}: don't edit, change the tool.
name: Steel Reign ({v})
sha1: {sha1_of_exe(v)}
options:
  basename: {BASENAME}.{v}
  platform: psx
  compiler: GCC
  base_path: .
  target_path: assets/disc/files/{a['exe']}
  build_path: build/{v}
  asm_path: asm
  src_path: src
  asset_path: assets/exe
  ld_script_path: {BASENAME}.{v}.ld
  symbol_addrs_path:
    - symbol_addrs.{v}.txt
  undefined_funcs_auto_path: undefined_funcs_auto.{v}.txt
  undefined_syms_auto_path: undefined_syms_auto.{v}.txt
  section_order: [".rodata", ".text", ".data", ".sdata", ".sbss", ".bss"]
  gp_value: 0x{a['gp']:08X}
  ld_gp_expression: main_SDATA_START  # $gp is .sdata's start
  find_file_boundaries: False
  use_legacy_include_asm: False
  migrate_rodata_to_functions: False
  asm_jtbl_label_macro: jlabel
  asm_data_macro: dlabel
  asm_function_macro: glabel
  symbol_name_format: $VRAM
  subalign: 4
  ld_align_segment_vram_end: False
  ld_align_section_vram_end: False
  ld_bss_is_noload: True
  string_encoding: ASCII
  data_string_encoding: ASCII
  rodata_string_guesser_level: 2
  data_string_guesser_level: 2
  disasm_unknown: True
  generate_asm_macros_files: True
segments:
  - name: header
    type: header
    start: 0x0
  - name: main
    type: code
    start: 0x800
    vram: 0x{a['t_addr']:08X}
    bss_size: 0x{a['bss_end'] - a['bss_start']:X}
    subsegments:
{subs}
  - [0x{off(a['bss_start']):X}]
# The image runs 0x{a['image_end'] - a['bss_start']:X} bytes of zeros past the bss start
# (tools/psxexe.py writes them).
exe:
  tail: 0x{a['image_end'] - a['bss_start']:X}
  size: 0x{a['t_size']:X}
"""
    return lines


def sha1_of_exe(v):
    import hashlib
    return hashlib.sha1(exe_bytes(v)).hexdigest()


def main():
    args = sys.argv[1:]
    mode = None
    if args and args[0].startswith("--"):
        mode = args.pop(0)
    v = args[0]
    out = os.path.join(ROOT, f"{BASENAME}.{v}.yaml")
    if mode == "--info":
        for k, x in analyse(v).items():
            if isinstance(x, list):
                x = " ".join(f"{y:#010x}" for y in x)
            print(f"{k:10} {x:#010x}" if isinstance(x, int) else f"{k:10} {x}")
        return
    text = config(v)
    if mode == "--check":
        with open(out) as f:
            if f.read() != text:
                sys.exit(f"{out} is out of date: run tools/layout.py {v}")
        return
    with open(out, "w") as f:
        f.write(text)


if __name__ == "__main__":
    main()
