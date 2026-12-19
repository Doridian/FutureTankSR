// The page's script (port/web/page.ts), last part: the game started, and
// the page's own start (the kept disc).

/* ---- the game ---- */
function start(): void {
  if (started || !ready || !disc || disc.error) return;
  const d = disc;
  started = true;
  /* the .cue into the program's files (/disc), the .bin files the
     browser's (port/host/web.c reads them a piece at a time) */
  const files: Record<string, DiscFile> = Module.discFiles = {};
  d.files.forEach(function (f) { files['/disc/' + f.name] = f; });
  let image = '/disc/' + d.files[0].name;
  if (d.cue) {
    FS.writeFile('/disc/' + d.cue, d.cueText || '');
    image = '/disc/' + d.cue;
  }
  const v = function (id: string) { return field(id).value; };
  const r = chosenRenderer();
  let args = ['--card1', CARD, '--renderer', r];
  if (r === 'gl') {
    args.push('--scale', v('scale'), '--aspect', v('aspect'), '--hud', v('hud'));
    if (v('msaa') !== '0') args.push('--msaa', v('msaa'));
    args.push(on('dither') ? '--dither' : '--no-dither');
    if (!on('interp')) args.push('--no-interpolate');
    else if (v('fps') !== '0') args.push('--fps', v('fps'));
    if (!on('hdtext')) args.push('--no-hd-text');
    if (!on('hdhud')) args.push('--no-hd-hud');
    if (!on('subpixel')) args.push('--no-subpixel');
    if (!on('perspective')) args.push('--no-perspective');
    if (v('filter') !== 'nearest') args.push('--filter', v('filter'));
    if (!on('truecolor')) args.push('--no-true-color');
    if (v('filter2d') !== 'sharp') args.push('--2d-filter', v('filter2d'));
    if (hasPack()) args.push('--pack', PACK);
  }
  if (v('distance') !== '1') args.push('--draw-distance', v('distance'));
  args.push(on('skipintro') ? '--skip-intro' : '--no-skip-intro');
  if (!on('sound')) args.push('--no-sound');
  args.push(on('hqaudio') ? '--hq-audio' : '--no-hq-audio');
  if (v('analog') !== 'auto') args.push('--analog', v('analog'));
  args = args.concat(keyArgs());
  modArgs(args);
  /* more from the address: ?args=--renderer%20soft */
  const extra = new URLSearchParams(location.search).get('args');
  if (extra) args = args.concat(extra.split(' ').filter(Boolean));
  args = netArgs(args);
  args.push(image);
  console.log('futuretanksr ' + args.join(' '));
  $('start').hidden = true;
  $('intro').hidden = true;
  $('full').hidden = !document.fullscreenEnabled;
  showTouch();
  showStatus('Running: ' + d.version + ', the ' + (r === 'gl' ? 'accelerated' : 'software') + ' renderer.');
  Module.canvas.focus();
  Module.callMain!(args);   /* (ready: the runtime is there) */
  dispatchEvent(new Event('resize'));
}
$('play').onclick = start;
Module.canvas.addEventListener('click', function () { Module.canvas.focus(); });
/* the browser may start the sound suspended until the player's input
   (its autoplay rules): any key, click or touch resumes it */
function resumeAudio(): void {
  const ac = Module.audioContext || (Module.SDL2 && Module.SDL2.audioContext);
  if (ac && ac.state !== 'running' && ac.state !== 'closed') ac.resume();
}
['keydown', 'pointerdown', 'touchstart'].forEach(function (e) { addEventListener(e, resumeAudio, true); });
/* SDL takes the canvas's size from its CSS size on the window's resize
   events: any change of the stage (full screen, the panel) is passed on
   as one */
if (window.ResizeObserver)
  new ResizeObserver(function () { if (started) dispatchEvent(new Event('resize')); }).observe($('stage'));
$('full').onclick = function () {
  $('stage').requestFullscreen().then(function () {
    Module.canvas.focus();
  }).catch(function (e: Error) { showStatus('Full screen: ' + e.message); });
};

loadDisc().then(showDisc).catch(function (e: Error) { showStatus('The browser\'s storage: ' + e.message); });
