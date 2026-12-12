#!/usr/bin/env python3
"""The disc-free build's snapshot (port/snapshot/<v>, committed): what the
port's build otherwise reads of the extract and the PlayStation build,
without a byte of the game's, so that the port builds from the repository
alone (docs/PORT.md, "The snapshot"; after Fuse64's).

    port/tools/snapshot.py [--version V] [--no-wasm]     write it (make VERSION=V port-snapshot)
    port/tools/snapshot.py --check [--wasm]              check it (make port-snapshot-check)

The port's build reads two things outside the repository, both through
port/tools/exe_data.py: build/<v>/sr.<v>.elf's symbols and the executable
(assets/disc/files/).  The snapshot has, for each version:

  symbols.txt   the link's symbols as exe_data.py keeps them: name,
                address, size, code or data (the names are
                symbol_addrs.<v>.txt's and the asm's labels)
  exe.json      exe_data.py's answers from the executable's bytes: for each
                variable it considers (its offset and size in the file)
                whether its bytes are all zeros; the word at each pointer it
                resolves (an address, or NULL); the runs the host fills from
                the player's disc and their FNV-1a checksum (one 32-bit sum
                of 85 KB: it tells this executable from another and says
                nothing of a value)

Writing it needs the version's extract and build (make VERSION=V extract &&
make VERSION=V).  It runs exe_data.py from them with --record for the host's
clang and for emcc (wasm32: the other pointer size; $EMSDK's emcc, or the
PATH's), checks the two read the same, writes the files and runs
disc_free_check.py on them (their format, and a scan for the disc's bytes).

--check (port-snapshot-check, in layout-check): for each version with a
snapshot, exe_data.py from the snapshot with --strict (no extract needed:
it fails when the C asks for a fact the snapshot hasn't or no longer asks
for one it has, i.e. when src/ changed the data the snapshot covers); and
for the version the tree is extracted and built for, the snapshot written
again from the extract is the same files, and the generated C (gen/tu/*.c,
exe_fill.c, port_aliases.h) is the same from either (--wasm: for emcc too).
"""
import argparse
import filecmp
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
VERSIONS = ('us', 'eu')
FILES = ('symbols.txt', 'exe.json')


def die(msg):
    sys.exit('snapshot.py: ' + msg)


def emcc():
    if os.environ.get('EMSDK'):
        p = os.path.join(os.environ['EMSDK'], 'upstream', 'emscripten', 'emcc')
        if os.path.exists(p):
            return p
    return shutil.which('emcc')


def exe_data(v, gen, clang, extra):
    if os.path.isdir(gen):
        shutil.rmtree(gen)
    cmd = [sys.executable, os.path.join(HERE, 'exe_data.py'), '--root', ROOT, '--version', v, '--gen', gen,
           '--clang', clang, '--port-include', os.path.join(ROOT, 'port', 'include'),
           '--port-include', os.path.join(ROOT, 'port', 'gte')] + extra
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if r.returncode:
        sys.stdout.write(r.stdout)
        die('exe_data.py failed for %s (%s):\n%s' % (v, os.path.basename(clang), r.stderr.strip()))
    return r.stdout.strip().splitlines()[-1]


def gen_files(gen):
    """the generated C the port compiles (not exe_data.py's probes)"""
    out = ['exe_fill.c', 'port_aliases.h']
    out += sorted(os.path.join('tu', f) for f in os.listdir(os.path.join(gen, 'tu'))
                  if f.endswith('.c') and f.count('.') == 1)
    return out


def same_gen(a, b):
    fa, fb = gen_files(a), gen_files(b)
    if fa != fb:
        return 'different files: %s' % sorted(set(fa) ^ set(fb))
    for f in fa:
        if not filecmp.cmp(os.path.join(a, f), os.path.join(b, f), shallow=False):
            return '%s differs' % f
    return None


def extracted():
    p = os.path.join(ROOT, '.version')
    return open(p).read().strip() if os.path.exists(p) else None


def nm():
    return shutil.which('llvm-nm') or shutil.which('nm') or die('no nm')


def write(v, wasm):
    if extracted() != v:
        die('the tree isn\'t extracted for %s: make VERSION=%s extract && make VERSION=%s first' % (v, v, v))
    if not os.path.exists(os.path.join(ROOT, 'build', v, 'sr.%s.elf' % v)):
        die('no build/%s/sr.%s.elf: make VERSION=%s first' % (v, v, v))
    work = os.path.join(ROOT, 'build', 'snapshot', v)
    hosts = [('clang', shutil.which('clang') or die('no clang'))]
    if wasm:
        e = emcc()
        if not e:
            die('no emcc ($EMSDK, or the PATH): the wasm32 build reads the executable too (--no-wasm skips it)')
        hosts.append(('wasm32', e))
    recs = []
    for name, cc in hosts:
        rec = os.path.join(work, name, 'record')
        if os.path.isdir(rec):
            shutil.rmtree(rec)
        print('snapshot.py: %s, %s: %s' % (v, name, exe_data(v, os.path.join(work, name, 'gen'), cc,
                                                               ['--nm', nm(), '--record', rec])))
        recs.append((name, rec))
    for name, rec in recs[1:]:
        for f in FILES:
            if not filecmp.cmp(os.path.join(recs[0][1], f), os.path.join(rec, f), shallow=False):
                die('%s\'s %s isn\'t %s\'s: the hosts read the executable differently' % (name, f, recs[0][0]))
    dst = os.path.join(ROOT, 'port', 'snapshot', v)
    os.makedirs(dst, exist_ok=True)
    for f in os.listdir(dst):
        if f not in FILES:
            os.remove(os.path.join(dst, f))
    for f in FILES:
        shutil.copyfile(os.path.join(recs[0][1], f), os.path.join(dst, f))
    total = sum(os.path.getsize(os.path.join(dst, f)) for f in FILES)
    print('snapshot.py: port/snapshot/%s: %d files, %d bytes' % (v, len(FILES), total))
    r = subprocess.run([sys.executable, os.path.join(HERE, 'disc_free_check.py'), '--version', v,
                        '--snapshot', dst, '--disc', dst], cwd=ROOT)
    if r.returncode:
        die('port/snapshot/%s holds the disc\'s data' % v)


def check(wasm):
    hosts = [('clang', shutil.which('clang') or die('no clang'))]
    if wasm:
        hosts.append(('wasm32', emcc() or die('no emcc ($EMSDK, or the PATH)')))
    tree = extracted()
    checked = 0
    for v in VERSIONS:
        snap = os.path.join(ROOT, 'port', 'snapshot', v)
        if not os.path.isdir(snap):
            continue
        checked += 1
        work = os.path.join(ROOT, 'build', 'snapshot', v)
        for name, cc in hosts:
            gs = os.path.join(work, name, 'from-snapshot')
            out = exe_data(v, gs, cc, ['--snapshot', snap, '--strict'])
            print('snapshot.py: %s, %s, from the snapshot: %s' % (v, name, out))
            if tree != v or not os.path.exists(os.path.join(ROOT, 'build', v, 'sr.%s.elf' % v)):
                continue
            ge = os.path.join(work, name, 'from-extract')
            rec = os.path.join(work, name, 'record')
            if os.path.isdir(rec):
                shutil.rmtree(rec)
            exe_data(v, ge, cc, ['--nm', nm(), '--record', rec])
            for f in FILES:
                if not filecmp.cmp(os.path.join(rec, f), os.path.join(snap, f), shallow=False):
                    die('port/snapshot/%s/%s isn\'t what the extract gives now: the C\'s data or the link '
                        'changed; make VERSION=%s port-snapshot (docs/PORT.md, "The snapshot")' % (v, f, v))
            diff = same_gen(ge, gs)
            if diff:
                die('%s, %s: the generated C from the snapshot isn\'t the extract\'s: %s' % (v, name, diff))
            print('snapshot.py: %s, %s: the snapshot is current, and the generated C (%d files) the same '
                  'from either' % (v, name, len(gen_files(ge))))
    if not checked:
        die('no snapshot in port/snapshot/')


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--version', default='us', choices=VERSIONS)
    ap.add_argument('--no-wasm', action='store_true', help='write it from the host\'s clang alone')
    ap.add_argument('--check', action='store_true', help='check the snapshots (no extract needed)')
    ap.add_argument('--wasm', action='store_true', help='--check: with emcc too')
    a = ap.parse_args()
    sys.stdout.reconfigure(line_buffering=True)
    if a.check:
        check(a.wasm)
    else:
        write(a.version, not a.no_wasm)


if __name__ == '__main__':
    main()
