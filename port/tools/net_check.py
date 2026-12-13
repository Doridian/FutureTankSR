#!/usr/bin/env python3
"""The online match's check (docs/NETPLAY.md, "The checks"): two players'
instances over 127.0.0.1, through the stand-in signaling server
(port/tools/signal_server.py), playing the two-player game with scripted
pads, and what each played compared.

  net_check.py EXE DISC.cue OUTDIR [--frames N] [--delay D] [--version us]
               [--state-exe EXE] [--host-args "..."] [--join-args "..."]
               [--shots N] [--lag MS]

- The host (player 1) plays tools/inputs/versus.<v>.txt on its pad, the
  other (player 2) versus2.<v>.txt, each headless and unpaced, each
  showing its own player's full view; both write --net-log (each frame's
  two pads and digest).  The two logs must be the same file, and neither
  instance may report a desync (each compares the other's digests as they
  come, too).
- With --state-exe (a PORT_STATE_SECTIONS build with the transport), the
  match is played again by it, both peers with --state-log (setarch -R),
  and a third run of it alone replays the pads the match played (--pads)
  in the game's split screen: the three state logs must be the same, line
  for line: the game each player's instance played, whatever it showed,
  is the split screen's.
- Then a desync, made on purpose (PORT_NET_TEST_DESYNC=400 on the host:
  its digest of frame 400 wrong): both must report it and stop (exit
  status 4).
- Then a peer with another --net-delay: both must refuse the match (exit
  status 1, the reason in their logs), the transport closed first; and one
  with a mod (--mod, the disc's own BG.TIM from the extract, if there is
  one): both must refuse it too.
- --shots N: a picture of each one's view every N frames from the match's
  start (OUTDIR/host, OUTDIR/join).
Exit status 0 when everything is the same.
"""
import argparse
import filecmp
import os
import shlex
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))


def start_server(outdir):
    log = open(os.path.join(outdir, 'server.txt'), 'w+')
    p = subprocess.Popen([sys.executable, os.path.join(HERE, 'signal_server.py'), '--port', '0'],
                         stdout=log, stderr=subprocess.DEVNULL)
    for _ in range(100):
        log.seek(0)
        line = log.readline()
        if line.startswith('listening on'):
            return p, int(line.split()[2])
        time.sleep(0.05)
    p.kill()
    sys.exit('net_check: the signaling server did not start')


def match(exe, disc, outdir, tag, a, port, setarch, env_role=None):
    """the two peers, their exit codes and outputs"""
    procs = []
    for role, script, extra in (('host', 'versus', a.host_args), ('join', 'versus2', a.join_args)):
        cmd = ([ 'setarch', '-R'] if setarch else []) + [
            exe, '--headless', '--no-sound', '--frames', str(a.frames),
            '--input', os.path.join(a.inputs, '%s.%s.txt' % (script, a.version)),
            '--netplay', role, 'CHECK%d%s' % (os.getpid(), tag), '--net-server', 'ws://127.0.0.1:%d' % port,
            '--net-ice', 'none', '--net-delay', str(a.delay),
            '--net-log', os.path.join(outdir, '%s%s.net' % (role, tag))]
        if setarch:
            cmd += ['--state-log', os.path.join(outdir, '%s%s.state' % (role, tag))]
        if a.shots and not setarch:
            d = os.path.join(outdir, role)
            os.makedirs(d, exist_ok=True)
            cmd += ['--shots', d, '--shot-every', str(a.shots), '--shot-from', str(a.shot_from)]
        cmd += shlex.split(extra) + [disc]
        out = open(os.path.join(outdir, '%s%s.out' % (role, tag)), 'w')
        env = dict(os.environ)
        if role != env_role:
            env.pop('PORT_NET_TEST_DESYNC', None)
        procs.append((role, subprocess.Popen(['nice', '-n', '10'] + cmd, stdout=out, stderr=subprocess.STDOUT,
                                             env=env)))
    res = {}
    for role, p in procs:
        try:
            res[role] = p.wait(timeout=a.timeout)
        except subprocess.TimeoutExpired:
            p.kill()
            res[role] = 'timeout'
    return res


def tail(path, n=3):
    with open(path) as f:
        return ''.join(f.readlines()[-n:])


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('exe')
    ap.add_argument('disc')
    ap.add_argument('outdir')
    ap.add_argument('--frames', type=int, default=6000)
    ap.add_argument('--delay', type=int, default=3)
    ap.add_argument('--version', default='us')
    ap.add_argument('--state-exe')
    ap.add_argument('--host-args', default='')
    ap.add_argument('--join-args', default='')
    ap.add_argument('--shots', type=int, default=0)
    ap.add_argument('--shot-from', type=int, default=1500)
    ap.add_argument('--timeout', type=float, default=900)
    ap.add_argument('--inputs', default=os.path.join(ROOT, 'tools', 'inputs'),
                    help='the directory of the versus scripts (tools/inputs)')
    ap.add_argument('--turn-exe', help='a TURN server (futuretanksr_turn): a match only through it too')
    a = ap.parse_args()
    os.makedirs(a.outdir, exist_ok=True)
    ok = True
    srv, port = start_server(a.outdir)
    try:
        runs = [(a.exe, '', False)]
        if a.state_exe:
            runs.append((a.state_exe, '.s', True))
        for exe, tag, setarch in runs:
            t0 = time.time()
            res = match(exe, a.disc, a.outdir, tag, a, port, setarch)
            dt = time.time() - t0
            logs = [os.path.join(a.outdir, '%s%s.net' % (r, tag)) for r in ('host', 'join')]
            for r in ('host', 'join'):
                out = os.path.join(a.outdir, '%s%s.out' % (r, tag))
                print('%s%s: exit %s; %s' % (r, tag, res[r], tail(out, 1).strip()))
                if res[r] != 0 or 'DESYNC' in open(out).read():
                    ok = False
            same = all(os.path.exists(p) for p in logs) and filecmp.cmp(logs[0], logs[1], shallow=False)
            n = sum(1 for _ in open(logs[0])) if os.path.exists(logs[0]) else 0
            print('match%s: %d frames in %.1f s, the two --net-logs %s' % (tag, n, dt, 'the same' if same else 'DIFFER'))
            ok = ok and same and n == a.frames
            if setarch:
                # the split screen's game, replaying the match's pads
                ref = os.path.join(a.outdir, 'split.s.state')
                subprocess.run(['nice', '-n', '10', 'setarch', '-R', exe, '--headless', '-q', '--no-sound',
                                '--frames', str(a.frames), '--pads', logs[0], '--view', 'split',
                                '--state-log', ref, a.disc], check=False)
                states = [os.path.join(a.outdir, '%s.s.state' % r) for r in ('host', 'join')] + [ref]
                same = all(filecmp.cmp(states[0], s, shallow=False) for s in states[1:])
                print('state logs (player 1\'s view, player 2\'s view, the split screen replaying the pads): %s'
                      % ('the same' if same else 'DIFFER'))
                ok = ok and same
        # through a TURN server only (--net-relay): no host candidates, the
        # packets relayed by futuretanksr_turn (libjuice's server) on 127.0.0.1
        if a.turn_exe:
            turn = subprocess.Popen([a.turn_exe, '3479', 'p28', 'secret'], stdout=subprocess.PIPE, text=True)
            line = turn.stdout.readline().strip()
            t = argparse.Namespace(**vars(a))
            t.frames, t.shots = min(a.frames, 1500), 0
            relay = ' --net-ice turn:p28:secret@127.0.0.1:3479 --net-relay --net-rtc-log 6'
            t.host_args, t.join_args = a.host_args + relay, a.join_args + relay
            t0 = time.time()
            res = match(a.exe, a.disc, a.outdir, '.t', t, port, False)
            dt = time.time() - t0
            turn.terminate()
            turn.wait()
            logs = [os.path.join(a.outdir, '%s.t.net' % r) for r in ('host', 'join')]
            outs = [open(os.path.join(a.outdir, '%s.t.out' % r)).read() for r in ('host', 'join')]
            same = all(os.path.exists(p) for p in logs) and filecmp.cmp(logs[0], logs[1], shallow=False)
            # (each peer's candidates given to the other: relayed ones only)
            issued = [[ln for ln in o.splitlines() if 'Issuing local candidate' in ln] for o in outs]
            relayed = all(c and all('typ relay' in ln for ln in c) for c in issued)
            ok_t = same and relayed and all(res[r] == 0 for r in ('host', 'join'))
            print('through TURN only (%s): %d frames in %.1f s, exits %s, %s: %s; the --net-logs %s; candidates %s'
                  % (line, t.frames, dt, res['host'], res['join'], 'ok' if ok_t else 'FAILED',
                     'the same' if same else 'DIFFER', 'relayed only' if relayed else 'NOT ONLY RELAYED'))
            ok = ok and ok_t
        # a desync: the host's digest of frame 400 made wrong: both must see it
        # and stop (exit status 4)
        d = argparse.Namespace(**vars(a))
        d.frames, d.shots = 600, 0
        os.environ['PORT_NET_TEST_DESYNC'] = '400'
        res = match(a.exe, a.disc, a.outdir, '.d', d, port, False, env_role='host')
        del os.environ['PORT_NET_TEST_DESYNC']
        outs = [open(os.path.join(a.outdir, '%s.d.out' % k)).read() for k in ('host', 'join')]
        seen = all(res[k] == 4 for k in ('host', 'join')) and all("DESYNC: frame 400's" in o for o in outs)
        print('a wrong digest at frame 400: %s (exits %s, %s)' % ('both stop there' if seen else 'NOT SEEN',
                                                                  res['host'], res['join']))
        ok = ok and seen
        # a peer with another input delay: both refuse the match, cleanly
        r = argparse.Namespace(**vars(a))
        r.frames, r.shots, r.join_args = 300, 0, a.join_args + ' --net-delay %d' % (a.delay + 1)
        res = match(a.exe, a.disc, a.outdir, '.r', r, port, False)
        outs = [open(os.path.join(a.outdir, '%s.r.out' % k)).read() for k in ('host', 'join')]
        refused = all(res[k] == 1 for k in ('host', 'join')) and all('another input delay' in o for o in outs)
        print('another input delay: %s (exits %s, %s)' % ('both refuse' if refused else 'NOT REFUSED',
                                                          res['host'], res['join']))
        ok = ok and refused
        # a peer with the drive's console timing (--drive-timing): both refuse
        r = argparse.Namespace(**vars(a))
        r.frames, r.shots, r.join_args = 300, 0, a.join_args + ' --drive-timing'
        res = match(a.exe, a.disc, a.outdir, '.t2', r, port, False)
        outs = [open(os.path.join(a.outdir, '%s.t2.out' % k)).read() for k in ('host', 'join')]
        refused = all(res[k] == 1 for k in ('host', 'join')) and all('--drive-timing' in o for o in outs)
        print('another choice of --drive-timing: %s (exits %s, %s)' % ('both refuse' if refused else 'NOT REFUSED',
                                                                      res['host'], res['join']))
        ok = ok and refused
        # a peer with a mod (mods.c; the disc's own BG.TIM, from the
        # extract, as port_mod_check.py makes it): both refuse
        tim = os.path.join(ROOT, 'assets', 'disc', 'files', 'STEEL', 'TIM', 'BG.TIM')
        if os.path.exists(tim):
            mod = os.path.join(a.outdir, 'mod')
            os.makedirs(os.path.join(mod, 'STEEL', 'TIM'), exist_ok=True)
            with open(os.path.join(mod, 'mod.yaml'), 'w') as f:
                f.write('format: 1\nname: net_check\n')
            shutil.copy(tim, os.path.join(mod, 'STEEL', 'TIM', 'BG.TIM'))
            m = argparse.Namespace(**vars(a))
            m.frames, m.shots, m.join_args = 300, 0, a.join_args + ' --mod ' + shlex.quote(mod)
            res = match(a.exe, a.disc, a.outdir, '.m', m, port, False)
            outs = [open(os.path.join(a.outdir, '%s.m.out' % k)).read() for k in ('host', 'join')]
            refused = all(res[k] == 1 for k in ('host', 'join')) and all('other mods' in o for o in outs)
            print('a peer with a mod: %s (exits %s, %s)' % ('both refuse' if refused else 'NOT REFUSED',
                                                           res['host'], res['join']))
            ok = ok and refused
    finally:
        srv.kill()
    print('net_check: %s' % ('ok' if ok else 'FAILED'))
    sys.exit(0 if ok else 1)


main()
