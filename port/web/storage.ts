// The page's script (port/web/page.ts): what is kept in IDBFS beside the
// memory card (the resource pack, the mods), the card's file and the
// slots while playing.

/* the files a file <input> was given, its first or none */
function firstFile(e: Event): File | undefined {
  const files = (e.target as HTMLInputElement).files;
  return files ? files[0] : undefined;
}

/* ---- the resource pack: one, in IDBFS beside the card ---- */
function hasPack(): boolean { try { FS.stat(PACK); return true; } catch (e) { return false; } }
function showPack(): void {
  const has = ready && hasPack();
  $('packname').textContent = has ? '(' + (localStorage.getItem('futuretanksr.packname') || 'pack.zip') + ')' : '';
  $('packforget').hidden = !has;
}
$('packpick').onchange = function (e) {
  const f = firstFile(e);
  if (!f) return;
  if (!ready) { showStatus('Choose the disc first: the pack is kept with the memory card'); return; }
  f.arrayBuffer().then(function (b) {
    FS.writeFile(PACK, new Uint8Array(b));
    localStorage.setItem('futuretanksr.packname', f.name);
    FS.syncfs(false, function (err) { if (err) showStatus('The browser didn\'t keep the pack: ' + err); });
    showPack();
  });
};
$('packforget').onclick = function () {
  if (ready && hasPack()) FS.unlink(PACK);
  FS.syncfs(false, function () {});
  showPack();
};

/* ---- the slots while playing: a card out, in, the two swapped
   (port/host/web.c's web_card_toggle, cards.c's host_card_toggle; at the
   game's next frame) ---- */
function cardSlots(): void {
  const present = Module._web_card_present;
  if (!started || !present) { $('cardslots').textContent = ''; return; }
  $('cardslots').textContent = '(slot 1 ' + (present(0) ? 'in' : 'empty') + ', slot 2 ' +
    (present(1) ? 'in' : 'empty') + ')';
}
([['card1toggle', 0], ['card2toggle', 1], ['cardswap', -1]] as [string, number][]).forEach(function (c) {
  $(c[0]).onclick = function () {
    const toggle = Module._web_card_toggle;
    if (!started || !toggle) { showStatus('The cards change while the game runs: press Play first'); return; }
    toggle(c[1]);
    setTimeout(function () {
      cardSlots();
      showStatus('Memory cards: ' + ($('cardslots').textContent || '').replace(/[()]/g, ''));
    }, 200);
  };
});

/* ---- the memory card's file: downloaded, or replaced by an uploaded
   one (put in as a new card when the game runs: port/host/web.c) ---- */
$('cardexport').onclick = function () {
  let d: Uint8Array;
  try { d = FS.readFile(CARD); } catch (e) { showStatus('No memory card yet: the game makes it when it starts'); return; }
  const a = document.createElement('a');
  a.href = URL.createObjectURL(new Blob([d as BlobPart], { type: 'application/octet-stream' }));
  a.download = 'futuretanksr-card1.mcd';
  a.click();
  setTimeout(function () { URL.revokeObjectURL(a.href); }, 1000);
};
$('cardimport').onchange = function (e) {
  const f = firstFile(e);
  (e.target as HTMLInputElement).value = '';
  if (!f) return;
  if (!ready) { showStatus('Choose the disc first: the card is kept with it'); return; }
  f.arrayBuffer().then(function (b) {
    const n = b.byteLength, K = 128 * 1024;
    if (n !== K && n !== K + 64 && n !== K + 3904) { showStatus(f.name + ' isn\'t a memory card image (128 KiB)'); return; }
    FS.writeFile(CARD, new Uint8Array(b));
    FS.syncfs(false, function (err) { if (err) showStatus('The browser didn\'t keep the card: ' + err); });
    if (started && Module._web_card_reload) Module._web_card_reload();
    showStatus('Memory card: ' + f.name + (started ? ', put in' : ''));
  });
};

/* ---- mods (docs/PORT.md, "Mods"): zips in IDBFS, in the order added ---- */
const MODS = '/save/mods';
/* a mod: its file in MODS, the name it was added as */
interface Mod { file: string; name: string }
function mods(): Mod[] {
  try {
    const m: unknown = JSON.parse(localStorage.getItem('futuretanksr.mods') || '[]');
    return Array.isArray(m) ? m as Mod[] : [];   /* (what the page wrote) */
  } catch (e) { return []; }
}
function showMods(): void {
  const m = ready ? mods() : [];
  $('modnames').textContent = m.length ? '(' + m.map(function (x) { return x.name; }).join(', ') + ')' : '';
  $('modforget').hidden = !m.length;
}
$('modpick').onchange = function (e) {
  const f = firstFile(e);
  (e.target as HTMLInputElement).value = '';
  if (!f) return;
  if (!ready) { showStatus('Choose the disc first: the mods are kept with the memory card'); return; }
  f.arrayBuffer().then(function (b) {
    try { FS.mkdir(MODS); } catch (err) { /* there */ }
    const m = mods(), file = Date.now() + '.zip';
    FS.writeFile(MODS + '/' + file, new Uint8Array(b));
    m.push({ file: file, name: f.name });
    localStorage.setItem('futuretanksr.mods', JSON.stringify(m));
    FS.syncfs(false, function (err) { if (err) showStatus('The browser didn\'t keep the mod: ' + err); });
    showMods();
  });
};
$('modforget').onclick = function () {
  mods().forEach(function (x) { try { FS.unlink(MODS + '/' + x.file); } catch (e) { /* gone */ } });
  localStorage.removeItem('futuretanksr.mods');
  FS.syncfs(false, function () {});
  showMods();
};
function modArgs(args: string[]): void {
  mods().forEach(function (x) {
    try { FS.stat(MODS + '/' + x.file); args.push('--mod', MODS + '/' + x.file); } catch (e) { /* gone */ }
  });
}
