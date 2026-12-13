#!/usr/bin/env python3
"""The port's memory cards against the emulator's: a game saved in one is
loaded in the other, both ways (docs/PORT.md, "Memory cards").

    tools/card_check.py VERSION [--port build/port/futuretanksr] [--keep DIR]

1. The port, from a blank card file, plays tools/inputs/save.<v>.txt; the
   mission is won at the script's frame (gdb sets D_801F8548 5 and
   D_801F8544 14, what the level script's "won" opcode does); the game
   saves on the card.
2. The emulator (tools/src/psx_run.c, PCSX-ReARMed, its HLE BIOS unless
   $PSX_BIOS) does the same from its own blank card ($PSX_RUN_POKE wins).
3. The two cards' directories (frames 0-15) and the save file's header
   (its title and icon, 0x200 bytes) must be the same bytes; the saved
   games (the mission's state when it was won) may differ, and frame 63
   (_card_clear's write: the kernel's RAM on the PlayStation, untouched by
   the port) is left out.
4. Each loads the other's card with tools/inputs/load.<v>.txt: the saved
   game's level (D_801014A4.unk2C, from main RAM in the emulator, gdb in
   the port) must be the one saved.
5. The port alone, the save script with its pokes as #poke lines, the
   cards changed while running (--card-event, cards.c) and timed
   (--card-timing, libcard.c): slot 1's card taken out before the save
   (the game says NO MEMORY CARD: nothing saved), taken out and put back
   (saved: the game sees the new card), the slots swapped with the card in
   slot 2 (saved on it), and the save with the card's time (the same
   directory and file header as without, the game's frames later).

Needs the port built for VERSION, gdb, and psx_run with its core (make
build/tools/psx_run).  The cards and screens are kept with --keep.
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CUES = {"us": "disc/us/Steel Reign (USA).cue", "eu": "disc/eu/Steel Reign (Europe).cue"}
# the frame the mission is won at, the save run's length, the load run's
# (tools/inputs/save.<v>.txt's and load.<v>.txt's)
FRAMES = {"us": (2500, 4300, 1800), "eu": (2200, 4000, 2000)}
CARD = 128 * 1024


def symbols(version):
    """the link map's addresses of the variables the check reads and sets"""
    want = {"D_801F8544", "D_801F8548", "D_801014A4"}
    found = {}
    with open(os.path.join(ROOT, f"build/{version}/sr.{version}.map")) as f:
        for line in f:
            m = re.match(r"\s+0x([0-9a-f]+)\s+(\w+)\s*$", line)
            if m and m.group(2) in want:
                found[m.group(2)] = int(m.group(1), 16)
    if set(found) != want:
        sys.exit(f"card_check: {sorted(want - set(found))} not in the link map")
    return found


def blank_card():
    """PCSX-ReARMed's new card (port/host/cards.c's format_blank)"""
    m = bytearray(CARD)
    m[0:2] = b"MC"
    for i in range(1, 16):
        m[i * 128] = 0xA0
        m[i * 128 + 8:i * 128 + 10] = b"\xff\xff"
    for i in range(16, 36):
        m[i * 128:i * 128 + 4] = b"\xff" * 4
        m[i * 128 + 8:i * 128 + 10] = b"\xff\xff"
    for i in range(36):
        x = 0
        for b in m[i * 128:i * 128 + 127]:
            x ^= b
        m[i * 128 + 127] = x
    return bytes(m)


def run_port(args, version, script, card, gdb_cmds, frames, shots):
    gdb = os.path.join(shots, "run.gdb")
    with open(gdb, "w") as f:
        f.write("set pagination off\nset confirm off\n")
        for frame, cmds in gdb_cmds:
            f.write(f"break port_host_vblank if port_vblanks == {frame}\ncommands\n  silent\n")
            for c in cmds:
                f.write(f"  {c}\n")
            f.write("  continue\nend\n")
        f.write("run\nquit\n")
    cmd = ["nice", "-n", "10", "gdb", "-q", "-batch", "-x", gdb, "--args", args.port, "--headless",
           "--frames", str(frames), "--input", script, "--shots", shots, "--shot-every", "100",
           "--no-sound", "--card1", card, CUES[version]]
    out = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if "stopped at frame" not in out.stdout + out.stderr:
        sys.exit(f"card_check: the port's run failed:\n{out.stdout}\n{out.stderr}")
    return out.stdout + out.stderr


def run_emu(args, version, script, card, pokes, frames, outdir):
    env = dict(os.environ, PSX_RUN_CARD1=card)
    if pokes:
        env["PSX_RUN_POKE"] = ",".join(f"{fr}:{a:#x}={v}" for fr, a, v in pokes)
    cmd = ["nice", "-n", "10", args.psx_run, args.core, CUES[version], outdir, ",".join(map(str, frames)), script]
    subprocess.run(cmd, cwd=ROOT, env=env, check=True)


def compare(a, b):
    """the frames that must be equal (the directory, the file's header)"""
    bad = []
    for i in range(16):
        if a[i * 128:(i + 1) * 128] != b[i * 128:(i + 1) * 128]:
            bad.append(f"directory frame {i}")
    for i in range(1, 16):
        if a[i * 128] == 0x51:
            off = i * 0x2000
            if a[off:off + 0x200] != b[off:off + 0x200]:
                bad.append(f"block {i}'s header")
            diff = sum(1 for x, y in zip(a[off + 0x200:off + 0x2000], b[off + 0x200:off + 0x2000]) if x != y)
            print(f"card_check: block {i} ({a[i * 128 + 10:i * 128 + 31].split(b'\0')[0].decode()}): "
                  f"the saved games differ in {diff} bytes (the mission's state)")
    return bad


def hotplug(args, version, save, work, win_frame, frames):
    script = os.path.join(work, "save-poke.txt")
    with open(script, "w") as f:
        f.write(open(os.path.join(ROOT, save)).read())
        f.write(f"#poke {win_frame} D_801F8548 5\n#poke {win_frame} D_801F8544 14\n")
    out_at = win_frame + 500  # (the results' screen; the save list after)
    runs = {
        "plain": ["--card1", "plain.mcd"],
        "out": ["--card1", "out.mcd", "--card-event", f"{out_at},1,out"],
        "outin": ["--card1", "outin.mcd", "--card-event", f"{out_at},1,out",
                  "--card-event", f"{out_at + 300},1,in"],
        "swap": ["--card1", "none", "--card2", "swap.mcd", "--card-event", f"{out_at},swap"],
        "timed": ["--card1", "timed.mcd", "--card-timing"],
    }
    procs = {}
    for name, extra in runs.items():
        mcd = os.path.join(work, name + ".mcd")
        if os.path.exists(mcd):
            os.remove(mcd)
        cmd = ["nice", "-n", "10", os.path.abspath(args.port), "--headless", "--frames", str(frames),
               "--input", script, "--no-sound", "--digest-log", name + ".log"] + extra + \
              [os.path.join(ROOT, CUES[version])]
        procs[name] = subprocess.Popen(cmd, cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    for name, p in procs.items():
        out = p.communicate()[0]
        if p.returncode != 0 or "stopped at frame" not in out:
            sys.exit(f"card_check: the port's {name} run failed:\n{out}")
    card = {n: open(os.path.join(work, n + ".mcd"), "rb").read() for n in runs}
    saved = {n: any(c[i * 128] == 0x51 for i in range(1, 16)) for n, c in card.items()}
    want = {"plain": True, "out": False, "outin": True, "swap": True, "timed": True}
    bad = [n for n in runs if saved[n] != want[n]]
    if bad:
        sys.exit("card_check: cards changed while running: " +
                 ", ".join(f"{n} {'saved' if saved[n] else 'not saved'}" for n in bad))
    # (the saved game is the mission's state when the save was made, which
    # the card's time moves: the directory and the file's header must match)
    bad = compare(card["timed"], card["plain"])
    if bad:
        sys.exit("card_check: --card-timing saved another card: " + ", ".join(bad))

    def frames_of(name):
        return [ln.split()[1] for ln in open(os.path.join(work, name + ".log")) if ln.strip()]
    a, b = frames_of("plain"), frames_of("timed")
    first = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)
    if first is None:
        sys.exit("card_check: --card-timing changed no frame")
    print(f"card_check: a card taken out before the save: nothing saved; taken out and put back, "
          f"and swapped into slot 1: saved; --card-timing: the same file, its waits from frame {first + 1}")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("version", choices=["us", "eu"])
    p.add_argument("--port", default="build/port/futuretanksr")
    p.add_argument("--psx-run", default="build/tools/psx_run")
    p.add_argument("--core", default="build/tools/pcsx_rearmed/pcsx_rearmed_libretro.so")
    p.add_argument("--keep", metavar="DIR")
    args = p.parse_args()
    v = args.version
    WIN_FRAME, SAVE_FRAMES, LOAD_FRAMES = FRAMES[v]
    sym = symbols(v)
    save = f"tools/inputs/save.{v}.txt"
    load = f"tools/inputs/load.{v}.txt"
    work = os.path.abspath(args.keep) if args.keep else tempfile.mkdtemp(prefix="card_check.", dir=os.path.join(ROOT, "build"))
    os.makedirs(work, exist_ok=True)
    level_addr = (sym["D_801014A4"] + 0x2C) & 0x1FFFFF
    try:
        # 1, 2: a game saved in each
        port_card = os.path.join(work, "port.mcd")
        emu_card = os.path.join(work, "emu.mcd")
        for c in (port_card, emu_card):
            if os.path.exists(c):
                os.remove(c)
        os.makedirs(os.path.join(work, "port-save"), exist_ok=True)
        run_port(args, v, save, port_card,
                 [(WIN_FRAME, ["set var D_801F8548 = 5", "set var D_801F8544 = 14"])],
                 SAVE_FRAMES, os.path.join(work, "port-save"))
        run_emu(args, v, save, emu_card,
                [(WIN_FRAME, sym["D_801F8548"], 5), (WIN_FRAME, sym["D_801F8544"], 14)],
                [SAVE_FRAMES], os.path.join(work, "emu-save"))
        a = open(port_card, "rb").read()
        b = open(emu_card, "rb").read()
        if a[128:256] == blank_card()[128:256] or b[128:256] == blank_card()[128:256]:
            sys.exit(f"card_check: no game saved ({'port' if a[128] == 0xA0 else 'emulator'})")
        bad = compare(a, b)
        if bad:
            sys.exit("card_check: the cards differ: " + ", ".join(bad))
        level = struct.unpack_from("<i", a, [i for i in range(1, 16) if a[i * 128] == 0x51][0] * 0x2000 + 0x22C)[0]
        print(f"card_check: both saved the same file (level {level})")

        # 3, 4: each loads the other's
        shutil.copy(emu_card, os.path.join(work, "emu-for-port.mcd"))
        os.makedirs(os.path.join(work, "port-load"), exist_ok=True)
        out = run_port(args, v, load, os.path.join(work, "emu-for-port.mcd"),
                       [(LOAD_FRAMES - 1, ['printf "card_check level %d\\n", D_801014A4.unk2C'])],
                       LOAD_FRAMES, os.path.join(work, "port-load"))
        m = re.search(r"card_check level (-?\d+)", out)
        port_level = int(m.group(1)) if m else None
        shutil.copy(port_card, os.path.join(work, "port-for-emu.mcd"))
        run_emu(args, v, load, os.path.join(work, "port-for-emu.mcd"), [], [LOAD_FRAMES],
                os.path.join(work, "emu-load"))
        ram = open(os.path.join(work, "emu-load", f"{LOAD_FRAMES}.ram"), "rb").read()
        emu_level = struct.unpack_from("<i", ram, level_addr)[0]
        print(f"card_check: the port loaded the emulator's game at level {port_level}, "
              f"the emulator the port's at level {emu_level}")
        if port_level != level or emu_level != level:
            sys.exit("card_check: FAILED")

        # 5: cards changed while running, the card's time
        hotplug(args, v, save, work, WIN_FRAME, SAVE_FRAMES)
        print("card_check: OK")
    finally:
        if not args.keep:
            shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main()
