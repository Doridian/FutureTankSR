// The page's script (port/web/page.ts): the touch controls.

/* ---- the touch controls: pad 1's buttons, or pad 2's (the 1|2
   button), or both pads' side by side (port/host/web.c reads
   Module.touchButtons and touchButtons2 each vertical blank; input.c's
   bits; Module.touchPad2 says pad 2 is connected) ---- */
const PAD: Record<PadButton, number> =
  { SELECT: 1, START: 8, UP: 16, RIGHT: 32, DOWN: 64, LEFT: 128, L2: 256, R2: 512, L1: 1024, R1: 2048,
    TRIANGLE: 4096, CIRCLE: 8192, CROSS: 16384, SQUARE: 32768 };
let touchPad = 0, touchSwitched = false;   /* the one pad's: which pad, the 1|2 button used */
let showTouch: () => void;
(function () {
  const T = $('touch');
  type Size = 'round' | 'dp' | 'sh' | 'mid' | 'sw';
  /* from the left (l), right (r) or the middle (c: the button's left edge
     from it), the bottom (b) or top (t) */
  interface At { l?: number; r?: number; c?: number; b?: number; t?: number }
  /* [button, label, class, position] */
  const BUTTONS: [PadButton, string, Size, At][] =
    [['UP', '▲', 'dp', { l: 76, b: 132 }], ['DOWN', '▼', 'dp', { l: 76, b: 20 }],
     ['LEFT', '◀', 'dp', { l: 20, b: 76 }], ['RIGHT', '▶', 'dp', { l: 132, b: 76 }],
     ['TRIANGLE', '△', 'round', { r: 78, b: 132 }], ['CROSS', '✕', 'round', { r: 78, b: 18 }],
     ['SQUARE', '□', 'round', { r: 136, b: 75 }], ['CIRCLE', '○', 'round', { r: 20, b: 75 }],
     ['L1', 'L1', 'sh', { l: 20, t: 12 }], ['L2', 'L2', 'sh', { l: 92, t: 12 }],
     ['R2', 'R2', 'sh', { r: 92, t: 12 }], ['R1', 'R1', 'sh', { r: 20, t: 12 }],
     ['SELECT', 'SELECT', 'mid', { c: -72, b: 14 }], ['START', 'START', 'mid', { c: 8, b: 14 }]];
  const SIZE: Record<Size, [number, number, number]> =
    { round: [58, 58, 22], dp: [54, 54, 16], sh: [64, 34, 14], mid: [64, 26, 11], sw: [48, 30, 13] };
  let bits = [0, 0];
  /* a held button: its pad and button */
  interface Held { p: number; b: PadButton }
  let held: Record<number, Held | null> = {};   /* pointer id -> { p: its pad, b: its button } */
  function isButton(b: string | undefined): b is PadButton { return b !== undefined && b in PAD; }
  /* (p: a pad, 0 or 1, or 'sw': the 1|2 button, whose b is SWITCH) */
  function button(parent: HTMLElement, p: number | 'sw', b: string, label: string, cls: Size, at: At, k: number): void {
    const d = document.createElement('div'), z = SIZE[cls];
    d.className = 'tb ' + cls;
    d.dataset.b = b;
    d.dataset.p = String(p);
    d.textContent = label;
    let css = 'width:' + z[0] * k + 'px;height:' + z[1] * k + 'px;font-size:' + Math.round(z[2] * k) + 'px;';
    if (at.l !== undefined) css += 'left:' + at.l * k + 'px;';
    if (at.r !== undefined) css += 'right:' + at.r * k + 'px;';
    if (at.c !== undefined) css += 'left:calc(50% + ' + at.c * k + 'px);';
    if (at.b !== undefined) css += 'bottom:' + at.b * k + 'px;';
    if (at.t !== undefined) css += 'top:' + at.t * k + 'px;';
    d.style.cssText = css;
    parent.appendChild(d);
  }
  /* one pad's buttons in parent, k their scale (a narrow screen's, or half
     of it) */
  function pad(parent: HTMLElement, p: number, k: number): void {
    BUTTONS.forEach(function (b) { button(parent, p, b[0], b[1], b[2], b[3], k); });
  }
  function build(): void {
    T.textContent = '';
    held = {};
    if (select('touchpads').value === 'two') {
      const half = (T.clientWidth || innerWidth) / 2, tall = T.clientHeight || innerHeight;
      [0, 1].forEach(function (p) {
        const h = document.createElement('div');
        h.className = 'half';
        T.appendChild(h);
        pad(h, p, Math.min(1, half / 380, tall / 250));
        const w = document.createElement('div');
        w.className = 'who';
        w.textContent = 'PAD ' + (p + 1);
        w.style.left = 'calc(50% - 20px)';
        h.appendChild(w);
      });
    } else {
      const k = Math.min(1, (T.clientWidth || innerWidth) / 420, (T.clientHeight || innerHeight) / 250);
      pad(T, touchPad, k);
      button(T, 'sw', 'SWITCH', (touchPad ? '2' : '1') + ' | ' + (touchPad ? '1' : '2'), 'sw', { c: -24, t: 12 }, k);
    }
    update();
  }
  function update(): void {
    bits = [0, 0];
    for (const id in held) { const h = held[id]; if (h) bits[h.p] |= PAD[h.b]; }
    Module.touchButtons = bits[0];
    Module.touchButtons2 = bits[1];
    Module.touchPad2 = !T.hidden && (select('touchpads').value === 'two' || touchSwitched) ? 1 : 0;
    T.querySelectorAll<HTMLElement>('.tb').forEach(function (d) {
      const b = d.dataset.b;
      d.classList.toggle('on', d.dataset.p !== 'sw' && isButton(b) && !!(bits[Number(d.dataset.p)] & PAD[b]));
    });
  }
  function at(e: PointerEvent): Held | null {
    const el = document.elementFromPoint(e.clientX, e.clientY);
    if (!(el instanceof HTMLElement) || !T.contains(el)) return null;
    const b = el.dataset.b;
    return isButton(b) && el.dataset.p !== 'sw' ? { p: Number(el.dataset.p), b: b } : null;
  }
  T.addEventListener('pointerdown', function (e) {
    if (!(e.target instanceof HTMLElement)) return;
    const d = e.target.dataset;
    if (!d.b) return;
    e.preventDefault();
    if (d.p === 'sw') {           /* the 1|2 button: the other pad */
      touchPad ^= 1;
      touchSwitched = true;
      build();
      return;
    }
    if (!isButton(d.b)) return;
    held[e.pointerId] = { p: Number(d.p), b: d.b };
    update();
  });
  /* a thumb slides from one button to the next (a touch's pointer is
     captured by the element it went down on: let go of it, and follow
     the pointer over the whole page) */
  T.addEventListener('gotpointercapture', function (e) {
    if (e.target instanceof Element) e.target.releasePointerCapture(e.pointerId);
  });
  addEventListener('pointermove', function (e) {
    if (!(e.pointerId in held)) return;
    held[e.pointerId] = at(e);
    update();
  });
  function up(e: PointerEvent): void { if (e.pointerId in held) { delete held[e.pointerId]; update(); } }
  (['pointerup', 'pointercancel'] as const).forEach(function (n) { addEventListener(n, up); });
  const coarse = 'matchMedia' in window && matchMedia('(pointer: coarse)').matches;
  let shown: string | null = null;
  showTouch = function () {
    const m = select('touchmode').value;
    T.hidden = !started || m === 'off' || (m === 'auto' && !coarse);
    const now = T.hidden ? '' : select('touchpads').value + ':' + (T.clientWidth || innerWidth) + 'x' + (T.clientHeight || innerHeight);
    if (now !== shown) { shown = now; if (!T.hidden) build(); }
    update();
  };
  addEventListener('resize', function () { showTouch(); });
})();
