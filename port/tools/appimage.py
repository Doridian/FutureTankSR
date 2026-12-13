#!/usr/bin/env python3
"""The Linux package: an AppImage of a built futuretanksr (docs/PORT.md,
"Packages").

  appimage.py BUILD [--out FILE] [--linuxdeploy PATH] [--disc CUE]

BUILD is a Linux build directory with SDL (x86-64 or aarch64, not a cross
build, not sanitized).  As Fuse64's and DozerEncore's packages: linuxdeploy
puts the executable, SDL2 and libepoxy (and what they link) in an AppDir,
with the desktop entry and the icon (port/res), LICENSE, NOTICES.md, the
built-in font's OFL.txt, port/res/README.txt and BUILD/licenses (a
build with the online match's transport fetched: libdatachannel's and its
parts', and OpenSSL's where CI put it) (usr/share/doc/futuretanksr); libGL and the system's base libraries stay
the host's (linuxdeploy's exclude list).  Where the system's SDL2 is
sdl2-compat (which loads SDL3 at run time), SDL3 goes in too.  The AppImage
carries none of the disc's bytes: where the extract is here,
disc_free_check.py --disc scans the executable before linuxdeploy and the
AppDir's copy after it (its patchelf and strip rewrite it); without it (CI,
which builds from the snapshot: docs/PORT.md, "The snapshot") that is
skipped.  Started from its icon with no disc, the port asks for the
player's (port/host/discfind.c).

linuxdeploy is --linuxdeploy, $LINUXDEPLOY, linuxdeploy on the PATH, or its
continuous release, fetched once into ~/.cache/futuretanksr.  It runs
extracted (APPIMAGE_EXTRACT_AND_RUN), so no FUSE is needed to build.  The
AppImage uses the glibc of the system it was built on or a newer one: a
package for others is built on an old distribution (CI's on Ubuntu 22.04,
port/tools/ci/linux.Containerfile).

Afterwards the AppImage is run, extracted, with --help, --version (which
names the transport), --net-selftest where the build has the transport (a
data channel between two peers in the process: ICE, DTLS, SCTP), and with
--disc headless for 600 frames.  The output is
BUILD/futuretanksr-<version>-<arch>.AppImage unless --out says otherwise.
After Fuse64's port/tools/appimage.py (the same author's, AGPL-3.0).
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
ROOT = os.path.dirname(PORT)
RELEASES = "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/"
EXE_NAMES = {"us": "SCUS_949.02", "eu": "SCES_010.23"}


def cache_value(build, key):
    try:
        for line in open(os.path.join(build, "CMakeCache.txt")):
            m = re.match(r"%s:\w+=(.*)$" % re.escape(key), line.strip())
            if m:
                return m.group(1)
    except OSError:
        pass
    return None


def elf_arch(path):
    with open(path, "rb") as f:
        h = f.read(20)
    if h[:4] != b"\x7fELF":
        return None
    machine = int.from_bytes(h[18:20], "little" if h[5] == 1 else "big")
    return {62: "x86_64", 183: "aarch64"}.get(machine)


def needed(path):
    """{soname: path} of what the executable loads (ldd)."""
    out = subprocess.run(["ldd", path], capture_output=True, text=True).stdout
    libs = {}
    for line in out.splitlines():
        m = re.match(r"\s*(\S+) => (\S+)", line)
        if m:
            libs[m.group(1)] = m.group(2)
    return libs


def disc_free(path, version):
    exe = os.path.join(ROOT, "assets", "disc", "files", EXE_NAMES[version])
    if not os.path.exists(exe):
        print("appimage: no extract of %s here, so no disc_free_check.py --disc on %s" % (version, path))
        return
    r = subprocess.run([sys.executable, os.path.join(HERE, "disc_free_check.py"), "--version", version, "--disc",
                        path], capture_output=True, text=True)
    print("appimage: " + (r.stdout.splitlines() or [""])[0])
    if r.returncode:
        sys.exit("appimage: %s carries the disc's bytes:\n%s%s" % (path, r.stdout, r.stderr))


def linuxdeploy(arg, arch):
    for p in (arg, os.environ.get("LINUXDEPLOY"), shutil.which("linuxdeploy")):
        if p:
            return p
    cache = os.path.join(os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"), "futuretanksr")
    path = os.path.join(cache, "linuxdeploy-%s.AppImage" % arch)
    if not os.path.exists(path):
        os.makedirs(cache, exist_ok=True)
        url = RELEASES + "linuxdeploy-%s.AppImage" % arch
        print("appimage: fetching %s" % url)
        with urllib.request.urlopen(url, timeout=120) as r, open(path + ".part", "wb") as f:
            shutil.copyfileobj(r, f)
        os.chmod(path + ".part", 0o755)
        os.replace(path + ".part", path)
    return path


def run(cmd, **kw):
    """subprocess.run, for an AppImage too where binfmt_misc hands AppImages
    to a runner that isn't there (a container on a host with appimage-run:
    the kernel's ENOENT): then a copy without the magic bytes (b"AI\\x02" at
    8), which the kernel runs as the ELF it is."""
    try:
        return subprocess.run(cmd, **kw)
    except FileNotFoundError:
        if not os.path.exists(cmd[0]):
            raise
        plain = os.path.join(tempfile.mkdtemp(prefix="futuretanksr-appimage-"), os.path.basename(cmd[0]))
        shutil.copy(cmd[0], plain)
        with open(plain, "r+b") as f:
            f.seek(8)
            f.write(b"\0\0\0")
        return subprocess.run([plain] + cmd[1:], **kw)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("build")
    ap.add_argument("--out", help="the AppImage (default BUILD/futuretanksr-<version>-<arch>.AppImage)")
    ap.add_argument("--linuxdeploy", help="linuxdeploy (default: $LINUXDEPLOY, the PATH's, or fetched)")
    ap.add_argument("--disc", help="a disc image (.cue) of the build's version, to try the package with")
    a = ap.parse_args()
    build = os.path.abspath(a.build)
    exe = os.path.join(build, "futuretanksr")
    version = cache_value(build, "PORT_VERSION") or "us"
    arch = elf_arch(exe) if os.path.exists(exe) else None
    if arch is None:
        sys.exit("appimage: %s isn't a Linux x86-64 or aarch64 futuretanksr" % exe)
    if cache_value(build, "CMAKE_CROSSCOMPILING") == "ON":
        sys.exit("appimage: %s is a cross build" % build)
    if cache_value(build, "PORT_SANITIZE") in ("ON", "TRUE", "1") or \
            cache_value(build, "PORT_STATE_SECTIONS") in ("ON", "TRUE", "1"):
        sys.exit("appimage: %s is a checking build (PORT_SANITIZE, PORT_STATE_SECTIONS)" % build)
    libs = needed(exe)
    if not any(k.startswith("libSDL2") for k in libs):
        sys.exit("appimage: %s has no SDL2 (a headless build)" % exe)
    if not any(k.startswith("libepoxy") for k in libs):
        sys.exit("appimage: %s has no libepoxy (no GL renderer)" % exe)
    disc_free(exe, version)

    out = os.path.abspath(a.out or os.path.join(build, "futuretanksr-%s-%s.AppImage" % (version, arch)))
    work = os.path.join(build, "appimage")
    shutil.rmtree(work, ignore_errors=True)
    appdir = os.path.join(work, "AppDir")
    doc = os.path.join(appdir, "usr/share/doc/futuretanksr")
    os.makedirs(doc)
    for f in ("LICENSE", "NOTICES.md", "port/fonts/OFL.txt", "port/res/README.txt"):
        shutil.copy(os.path.join(ROOT, f), doc)
    lic = os.path.join(build, "licenses")
    if os.path.isdir(lic):
        for f in sorted(os.listdir(lic)):
            shutil.copy(os.path.join(lic, f), doc)
    cmd = [linuxdeploy(a.linuxdeploy, arch), "--appdir", appdir, "-e", exe,
           "-d", os.path.join(PORT, "res/futuretanksr.desktop"), "-i", os.path.join(PORT, "res/futuretanksr.png"),
           "--output", "appimage"]
    # sdl2-compat loads SDL3 by name (dlopen), which ldd doesn't see
    sdl2 = next(v for k, v in libs.items() if k.startswith("libSDL2"))
    if b"libSDL3.so" in open(sdl2, "rb").read():
        sdl3 = [p for p in (os.path.join(os.path.dirname(sdl2), "libSDL3.so.0"),) if os.path.exists(p)]
        if not sdl3:
            sys.exit("appimage: %s is sdl2-compat, and there is no libSDL3.so.0 beside it" % sdl2)
        cmd += ["--library", sdl3[0]]
    env = dict(os.environ, APPIMAGE_EXTRACT_AND_RUN="1", LDAI_OUTPUT=out, ARCH=arch)
    if os.path.exists(out):
        os.remove(out)
    print("appimage: " + " ".join(cmd))
    r = run(cmd, cwd=work, env=env, capture_output=True, text=True, timeout=600)
    with open(os.path.join(work, "linuxdeploy.log"), "w") as f:
        f.write(r.stdout + r.stderr)
    if r.returncode or not os.path.exists(out):
        sys.exit("appimage: linuxdeploy failed (%s):\n%s" % (os.path.join(work, "linuxdeploy.log"),
                                                             (r.stdout + r.stderr)[-3000:]))
    disc_free(os.path.join(appdir, "usr/bin/futuretanksr"), version)

    # what went in, and that it starts
    lib = os.path.join(appdir, "usr/lib")
    print("appimage: libraries: " + " ".join(sorted(os.listdir(lib))) if os.path.isdir(lib) else "")
    env = dict(os.environ, APPIMAGE_EXTRACT_AND_RUN="1", SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
    tmp = tempfile.mkdtemp(prefix="futuretanksr-appimage-")
    try:
        r = run([out, "--help"], capture_output=True, text=True, env=env, cwd=tmp, timeout=120)
        if "usage:" not in r.stdout + r.stderr:
            sys.exit("appimage: %s --help:\n%s%s" % (out, r.stdout, r.stderr))
        r = run([out, "--version"], capture_output=True, text=True, env=env, cwd=tmp, timeout=120)
        print("appimage: --version: " + r.stdout.strip().replace("\n", "; "))
        rtc = cache_value(build, "PORT_NETPLAY_RTC") == "ON"
        if rtc != ("online matches (--netplay): none" not in r.stdout):
            sys.exit("appimage: %s --version doesn't say what the build has (the transport: %s)" % (out, rtc))
        if rtc:
            r = run([out, "--net-selftest"], capture_output=True, text=True, env=env, cwd=tmp, timeout=120)
            if r.returncode:
                sys.exit("appimage: %s --net-selftest: exit %d\n%s" % (out, r.returncode, r.stderr[-2000:]))
            print("appimage: --net-selftest: " + r.stderr.strip().splitlines()[-1])
        if a.disc:
            r = run([out, "--headless", "--frames", "600", "-q", os.path.abspath(a.disc)],
                    capture_output=True, text=True, env=env, cwd=tmp, timeout=300)
            if r.returncode:
                sys.exit("appimage: %s with %s: exit %d\n%s" % (out, a.disc, r.returncode, r.stderr[-2000:]))
            print("appimage: ran 600 frames with %s" % a.disc)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print("appimage: %s (%d bytes)" % (out, os.path.getsize(out)))


if __name__ == "__main__":
    main()
