#!/usr/bin/env node
// The page in headless Chromium (docs/PORT.md, "WebAssembly"), after
// Fuse64's port/tools/web_audio.mjs (the same author, AGPL-3.0: NOTICES.md).
//
//   node port/tools/web_check.mts BUILD_DIR DISC_FILE... [options]
//
// (TypeScript: node 22.18 or later runs it as it is, stripping the types;
// `npx tsc -p port/tools` checks them.)
//
// Serves BUILD_DIR (the site: index.html and futuretanksr-us/-eu's .js and
// .wasm, as build.yml's web job assembles it; or one -DPORT_WASM_TARGET=web
// build's futuretanksr-<v>.html) on a local port, opens the page in
// headless Chromium (muted), gives the page the
// disc's files through its file picker (a .cue and its .bin files, a .bin,
// or the Redump .zip), presses Play, and prints every 5 s the game's speed
// (vertical blanks a second), how busy the game's thread was (the time
// outside its waits for the browser), the WebGL draw calls a frame, the
// in-between images presented a second (--interpolate) and the sound's
// worklet (its samples written, underruns, the queue's lowest level and
// the longest the game kept it waiting for a buffer, since the start, and
// its loudest sample).
// Nothing of the disc is copied anywhere but the browser's own storage, in
// a profile that is thrown away at the end (unless --profile DIR).
//
//   --secs S          how long to play (default 30)
//   --args "..."      the port's options (?args=), after the page's settings
//   --set id=v,...    the page's settings (scale=2,aspect=16:9,hdtext=0,...)
//   --pack ZIP        a resource pack through the page's "Load resource pack"
//                     (kept in the browser's storage, as the disc)
//   --mod ZIP         a mod through the page's "Add a mod" (again for more)
//   --card FILE       a memory card through the page's "Load a card", before Play
//   --card-in S:FILE  and one S seconds after Play (put in while running)
//   --card-out FILE   the card downloaded through the page's "Download" at the end
//   --input SCRIPT    controller 1 from a script (tools/inputs/*.txt): written
//                     into the page's files and passed as --input
//   --play ID         the button that starts the game (default play; nethost or
//                     netjoin: the Online match's Host or Join, with
//                     --set netroom=CODE,netserver=URL)
//   --keys "S:KEY..." keys pressed at S seconds after Play ("8:Enter,9.5:x")
//   --taps "S:BUTTON..." the page's on-screen buttons pressed (the mouse's
//                     pointer, as a finger's: "8:START,9.5:CROSS"; with
//                     --set touchmode=on); 2/BUTTON pad 2's (two pads side by
//                     side: --set touchpads=two), A+B fingers on both at once,
//                     SWITCH the one pad's 1|2 button
//   --touch           a touch screen (Chromium's touch emulation: the page sees
//                     a coarse pointer, and --taps are touches, by CDP's
//                     Input.dispatchTouchEvent, several fingers at once)
//   --clicks "S:ID..." the page's button ID clicked S seconds after Play (the
//                     settings' card1toggle, card2toggle, cardswap)
//   --shots DIR       a screenshot of the page every --shot-every seconds (5)
//   --shot-every S
//   --gpu             the machine's GPU (ANGLE on Vulkan, or --angle B); the
//                     default is SwiftShader, the CPU's WebGL 2
//   --angle B         ANGLE's back end with --gpu (vulkan, gl, gl-egl)
//   --profile DIR     a browser profile kept between runs (the disc stays
//                     kept: the next run presses Play without the files)
//   --hash FILE       the port's --hash lines (the console) to FILE
//   --throttle N      CDP's CPU throttling of the page, N times slower (a
//                     slower machine's CPU; the GPU process isn't throttled)
//   --port N          the local port (default 8765: the page's storage is the
//                     origin's, port included, so --profile needs the same one)
//   --fast-raf        animation frames as fast as Chromium can make them
//                     (--disable-gpu-vsync --disable-frame-rate-limit): a
//                     display above 60 Hz, for the in-between images
//   --raf-hz N        the page's animation frames on a beat of N a second (a
//                     timer stands in for the display: a 120 or 144 Hz
//                     display's turns, which headless Chromium can't make)
//   --flags "..."     more of Chromium's flags (--disable-webgl2: no WebGL 2)
//   --cpu-profile F   Chromium's sampling profiler over the run (from --profile-from
//                     seconds after Play, default 20): F.cpuprofile (DevTools'
//                     format) and the functions with the most time of their own
//   --settings-shot F a screenshot of the page with its settings open to F
//                     (and of the dialog alone beside it), before Play
//   --browser B       chromium (the default), firefox or webkit (Playwright's
//                     builds: PLAYWRIGHT_BROWSERS_PATH, or FIREFOX / WEBKIT for
//                     the executable); the options that need Chromium's DevTools
//                     protocol (--throttle, --cpu-profile, --gpu, --flags) are
//                     Chromium's only
//
// Environment: PLAYWRIGHT_CORE (playwright-core's directory, if not the one
// `npm ci` installs in the repository's root), CHROMIUM (default the one on PATH), VW and VH (the viewport,
// default 1280x800).
import { createRequire } from 'module';
import http from 'http';
import type { AddressInfo } from 'net';
import fs from 'fs';
import path from 'path';
import { execSync } from 'child_process';
import type * as Playwright from 'playwright-core';

const argv = process.argv.slice(2);
/* the options with a value (as given: numbers are read where they're used) */
const opt: Record<string, string | undefined> =
  { secs: '30', args: '', set: '', input: '', keys: '', taps: '', shots: '', 'shot-every': '5', angle: 'vulkan',
    profile: '', hash: '', port: '8765', throttle: '1', play: 'play' };
/* and those without */
const flag = { gpu: false, touch: false, fastRaf: false };
const mods: string[] = [];
const pos: string[] = [];
/* an option's value, which must be there */
function value(i: number): string {
  if (i >= argv.length) {
    console.error(`web_check.mts: ${argv[i - 1]} needs a value`);
    process.exit(2);
  }
  return argv[i];
}
for (let i = 0; i < argv.length; i++) {
  const a = argv[i];
  if (a === '--gpu') flag.gpu = true;
  else if (a === '--touch') flag.touch = true;
  else if (a === '--fast-raf') flag.fastRaf = true;
  else if (a === '--mod') mods.push(value(++i));
  else if (a.startsWith('--')) opt[a.slice(2)] = value(++i);
  else pos.push(a);
}
const [dir, ...discFiles] = pos;
if (!dir) {
  console.error('usage: web_check.mts BUILD_DIR DISC_FILE... [options] (see the top of this file)');
  process.exit(2);
}
const require = createRequire(import.meta.url);
const pw = require(process.env.PLAYWRIGHT_CORE ? path.resolve(process.env.PLAYWRIGHT_CORE) : 'playwright-core') as
  typeof Playwright;
type BrowserName = 'chromium' | 'firefox' | 'webkit';
const browserArg = opt.browser || 'chromium';
function isBrowser(b: string): b is BrowserName { return ['chromium', 'firefox', 'webkit'].includes(b); }
if (!isBrowser(browserArg)) {
  console.error(`web_check.mts: --browser ${browserArg}: chromium, firefox or webkit`);
  process.exit(2);
}
const browser: BrowserName = browserArg;
const chromium = browser !== 'chromium' ? '' :
  process.env.CHROMIUM || execSync('readlink -f "$(command -v chromium)"').toString().trim();

const types: Record<string, string | undefined> = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm' };
const pageName = fs.existsSync(path.join(dir, 'index.html')) ? 'index.html' :
  fs.readdirSync(dir).find(n => /^futuretanksr-(us|eu)\.html$/.test(n));
if (!pageName) {
  console.error(`web_check.mts: no index.html or futuretanksr-<v>.html in ${dir}`);
  process.exit(2);
}
const srv = http.createServer((q, r) => {
  const u = new URL(q.url || '/', 'http://x');
  const f = path.join(dir, path.normalize(u.pathname === '/' ? '/' + pageName : u.pathname));
  fs.readFile(f, (e, d) => {
    if (e) { r.writeHead(404); r.end(); return; }
    r.writeHead(200, { 'Content-Type': types[path.extname(f)] || 'application/octet-stream', 'Cache-Control': 'no-store' });
    r.end(d);
  });
});
await new Promise<void>(ok => srv.listen(Number(opt.port), '127.0.0.1', ok));

const gl = flag.gpu ? ['--enable-gpu', '--ignore-gpu-blocklist', '--use-angle=' + opt.angle, '--enable-features=Vulkan']
                   : ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'];
const launch = { executablePath: chromium, headless: true,
                 args: gl.concat(['--mute-audio', '--autoplay-policy=no-user-gesture-required'],
                                 flag.fastRaf ? ['--disable-gpu-vsync', '--disable-frame-rate-limit'] : [],
                                 opt.flags ? opt.flags.split(' ').filter(Boolean) : []) };
const viewport = { width: +(process.env.VW || 1280), height: +(process.env.VH || 800) };
const profile = opt.profile || fs.mkdtempSync(path.join(process.env.TMPDIR || '/tmp', 'web_check-'));
const other = { headless: true,
                ...(browser === 'firefox' && process.env.FIREFOX ? { executablePath: process.env.FIREFOX } : {}),
                ...(browser === 'webkit' && process.env.WEBKIT ? { executablePath: process.env.WEBKIT } : {}),
                ...(browser === 'firefox' ? { firefoxUserPrefs: { 'media.autoplay.default': 0, 'media.volume_scale': '0.0',
                                                                  'webgl.force-enabled': true } } : {}) };
const touch = flag.touch ? { hasTouch: true } : {};
const ctx = await pw[browser].launchPersistentContext(profile, browser === 'chromium' ? { ...launch, viewport, acceptDownloads: true, ...touch }
                                                                                     : { ...other, viewport, ...touch });
console.log('browser: ' + browser + ' ' + (ctx.browser()?.version() ?? ''));
const page = ctx.pages()[0] || await ctx.newPage();
const hashes: string[] = [];
let stopped = false;   // (the port's --frames reached)
page.on('console', m => {
  const t = m.text();
  if (/^\d+ [0-9a-f]{8}$/.test(t)) { hashes.push(t); return; }
  if (/^stopped at frame/.test(t)) stopped = true;
  console.log('page: ' + t);
});
page.on('pageerror', e => console.log('page error: ' + e.message));
if (opt['raf-hz']) await page.addInitScript((hz: number) => {
  /* a display of hz: the frame callbacks at the next tick of a clock of
     1000/hz ms, each given the tick's time */
  const P = 1000 / hz;
  let q: FrameRequestCallback[] = [], timer = 0, last = 0;   // (last: the last tick served: a timer may fire a little early)
  window.requestAnimationFrame = cb => {
    q.push(cb);
    if (!timer) {
      const now = performance.now(), tick = (Math.floor(Math.max(now, last) / P + 1e-6) + 1) * P;
      timer = window.setTimeout(() => { const cbs = q; q = []; timer = 0; last = tick; for (const c of cbs) c(tick); }, tick - now);
    }
    return q.length;
  };
}, +opt['raf-hz']);
await page.addInitScript(() => {
  /* the animation frames, and WebGL's draw calls */
  window.__raf = 0;
  (function tick() { window.__raf++; requestAnimationFrame(tick); })();
  window.__draws = 0;
  const C = window.WebGL2RenderingContext;
  for (const n of ['drawArrays', 'drawElements', 'drawArraysInstanced', 'drawElementsInstanced']) {
    const p = C.prototype as unknown as Record<string, (...a: unknown[]) => unknown>;
    const f = p[n];
    p[n] = function (this: WebGL2RenderingContext, ...a: unknown[]) { window.__draws++; return f.apply(this, a); };
  }
});
const sets = opt.set ? opt.set.split(',').map(kv => kv.split('=')) : [];
await page.addInitScript((sets: string[][]) => {
  for (const [k, v] of sets) localStorage.setItem('futuretanksr.' + k, v);
}, sets);
let args = opt.args;
if (opt.input) args = ('--input /input.txt ' + args).trim();
if (opt.hash) args = ('--hash ' + args).trim();
await page.goto(`http://127.0.0.1:${(srv.address() as AddressInfo).port}/${pageName}` + (args ? '?args=' + encodeURIComponent(args) : ''));
await page.waitForFunction(() => /Ready|Choose/.test(document.getElementById('status')!.textContent || ''), null, { timeout: 60000 });
if (discFiles.length) {
  const t0 = Date.now();
  await page.setInputFiles('#pick', discFiles.map(f => path.resolve(f)));
  await page.waitForFunction(() => /Ready|not|no |several|broken|full|names/.test(document.getElementById('status')!.textContent || ''),
                             null, { timeout: 900000, polling: 500 });
  console.log('disc: ' + await page.textContent('#status') + ' (' + ((Date.now() - t0) / 1000).toFixed(1) + ' s) ' +
              await page.textContent('#disc'));
}
console.log('renderer: ' + await page.evaluate(() => (glInfo.ok ? 'WebGL 2 on the GPU: ' + glInfo.name : glInfo.why) +
                                              '; the page chooses ' + chosenRenderer()));
if (opt['settings-shot']) {
  await page.click('#opensettings');
  await page.waitForTimeout(300);
  await page.screenshot({ path: opt['settings-shot'] });
  const dlg = await page.$('#settings');
  if (!dlg) throw new Error('the page has no #settings');
  await dlg.screenshot({ path: opt['settings-shot'].replace(/(\.png)?$/, '_dialog.png') });
  await page.keyboard.press('Escape');
}
if (opt.pack) {
  await page.setInputFiles('#packpick', path.resolve(opt.pack));
  await page.waitForFunction(() => !document.getElementById('packforget')!.hidden, null, { timeout: 60000 });
  console.log('pack: ' + await page.textContent('#packname'));
}
for (const m of mods) {
  const before = await page.textContent('#modnames');
  await page.setInputFiles('#modpick', path.resolve(m));
  await page.waitForFunction(b => document.getElementById('modnames')!.textContent !== b, before, { timeout: 60000 });
  console.log('mods: ' + await page.textContent('#modnames'));
}
if (opt.card) {
  await page.setInputFiles('#cardimport', path.resolve(opt.card));
  await page.waitForFunction(() => /Memory card|isn't/.test(document.getElementById('status')!.textContent || ''), null, { timeout: 60000 });
  console.log('card: ' + await page.textContent('#status'));
}
const cardInArg = opt['card-in'];
const cardIn: [number, string] | null =
  cardInArg ? [+cardInArg.split(':')[0], cardInArg.slice(cardInArg.indexOf(':') + 1)] : null;
if (opt.input) {
  const text = fs.readFileSync(opt.input, 'utf8');
  await page.evaluate(t => FS.writeFile('/input.txt', t), text);
}
const shots = opt.shots;
if (shots) {
  fs.mkdirSync(shots, { recursive: true });
  await page.screenshot({ path: path.join(shots, '0000s_page.png') });
}
let cdp: Playwright.CDPSession | null = null;
if ((Number(opt.throttle) > 1 || opt['cpu-profile'] || flag.touch) && browser === 'chromium') cdp = await ctx.newCDPSession(page);
if (flag.touch) console.log('touch: coarse pointer ' + await page.evaluate(() => matchMedia('(pointer: coarse)').matches) +
                           ', on-screen buttons ' + await page.evaluate(() => !document.getElementById('touch')!.hidden));
if (Number(opt.throttle) > 1 && cdp)
  await cdp.send('Emulation.setCPUThrottlingRate', { rate: Number(opt.throttle) });
let profiling = false;
const profileFrom = +(opt['profile-from'] || 20);
if (opt.play !== 'play') await page.evaluate(() => { (document.getElementById('net') as HTMLDetailsElement).open = true; });
await page.click('#' + opt.play);
const t0 = Date.now();
const timed = (o: string | undefined): [number, string][] => o ? o.split(',').map(s => { const i = s.indexOf(':'); return [+s.slice(0, i), s.slice(i + 1)]; }) : [];
const keys = timed(opt.keys), taps = timed(opt.taps), clicks = timed(opt.clicks);
/* the counts at the last report */
interface Counts { t: number; f: number; w: number; raf: number; d: number; b: number; rd: number; ib?: number }
let last: Counts = { t: t0, f: 0, w: 0, raf: 0, d: 0, b: 0, rd: 0 }, nextShot = Number(opt['shot-every']), nextReport = 5;
/* a report's: each a second or a frame */
interface Row { s: number; fps: number; busy: number; raf: number; draws: number; batches: number; rdraws: number;
                frame: number; ib: number; au: AudioStats | null }
const rows: Row[] = [];
while (Date.now() - t0 < Number(opt.secs) * 1000 && !stopped) {
  await page.waitForTimeout(100);
  const s = (Date.now() - t0) / 1000;
  while (keys.length && keys[0][0] <= s) {
    const [, k] = keys.shift()!;
    await page.keyboard.down(k);
    await page.waitForTimeout(120);
    await page.keyboard.up(k);
  }
  if (cardIn && cardIn[0] <= s) {
    await page.setInputFiles('#cardimport', path.resolve(cardIn[1]));
    console.log(`card put in at ${s.toFixed(1)} s`);
    cardIn[0] = Infinity;
  }
  while (taps.length && taps[0][0] <= s) {
    const [, spec] = taps.shift()!;
    const pts = [];
    for (const one of spec.split('+')) {
      const m = /^(?:([12])\/)?(\w+)$/.exec(one);
      if (!m) throw new Error(`--taps: ${one}: BUTTON, 2/BUTTON or SWITCH`);
      const sel = m[2] === 'SWITCH' ? '#touch [data-p="sw"]' :
        `#touch [data-b="${m[2]}"]` + (m[1] ? `[data-p="${+m[1] - 1}"]` : '');
      const box = await page.locator(sel).first().boundingBox();
      if (!box) throw new Error(`--taps: ${one}: the page doesn't show it`);
      pts.push({ x: box.x + box.width / 2, y: box.y + box.height / 2, id: pts.length });
    }
    if (cdp && flag.touch) {
      await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: pts });
    } else {
      await page.mouse.move(pts[0].x, pts[0].y);
      await page.mouse.down();
    }
    await page.waitForTimeout(150);
    const held = await page.evaluate(() => [Module.touchButtons, Module.touchButtons2, Module.touchPad2,
                                            Module._web_frames ? Module._web_frames() : 0]);
    if (cdp && flag.touch) await cdp.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
    else await page.mouse.up();
    await page.waitForTimeout(50);
    const after = await page.evaluate(() => [Module.touchButtons, Module.touchButtons2]);
    console.log(`tap ${spec}: the page's buttons ${held[0]} (pad 1), ${held[1]} (pad 2) while held, ` +
                `${after[0]}, ${after[1]} after; pad 2 connected ${held[2]}`);
  }
  while (clicks.length && clicks[0][0] <= s) {
    const [, id] = clicks.shift()!;
    await page.evaluate(i => document.getElementById(i)!.click(), id);
    await page.waitForTimeout(400);
    console.log(`click ${id}: ` + await page.textContent('#status') + ' (slot 1 ' +
                await page.evaluate(() => Module._web_card_present!(0)) + ', slot 2 ' +
                await page.evaluate(() => Module._web_card_present!(1)) + ')');
  }
  if (shots && s >= nextShot) {
    const f = await page.evaluate(() => Module._web_frames ? Module._web_frames() : 0);
    await page.screenshot({ path: path.join(shots, `${String(Math.round(nextShot)).padStart(4, '0')}s_${f}.png`) });
    nextShot += Number(opt['shot-every']);
  }
  if (opt['cpu-profile'] && cdp && !profiling && s >= profileFrom) {
    await cdp.send('Profiler.enable');
    await cdp.send('Profiler.setSamplingInterval', { interval: 200 });
    await cdp.send('Profiler.start');
    profiling = true;
  }
  if (s >= nextReport) {
    /* (the game runs: web.c's functions are there) */
    const n = await page.evaluate(() => ({ f: Module._web_frames!(), w: Module._web_waited_ms!(), raf: window.__raf, d: window.__draws,
                                            b: Module._web_gl_batches!(), rd: Module._web_gl_draws!(),
                                            ib: Module._web_inbetweens!(), au: Module.audioStats || null,
                                            ac: Module.audioContext ? Module.audioContext.state : 'none' }));
    const now = Date.now(), dt = (now - last.t) / 1000, df = n.f - last.f;
    const row: Row = { s: Math.round(s), fps: df / dt, busy: 1 - (n.w - last.w) / 1000 / dt, raf: (n.raf - last.raf) / dt,
                  draws: df ? (n.d - last.d) / df : 0, batches: df ? (n.b - last.b) / df : 0,
                  rdraws: df ? (n.rd - last.rd) / df : 0, frame: n.f, ib: (n.ib - (last.ib || 0)) / dt,
                  au: n.au };
    rows.push(row);
    console.log(`[${row.s}s] frame ${n.f}: ${row.fps.toFixed(1)} frames/s, the game's thread busy ` +
                `${(100 * row.busy).toFixed(0)}% (${(1000 * row.busy / Math.max(row.fps, 1e-9)).toFixed(1)} ms a frame), ` +
                `${row.raf.toFixed(0)} animation frames/s; a frame: ${row.batches.toFixed(1)} batches, ` +
                `${row.rdraws.toFixed(1)} of their draws, ${row.draws.toFixed(1)} WebGL draws in all; ` +
                `${row.ib.toFixed(1)} in-between images/s; sound: ` +
                (n.au ? `${n.ac} at ${n.au.rate} Hz, ${n.au.written} frames written, ${n.au.underruns} underruns, ` +
                        `${(n.au.queuedMs || 0).toFixed(0)} ms queued (steered to ${(n.au.targetMs || 0).toFixed(0)}, its lowest ${n.au.dipMs === undefined ? '-' : n.au.dipMs.toFixed(0)}, ` +
                        `the longest wait for the game ${(n.au.apartMs || 0).toFixed(0)} ms), loudest ${(n.au.peak || 0).toFixed(3)}` : n.ac));
    last = { t: now, ...n };
    nextReport += 5;
  }
}
if (profiling) {
  /* each function's own time (samples where it was the innermost frame) */
  const { profile } = await cdp!.send('Profiler.stop');   /* (profiling: there is one) */
  fs.writeFileSync(opt['cpu-profile'] + '.cpuprofile', JSON.stringify(profile));
  const self = new Map<string, number>(), byId = new Map<number, (typeof profile.nodes)[number]>();
  for (const n of profile.nodes) byId.set(n.id, n);
  let total = 0;
  const samples = profile.samples || [], deltas = profile.timeDeltas || [];
  for (let i = 0; i < samples.length; i++) {
    const n = byId.get(samples[i]), dt = deltas[i] || 0;
    if (!n) continue;
    const name = n.callFrame.functionName || '(' + (n.callFrame.url ? 'anonymous' : 'program') + ')';
    self.set(name, (self.get(name) || 0) + dt);
    total += dt;
  }
  const top = [...self.entries()].sort((a, b) => b[1] - a[1]).slice(0, 40);
  console.log(`profile: ${(total / 1e6).toFixed(1)} s sampled; own time:`);
  for (const [name, t] of top) console.log(`profile: ${(100 * t / total).toFixed(2).padStart(6)}%  ${name}`);
}
const tail = rows.slice(1);
if (tail.length) {
  const avg = (k: 'fps' | 'busy' | 'batches' | 'rdraws' | 'draws' | 'ib' | 'raf') => tail.reduce((a, r) => a + r[k], 0) / tail.length;
  console.log(`from 5 s on: ${avg('fps').toFixed(1)} frames/s, busy ${(100 * avg('busy')).toFixed(0)}% ` +
              `(${(1000 * avg('busy') / avg('fps')).toFixed(1)} ms a frame); a frame: ${avg('batches').toFixed(1)} batches, ` +
              `${avg('rdraws').toFixed(1)} of their draws, ${avg('draws').toFixed(1)} WebGL draws in all; ` +
              `${avg('ib').toFixed(1)} in-between images/s, ${avg('raf').toFixed(1)} animation frames/s`);
}
if (opt.hash) fs.writeFileSync(opt.hash, hashes.join('\n') + '\n');
if (opt['card-out']) {
  await page.evaluate(() => { (document.getElementById('settings') as HTMLDialogElement).showModal(); });
  const [dl] = await Promise.all([page.waitForEvent('download'), page.click('#cardexport')]);
  await dl.saveAs(path.resolve(opt['card-out']));
  console.log('card downloaded: ' + opt['card-out'] + ' (' + fs.statSync(opt['card-out']).size + ' bytes)');
}
await ctx.close();
srv.close();
if (!opt.profile) fs.rmSync(profile, { recursive: true, force: true });
