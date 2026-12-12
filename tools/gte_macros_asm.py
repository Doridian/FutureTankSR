#!/usr/bin/env python3
"""include/psyq/gte.h's PlayStation macros, each assembled on its own, for
tools/src/gte_macros_check.c to run against the port's functions
(port/gte/gte_macros.c).

    gte_macros_asm.py GTE_H OUT_PREFIX [AS]

Reads the macros of GTE_H's PlayStation branch (the inline asm's strings,
GTE_COMMAND's words, and the macros that are another macro), writes
OUT_PREFIX.s with one routine per macro (its instructions, the arguments in
$a0-$a2, then jr $ra), assembles it with AS (mips-linux-gnu-as), and writes
OUT_PREFIX.bin (the code, at offset 0) and OUT_PREFIX.txt ("name offset"
per macro, name without "gte_")."""
import os
import re
import subprocess
import sys


def macros(text):
    start = text.index("#if !defined(M2CTX) && !defined(TARGET_PC)")
    # (to the next branch: the port's, then M2CTX's)
    end = start + re.compile(r"^#(elif|else)\b", re.M).search(text, start).start() - start
    text = text[start:end].replace("\\\n", " ")
    out = {}
    for m in re.finditer(r"^#define\s+(gte_\w+)\(([^)]*)\)\s*(.*)$", text, re.M):
        name, body = m.group(1), m.group(3)
        body = re.sub(r"/\*.*?\*/", "", body).strip()
        cmd = re.match(r"GTE_COMMAND\((0x[0-9A-Fa-f]+)\)$", body)
        alias = re.match(r"(gte_\w+)\(\w+\)$", body)
        if cmd:
            out[name] = ["nop", "nop", ".word " + cmd.group(1)]
        elif alias:
            out[name] = alias.group(1)
        elif body.startswith("__asm__"):
            strings = re.match(r'__asm__\s+volatile\(((?:\s*"(?:[^"\\]|\\.)*")+)', body)
            asm = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', strings.group(1)))
            asm = asm.replace("\\n", "\n").replace("\\t", " ")
            for i, r in enumerate(("$4", "$5", "$6")):
                asm = asm.replace("%" + str(i), r)
            out[name] = [line.strip() for line in asm.split("\n") if line.strip()]
        else:
            sys.exit(f"gte_macros_asm: {name}: no asm, command or alias: {body!r}")
    for name, v in list(out.items()):
        while isinstance(v, str):
            v = out[v]
        out[name] = v
    return out


def main():
    gte_h, prefix = sys.argv[1], sys.argv[2]
    as_ = sys.argv[3] if len(sys.argv) > 3 else "mips-linux-gnu-as"
    ms = macros(open(gte_h).read())
    lines = [".set noreorder", ".set noat", ".text"]
    for name, body in ms.items():
        lines += [f"m_{name[4:]}:"] + ["    " + b for b in body] + ["    jr $31", "    nop"]
    open(prefix + ".s", "w").write("\n".join(lines) + "\n")
    subprocess.run([as_, "-EL", "-march=r3000", "-mabi=32", "-G0", "-o", prefix + ".o", prefix + ".s"],
                   check=True)
    objcopy = as_[:-2] + "objcopy"
    nm = as_[:-2] + "nm"
    subprocess.run([objcopy, "-O", "binary", "-j", ".text", prefix + ".o", prefix + ".bin"], check=True)
    syms = subprocess.run([nm, prefix + ".o"], check=True, capture_output=True, text=True).stdout
    with open(prefix + ".txt", "w") as f:
        for line in syms.split("\n"):
            parts = line.split()
            if len(parts) == 3 and parts[2].startswith("m_"):
                f.write(f"{parts[2][2:]} {int(parts[0], 16)}\n")
    os.remove(prefix + ".o")


if __name__ == "__main__":
    main()
