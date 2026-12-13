#!/usr/bin/env python3
"""FutureTankSR: the libraries' sections on WebAssembly, for rollback.

    wasm_sections.py COMPILER ARGS...     (CMake's C_COMPILER_LAUNCHER)

In a -DPORT_ROLLBACK=ON build every file of the libraries the game calls
includes port/include/lib_sections.h, whose `#pragma clang section` puts
their variables in the sections sr_ldata and sr_lbss, so that a snapshot
(port/host/rollback.c) takes them between __start_ and __stop_ symbols.
clang's WebAssembly backend ignores the pragma (it reads only a variable's
own section attribute: the pragma's variables end up in a data segment
with no name).  So for those files this launcher has the compiler write
LLVM's IR instead of the object, gives each variable the pragma marked
(the "data-section" and "bss-section" of its attribute group) that section
explicitly, as ELF's backend would choose it (zero: bss), and compiles the
IR to the object asked for.  wasm-ld then makes the __start_ and __stop_
symbols as ELF's linkers do, and leaves the zeros out of the module.
"""
import os
import re
import subprocess
import sys

GLOBAL = re.compile(r'^(@[^ ]+) = (?P<link>[^"=]*?)\bglobal (?P<rest>.*?)(?P<attrs>(?: #\d+)*)$')
ATTRS = re.compile(r'^attributes (#\d+) = \{ (.*) \}$')
SECTION = re.compile(r'"(data|bss)-section"="([^"]*)"')
ZERO = re.compile(r' (zeroinitializer|null|0|0\.000000e\+00|false)$')


def rewrite(ir):
    groups = {}
    for line in ir.splitlines():
        m = ATTRS.match(line)
        if m:
            groups[m.group(1)] = dict(SECTION.findall(m.group(2)))
    out = []
    n = 0
    for line in ir.splitlines():
        m = GLOBAL.match(line)
        if m and 'external' not in m.group('link') and 'section "' not in line:
            secs = {}
            for a in m.group('attrs').split():
                secs.update(groups.get(a, {}))
            if secs:
                rest = m.group('rest')
                value = rest.split(', align ')[0]
                name = secs.get('bss' if ZERO.search(value) else 'data')
                if name:
                    if ', align ' in rest:
                        rest = rest.replace(', align ', ', section "%s", align ' % name, 1)
                    else:
                        rest += ', section "%s"' % name
                    line = '%s = %sglobal %s%s' % (m.group(1), m.group('link'), rest, m.group('attrs'))
                    n += 1
        out.append(line)
    return '\n'.join(out) + '\n', n


def main():
    cmd = sys.argv[1:]
    if '-c' not in cmd or '-o' not in cmd:
        os.execvp(cmd[0], cmd)
    i = cmd.index('-o')
    obj = cmd[i + 1]
    ll = obj + '.sections.ll'
    first = [a for a in cmd[:i] + ['-o', ll] + cmd[i + 2:] if a != '-c'] + ['-S', '-emit-llvm']
    r = subprocess.run(first)
    if r.returncode:
        return r.returncode
    with open(ll) as f:
        ir, n = rewrite(f.read())
    with open(ll, 'w') as f:
        f.write(ir)
    # (the IR to the object: the same flags but the source, the
    # dependencies' file and the warnings, which the first pass gave)
    second = [cmd[0]]
    skip = 0
    srcs = [a for a in cmd[1:] if a.endswith('.c')]
    for a in cmd[1:i] + cmd[i + 2:]:
        if skip:
            skip -= 1
            continue
        if a in ('-MF', '-MT', '-MQ', '-include', '-isystem', '-iquote', '-I', '-D', '-U'):
            skip = 1
            continue
        if a in ('-MD', '-MMD') or a in srcs or a.startswith('-W') or a == '-c':
            continue
        if a.startswith(('-D', '-I', '-U', '-std=', '-isystem')):
            continue
        second.append(a)
    second += ['-Wno-override-module', '-c', ll, '-o', obj]
    r = subprocess.run(second)
    if r.returncode == 0:
        os.unlink(ll)
    return r.returncode


if __name__ == '__main__':
    sys.exit(main())
