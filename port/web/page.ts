// The page's script (port/web/shell.html), first part: its helpers and
// state, Module (emcc's settings for futuretanksr-<v>.js, loaded later by
// disc.ts's loadModule), the settings and the renderer.  The page's
// scripts (tsconfig.json's files, in that order) are global scripts, not
// modules: the build (port/CMakeLists.txt) puts them in that order into the
// page's one <script>, as they were before they were TypeScript.  Module,
// glInfo and chosenRenderer are read by name from outside too
// (futuretanksr-<v>.js; port/tools/web_check.mts).

/* an element of shell.html, which must be there (and be a `type` if one is
   given) */
function $<T extends HTMLElement = HTMLElement>(id: string, type?: { new (): T; prototype: T }): T {
  const el = document.getElementById(id);
  if (!el || (type && !(el instanceof type)))
    throw new Error('shell.html has no #' + id + (type ? ' (' + type.name + ')' : ''));
  return el as T;
}
function input(id: string): HTMLInputElement { return $(id, HTMLInputElement); }
function select(id: string): HTMLSelectElement { return $(id, HTMLSelectElement); }
const statusEl = $('status');
/* (not `status`: that is window.status, which the DOM declares) */
function showStatus(s: string): void { statusEl.textContent = s; }
const CARD = '/save/card1.mcd';
const PACK = '/save/pack.zip';   /* a resource pack (docs/PORT.md), kept with the card */
const VERSIONS: Record<string, [string, string]> =
  { 'SCUS_949.02': ['us', 'US, SCUS-94902'], 'SCES_010.23': ['eu', 'European, SCES-01023'] };
let ready = false, started = false, syncTimer = 0, disc: Disc | null = null, loading: string | null = null;

/* (var: futuretanksr-<v>.js declares it again, `var Module = typeof Module
   != 'undefined' ? Module : {}`, and takes this one) */
var Module: FutureTankModule = {
  canvas: $('canvas', HTMLCanvasElement),
  print: function (s) { console.log(s); },
  printErr: function (s) { console.warn(s); if (/^futuretanksr:/.test(s)) showStatus(s); },
  setStatus: function (s) { if (!started && s) showStatus(s); },
  preRun: [function () {
    /* ?env=NAME=VALUE,... for the port's environment */
    const e = new URLSearchParams(location.search).get('env');
    if (e) e.split(',').forEach(function (kv) {
      const i = kv.indexOf('=');
      if (i > 0) ENV[kv.slice(0, i)] = kv.slice(i + 1);
    });
  }],
  onRuntimeInitialized: function () {
    FS.mkdir('/save');
    FS.mount(IDBFS, {}, '/save');
    FS.mkdir('/disc');
    FS.syncfs(true, function (err) {
      if (err) console.warn('IndexedDB (the card):', err);
      ready = true;
      showPack();
      showMods();
      showDisc(disc);
    });
  },
  /* the game wrote its memory card (port/host/web.c): to IndexedDB once
     the burst of writes is over */
  syncSave: function () {
    clearTimeout(syncTimer);
    syncTimer = setTimeout(function () {
      FS.syncfs(false, function (err) { if (err) console.warn('saving the card:', err); });
    }, 500);
  },
  touchButtons: 0,    /* the on-screen buttons held: pad 1's, pad 2's (web.c) */
  touchButtons2: 0,
  touchPad2: 0,       /* pad 2 connected by the on-screen buttons */
};

/* ---- the settings (localStorage), each the default of a window
   (docs/PORT.md, "Planned": each enhancement on) ---- */
const SETTINGS = ['renderer', 'scale', 'aspect', 'hud', 'msaa', 'dither', 'interp', 'fps', 'hdtext', 'hdhud', 'subpixel',
                  'perspective', 'filter', 'filter2d', 'truecolor', 'distance', 'skipintro', 'sound', 'volume',
                  'hqaudio', 'touchmode', 'touchpads', 'analog'];
const defaults: Record<string, string> = {};
/* a setting's element: an <input> (a checkbox, the volume's range) or a <select> */
function field(id: string): HTMLInputElement | HTMLSelectElement {
  const el = $(id);
  if (!(el instanceof HTMLInputElement || el instanceof HTMLSelectElement))
    throw new Error('shell.html: #' + id + ' is no <input> or <select>');
  return el;
}
function val(id: string): string {
  const el = field(id);
  return el instanceof HTMLInputElement && el.type === 'checkbox' ? (el.checked ? '1' : '0') : el.value;
}
function setVal(id: string, v: string): void {
  const el = field(id);
  if (el instanceof HTMLInputElement && el.type === 'checkbox') el.checked = v === '1';
  else { el.value = v; if (el.value !== String(v)) el.value = defaults[id]; }   /* (not one of its choices) */
}
function on(id: string): boolean { return input(id).checked; }
/* the row of the settings an element is in */
function row(id: string): Element {
  const r = $(id).closest('.row');
  if (!r) throw new Error('shell.html: #' + id + ' is in no .row');
  return r;
}
SETTINGS.forEach(function (id) {
  defaults[id] = val(id);
  const v = localStorage.getItem('futuretanksr.' + id);
  if (v !== null) setVal(id, v);
  $(id).addEventListener(id === 'volume' ? 'input' : 'change', function () {
    localStorage.setItem('futuretanksr.' + id, val(id));
    settingsChanged(id);
  });
});
function settingsChanged(id: string): void {
  if (id === 'volume') setVolume();
  if (id === 'touchmode' || id === 'touchpads') showTouch();
  greyOut();
}
function greyOut(): void {
  const soft = chosenRenderer() === 'soft';
  ['scale', 'aspect', 'hud', 'msaa', 'dither', 'interp', 'fps', 'hdtext', 'hdhud', 'subpixel', 'perspective', 'filter',
   'filter2d', 'packpick', 'truecolor'].forEach(function (id) { row(id).classList.toggle('grey', soft); });
  row('fps').classList.toggle('grey', soft || !on('interp'));
  row('volume').classList.toggle('grey', !on('sound'));
  row('hqaudio').classList.toggle('grey', !on('sound'));
}
function setVolume(): void {
  const v = +input('volume').value / 100;
  Module.audioVolume = v * v;     /* (a slider that sounds even) */
  const A = Module.webAudio;
  if (A && A.gain) A.gain.gain.value = Module.audioVolume;
}
setVolume();
$('resetall').onclick = function () {
  SETTINGS.forEach(function (id) { setVal(id, defaults[id]); localStorage.removeItem('futuretanksr.' + id); });
  keys = defaultKeys();
  saveKeys();
  setVolume(); showTouch(); greyOut();
};
$('opensettings').onclick = function () {
  $('restart').hidden = !started;
  cardSlots();
  $('settings', HTMLDialogElement).showModal();
};

/* ---- the renderer: WebGL 2 where the GPU runs it, else the software
   renderer (no WebGL 2, or one the CPU draws: SwiftShader, llvmpipe) ---- */
const glInfo: GlInfo = (function (): GlInfo {
  const c = document.createElement('canvas');
  let gl: WebGL2RenderingContext | null = null, fast: WebGL2RenderingContext | null = null, name = '';
  try { fast = c.getContext('webgl2', { failIfMajorPerformanceCaveat: true }); } catch (e) {}
  try { gl = fast || document.createElement('canvas').getContext('webgl2'); } catch (e) {}
  if (!gl) return { ok: false, why: 'this browser has no WebGL 2' };
  try {
    const x = gl.getExtension('WEBGL_debug_renderer_info');
    name = String(gl.getParameter(x ? x.UNMASKED_RENDERER_WEBGL : gl.RENDERER) || '');
  } catch (e) {}
  const lose = gl.getExtension('WEBGL_lose_context');
  if (lose) lose.loseContext();
  const cpu = /swiftshader|llvmpipe|softpipe|lavapipe|software|basic render/i.exec(name);
  if (cpu)
    return { ok: false, name: name, why: 'this browser\'s WebGL 2 runs on the CPU (' + cpu[0] + ')' };
  if (!fast)
    return { ok: false, name: name, why: 'the browser says its WebGL 2 is slow here (no GPU acceleration)' };
  return { ok: true, name: name };
})();
function chosenRenderer(): string {
  const r = select('renderer').value;
  return r === 'auto' ? (glInfo.ok ? 'gl' : 'soft') : r;
}
function rendererNote(): void {
  $('rauto').textContent = glInfo.ok ? 'Automatic: accelerated (' + (glInfo.name || 'WebGL 2') + ').' :
    'Automatic: software, as ' + glInfo.why + '.';
  const n = $('rnote');
  n.hidden = glInfo.ok || select('renderer').value !== 'auto';
  n.textContent = 'Note: ' + glInfo.why + ', so the page uses the software renderer (the PlayStation\'s picture, ' +
    'without the enhancements).  Settings, Display, Renderer to choose the accelerated one anyway.';
}
$('renderer').addEventListener('change', rendererNote);
rendererNote();
greyOut();
