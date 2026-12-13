#!/usr/bin/env node
// The page in headless Chromium (docs/PORT.md, "WebAssembly"), after
// Fuse64's port/tools/web_audio.mjs (the same author, AGPL-3.0: NOTICES.md).
//
//   node port/tools/web_check.mjs BUILD_DIR DISC_FILE... [options]
//
// Serves BUILD_DIR (a -DPORT_WASM_TARGET=web build) on a free local port,
// opens futuretanksr.html in headless Chromium (muted), gives the page the
// disc's files through its file picker (a .cue and its .bin files, a .bin,
// or the Redump .zip), presses Play, and prints every 5 s the game's speed
// (vertical blanks a second), how busy the game's thread was (the time
// outside its waits for the browser) and the WebGL draw calls a frame.
// Nothing of the disc is copied anywhere but the browser's own storage, in
// a profile that is thrown away at the end (unless --profile DIR).
//
//   --secs S          how long to play (default 30)
//   --args "..."      the port's options (?args=), after the page's settings
//   --set id=v,...    the page's settings (scale=2,aspect=16:9,hdtext=0,...)
//   --pack ZIP        a resource pack through the page's "Load resource pack"
//                     (kept in the browser's storage, as the disc)
//   --input SCRIPT    controller 1 from a script (tools/inputs/*.txt): written
//                     into the page's files and passed as --input
//   --keys "S:KEY..." keys pressed at S seconds after Play ("8:Enter,9.5:x")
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
//
// Environment: PLAYWRIGHT_CORE (playwright-core's directory, if node can't
// find it), CHROMIUM (default the one on PATH), VW and VH (the viewport,
// default 1280x800).
import { createRequire } from 'module';
import http from 'http';
import fs from 'fs';
import path from 'path';
import { execSync } from 'child_process';

const argv = process.argv.slice(2);
const opt = { secs: 30, args: '', set: '', input: '', keys: '', shots: '', 'shot-every': 5, angle: 'vulkan',
              profile: '', hash: '', port: 8765, throttle: 1 };
const pos = [];
for (let i = 0; i < argv.length; i++) {
  const a = argv[i];
  if (a === '--gpu') opt.gpu = true;
  else if (a.startsWith('--')) opt[a.slice(2)] = argv[++i];
  else pos.push(a);
}
const [dir, ...discFiles] = pos;
if (!dir) {
  console.error('usage: web_check.mjs BUILD_DIR DISC_FILE... [options] (see the top of this file)');
  process.exit(2);
}
const require = createRequire(import.meta.url);
const pw = require(process.env.PLAYWRIGHT_CORE ? path.resolve(process.env.PLAYWRIGHT_CORE) : 'playwright-core');
const chromium = process.env.CHROMIUM || execSync('readlink -f "$(command -v chromium)"').toString().trim();

const types = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm' };
const srv = http.createServer((q, r) => {
  const u = new URL(q.url, 'http://x');
  const f = path.join(dir, path.normalize(u.pathname));
  fs.readFile(f, (e, d) => {
    if (e) { r.writeHead(404); r.end(); return; }
    r.writeHead(200, { 'Content-Type': types[path.extname(f)] || 'application/octet-stream', 'Cache-Control': 'no-store' });
    r.end(d);
  });
});
await new Promise(ok => srv.listen(+opt.port, '127.0.0.1', ok));

const gl = opt.gpu ? ['--enable-gpu', '--ignore-gpu-blocklist', '--use-angle=' + opt.angle, '--enable-features=Vulkan']
                   : ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'];
const launch = { executablePath: chromium, headless: true,
                 args: gl.concat(['--mute-audio', '--autoplay-policy=no-user-gesture-required']) };
const viewport = { width: +(process.env.VW || 1280), height: +(process.env.VH || 800) };
const profile = opt.profile || fs.mkdtempSync(path.join(process.env.TMPDIR || '/tmp', 'web_check-'));
const ctx = await pw.chromium.launchPersistentContext(profile, { ...launch, viewport });
const page = ctx.pages()[0] || await ctx.newPage();
const hashes = [];
page.on('console', m => {
  const t = m.text();
  if (/^\d+ [0-9a-f]{8}$/.test(t)) { hashes.push(t); return; }
  console.log('page: ' + t);
});
page.on('pageerror', e => console.log('page error: ' + e.message));
await page.addInitScript(() => {
  /* the animation frames, and WebGL's draw calls */
  window.__raf = 0;
  (function tick() { window.__raf++; requestAnimationFrame(tick); })();
  window.__draws = 0;
  const C = window.WebGL2RenderingContext;
  for (const n of ['drawArrays', 'drawElements', 'drawArraysInstanced', 'drawElementsInstanced']) {
    const f = C.prototype[n];
    C.prototype[n] = function (...a) { window.__draws++; return f.apply(this, a); };
  }
});
const sets = opt.set ? opt.set.split(',').map(kv => kv.split('=')) : [];
await page.addInitScript(sets => {
  for (const [k, v] of sets) localStorage.setItem('futuretanksr.' + k, v);
}, sets);
let args = opt.args;
if (opt.input) args = ('--input /input.txt ' + args).trim();
if (opt.hash) args = ('--hash ' + args).trim();
await page.goto(`http://127.0.0.1:${srv.address().port}/futuretanksr.html` + (args ? '?args=' + encodeURIComponent(args) : ''));
await page.waitForFunction(() => /Ready|Choose/.test(document.getElementById('status').textContent), null, { timeout: 60000 });
if (discFiles.length) {
  const t0 = Date.now();
  await page.setInputFiles('#pick', discFiles.map(f => path.resolve(f)));
  await page.waitForFunction(() => /Ready|not|no |several|broken|full|names/.test(document.getElementById('status').textContent),
                             null, { timeout: 900000, polling: 500 });
  console.log('disc: ' + await page.textContent('#status') + ' (' + ((Date.now() - t0) / 1000).toFixed(1) + ' s) ' +
              await page.textContent('#disc'));
}
if (opt.pack) {
  await page.setInputFiles('#packpick', path.resolve(opt.pack));
  await page.waitForFunction(() => /Pack:/.test(document.getElementById('packname').textContent), null, { timeout: 60000 });
  console.log('pack: ' + await page.textContent('#packname'));
}
if (opt.input) {
  const text = fs.readFileSync(opt.input, 'utf8');
  await page.evaluate(t => FS.writeFile('/input.txt', t), text);
}
if (opt.shots) {
  fs.mkdirSync(opt.shots, { recursive: true });
  await page.screenshot({ path: path.join(opt.shots, '0000s_page.png') });
}
if (+opt.throttle > 1) {
  const cdp = await ctx.newCDPSession(page);
  await cdp.send('Emulation.setCPUThrottlingRate', { rate: +opt.throttle });
}
await page.click('#play');
const t0 = Date.now();
const keys = opt.keys ? opt.keys.split(',').map(s => { const i = s.indexOf(':'); return [+s.slice(0, i), s.slice(i + 1)]; }) : [];
let last = { t: t0, f: 0, w: 0, raf: 0, d: 0, b: 0, rd: 0 }, nextShot = +opt['shot-every'], nextReport = 5;
const rows = [];
while (Date.now() - t0 < opt.secs * 1000) {
  await page.waitForTimeout(100);
  const s = (Date.now() - t0) / 1000;
  while (keys.length && keys[0][0] <= s) {
    const [, k] = keys.shift();
    await page.keyboard.down(k);
    await page.waitForTimeout(120);
    await page.keyboard.up(k);
  }
  if (opt.shots && s >= nextShot) {
    const f = await page.evaluate(() => Module._web_frames ? Module._web_frames() : 0);
    await page.screenshot({ path: path.join(opt.shots, `${String(Math.round(nextShot)).padStart(4, '0')}s_${f}.png`) });
    nextShot += +opt['shot-every'];
  }
  if (s >= nextReport) {
    const n = await page.evaluate(() => ({ f: Module._web_frames(), w: Module._web_waited_ms(), raf: window.__raf, d: window.__draws,
                                            b: Module._web_gl_batches(), rd: Module._web_gl_draws() }));
    const now = Date.now(), dt = (now - last.t) / 1000, df = n.f - last.f;
    const row = { s: Math.round(s), fps: df / dt, busy: 1 - (n.w - last.w) / 1000 / dt, raf: (n.raf - last.raf) / dt,
                  draws: df ? (n.d - last.d) / df : 0, batches: df ? (n.b - last.b) / df : 0,
                  rdraws: df ? (n.rd - last.rd) / df : 0, frame: n.f };
    rows.push(row);
    console.log(`[${row.s}s] frame ${n.f}: ${row.fps.toFixed(1)} frames/s, the game's thread busy ` +
                `${(100 * row.busy).toFixed(0)}% (${(1000 * row.busy / Math.max(row.fps, 1e-9)).toFixed(1)} ms a frame), ` +
                `${row.raf.toFixed(0)} animation frames/s; a frame: ${row.batches.toFixed(1)} batches, ` +
                `${row.rdraws.toFixed(1)} of their draws, ${row.draws.toFixed(1)} WebGL draws in all`);
    last = { t: now, ...n };
    nextReport += 5;
  }
}
const tail = rows.slice(1);
if (tail.length) {
  const avg = k => tail.reduce((a, r) => a + r[k], 0) / tail.length;
  console.log(`from 5 s on: ${avg('fps').toFixed(1)} frames/s, busy ${(100 * avg('busy')).toFixed(0)}% ` +
              `(${(1000 * avg('busy') / avg('fps')).toFixed(1)} ms a frame); a frame: ${avg('batches').toFixed(1)} batches, ` +
              `${avg('rdraws').toFixed(1)} of their draws, ${avg('draws').toFixed(1)} WebGL draws in all`);
}
if (opt.hash) fs.writeFileSync(opt.hash, hashes.join('\n') + '\n');
await ctx.close();
srv.close();
if (!opt.profile) fs.rmSync(profile, { recursive: true, force: true });
