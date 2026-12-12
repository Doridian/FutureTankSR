#!/usr/bin/env python3
"""One definition per struct: tools/structs.py [--check] [-l]

Many agents write C at once, so a struct the game shares must be defined
in one place: include/game/<topic>.h, or the owning object's
include/<object>.h (docs/DECOMPILING.md, "Headers").  This finds every
`struct NAME {` and `typedef struct NAME {` in include/ and src/ and
fails (--check) when:

- a struct name is defined in more than one place;
- a struct defined in include/ has no SIZE_CHECK(NAME, size) after it
  (the layout is part of the definition: the check is what catches a field
  that moved);
- the headers don't compile together: every header under include/ is
  included into one file and compiled with the game's compiler (cc1, -G8),
  so conflicting declarations, two typedefs of a name and failed
  SIZE_CHECKs show up here, not only in the objects that include them.

-l lists the structs and where they are.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEF = re.compile(r"^\s*(?:typedef\s+)?struct\s+(\w+)\s*\{", re.M)
SIZE = re.compile(r"SIZE_CHECK\(\s*(\w+)\s*,")


def files():
    for top in ("include", "src"):
        for d, _, fs in os.walk(os.path.join(ROOT, top)):
            for f in sorted(fs):
                if f.endswith((".h", ".c")):
                    yield os.path.join(d, f)


def compile_headers():
    hdrs = sorted(os.path.relpath(p, os.path.join(ROOT, "include")) for p in files()
                  if p.endswith(".h") and p.startswith(os.path.join(ROOT, "include")))
    text = '#include "common.h"\n' + "".join(f'#include "{h}"\n' for h in hdrs if h != "common.h")
    os.makedirs(os.path.join(ROOT, "build"), exist_ok=True)
    src = os.path.join(ROOT, "build", "structs_check.c")
    with open(src, "w") as f:
        f.write(text)
    cpp = subprocess.run(["cpp", "-P", "-undef", "-nostdinc", "-I", "include", "-I", "src", "-DVERSION_US=1", src],
                         cwd=ROOT, capture_output=True, text=True)
    if cpp.returncode:
        return cpp.stderr
    cc = subprocess.run([os.path.join(ROOT, "tools", "gcc", "2.7.2", "cc1"), "-quiet", "-G8", "-O2", "-o", "/dev/null"],
                        input=cpp.stdout, cwd=ROOT, capture_output=True, text=True)
    errs = [line for line in cc.stderr.splitlines() if "conflicting types for built-in" not in line]
    return "\n".join(errs) if cc.returncode or any("error" in e for e in errs) else ""


def without_port(text):
    """text with the port's branches (#ifdef TARGET_PC, #elif
    defined(TARGET_PC)) blanked: the port's own definition of a struct is
    the same struct's other side, not a second one"""
    out = []
    stack = []  # per #if level: whether its current branch is the port's
    port = re.compile(r"^\s*#\s*(ifdef\s+TARGET_PC\b|(el)?if\s+defined\s*\(?\s*TARGET_PC\b)")
    for line in text.split("\n"):
        d = re.match(r"^\s*#\s*(\w+)", line)
        kw = d.group(1) if d else ""
        if kw in ("if", "ifdef", "ifndef"):
            stack.append(bool(port.match(line)))
        elif kw == "elif" and stack:
            stack[-1] = bool(port.match(line))
        elif kw == "else" and stack:
            stack[-1] = False
        elif kw == "endif" and stack:
            stack.pop()
            out.append(line)
            continue
        out.append("" if any(stack) and kw not in ("if", "ifdef", "ifndef", "elif", "else") else line)
    return "\n".join(out)


def main():
    check = "--check" in sys.argv
    where = {}
    sized = set()
    for p in files():
        text = without_port(open(p).read())
        rel = os.path.relpath(p, ROOT)
        for m in DEF.finditer(text):
            line = text.count("\n", 0, m.start()) + 1
            where.setdefault(m.group(1), []).append(f"{rel}:{line}")
        sized |= set(SIZE.findall(text))
    bad = []
    for name, places in sorted(where.items()):
        if len(places) > 1:
            bad.append(f"struct {name} defined {len(places)} times: {', '.join(places)}")
        if places[0].startswith("include/") and not places[0].startswith("include/psyq/") and name not in sized:
            bad.append(f"struct {name} ({places[0]}) has no SIZE_CHECK")
    err = compile_headers()
    if err:
        bad.append("include/'s headers don't compile together:\n" + err)
    if "-l" in sys.argv:
        for name, places in sorted(where.items()):
            print(f"{name:28} {' '.join(places)}")
    if bad:
        print("\n".join(bad), file=sys.stderr)
        if check:
            sys.exit(1)
    elif check:
        print(f"structs: {len(where)} structs, each defined once; headers compile together")


if __name__ == "__main__":
    main()
