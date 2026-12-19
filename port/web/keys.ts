// The page's script (port/web/page.ts): the keyboard's mapping and the
// gamepads' note.

/* ---- the keyboard's mapping (port/host/input.c's, --key BUTTON=KEY with
   SDL's key names) ---- */
type PadButton = 'UP' | 'DOWN' | 'LEFT' | 'RIGHT' | 'CROSS' | 'CIRCLE' | 'SQUARE' | 'TRIANGLE' |
                 'L1' | 'R1' | 'L2' | 'R2' | 'START' | 'SELECT';
type KeyMap = Record<PadButton, string[]>;
const BUTTONS: [PadButton, string][] =
  [['UP', 'Up'], ['DOWN', 'Down'], ['LEFT', 'Left'], ['RIGHT', 'Right'], ['CROSS', '✕ Cross'],
   ['CIRCLE', '○ Circle'], ['SQUARE', '□ Square'], ['TRIANGLE', '△ Triangle'],
   ['L1', 'L1'], ['R1', 'R1'], ['L2', 'L2'], ['R2', 'R2'], ['START', 'Start'], ['SELECT', 'Select']];
function defaultKeys(): KeyMap {
  return { UP: ['Up'], DOWN: ['Down'], LEFT: ['Left'], RIGHT: ['Right'], CROSS: ['X', 'Space'], CIRCLE: ['C'],
           SQUARE: ['Z'], TRIANGLE: ['S'], L1: ['Q'], R1: ['W'], L2: ['A'], R2: ['D'], START: ['Return'],
           SELECT: ['Right Shift', 'Backspace'] };
}
let keys = defaultKeys();
try {
  const kept: unknown = JSON.parse(localStorage.getItem('futuretanksr.keys') || 'null');
  if (kept && typeof kept === 'object') {
    const k = kept as Partial<Record<PadButton, unknown>>;
    BUTTONS.forEach(function (b) {
      const ks = k[b[0]];
      /* (a list of key names: what saveKeys wrote) */
      if (Array.isArray(ks)) keys[b[0]] = ks.slice(0, 4).map(String);
    });
  }
} catch (e) {}
function saveKeys(): void { localStorage.setItem('futuretanksr.keys', JSON.stringify(keys)); drawKeys(); }
/* a key's DOM code as SDL names its scancode (SDL_GetScancodeFromName) */
function sdlName(code: string): string | null {
  let m: RegExpExecArray | null;
  if ((m = /^Key([A-Z])$/.exec(code))) return m[1];
  if ((m = /^Digit(\d)$/.exec(code))) return m[1];
  if ((m = /^Numpad(\d)$/.exec(code))) return 'Keypad ' + m[1];
  if ((m = /^F(\d+)$/.exec(code))) return code;
  if ((m = /^Arrow(Up|Down|Left|Right)$/.exec(code))) return m[1];
  if ((m = /^(Shift|Control|Alt|Meta)(Left|Right)$/.exec(code)))
    return m[2] + ' ' + ({ Shift: 'Shift', Control: 'Ctrl', Alt: 'Alt', Meta: 'GUI' } as Record<string, string>)[m[1]];
  return ({ Space: 'Space', Enter: 'Return', Backspace: 'Backspace', Tab: 'Tab', Comma: ',', Period: '.', Slash: '/',
            Semicolon: ';', Quote: '\'', BracketLeft: '[', BracketRight: ']', Backslash: '\\', Minus: '-', Equal: '=',
            Backquote: '`', Home: 'Home', End: 'End', PageUp: 'PageUp', PageDown: 'PageDown', Insert: 'Insert',
            Delete: 'Delete', NumpadEnter: 'Keypad Enter', NumpadAdd: 'Keypad +', NumpadSubtract: 'Keypad -',
            NumpadMultiply: 'Keypad *', NumpadDivide: 'Keypad /', NumpadDecimal: 'Keypad .',
            CapsLock: 'CapsLock' } as Record<string, string | undefined>)[code] || null;
}
let capture: [PadButton, boolean] | null = null;   /* [button, add] while waiting for a key */
function drawKeys(): void {
  const t = $('keytable', HTMLTableElement);
  t.textContent = '';
  BUTTONS.forEach(function (b) {
    const tr = t.insertRow(), name = tr.insertCell(), ks = tr.insertCell(), act = tr.insertCell();
    name.textContent = b[1];
    if (capture && capture[0] === b[0]) ks.innerHTML = '<i>press a key...</i>';
    else keys[b[0]].forEach(function (k) {
      const s = document.createElement('span');
      s.className = 'kbd';
      s.textContent = k;
      ks.appendChild(s);
    });
    ([['Set', false], ['Add', true]] as [string, boolean][]).forEach(function (a) {
      const bt = document.createElement('button');
      bt.type = 'button';
      bt.className = 'quiet small' + (capture && capture[0] === b[0] && capture[1] === a[1] ? ' capturing' : '');
      bt.textContent = a[0];
      bt.disabled = a[1] && keys[b[0]].length >= 4;
      bt.onclick = function () { capture = [b[0], a[1]]; drawKeys(); };
      act.appendChild(bt);
    });
  });
  keyHint();
}
addEventListener('keydown', function (e) {
  if (!capture) return;
  e.preventDefault();
  e.stopImmediatePropagation();
  if (e.code !== 'Escape') {
    const n = sdlName(e.code);
    if (!n) { showStatus('That key (' + e.code + ') can\'t be bound.'); return; }
    /* a key is one button's: taken from any other */
    const c = capture;
    BUTTONS.forEach(function (b) {
      if (b[0] !== c[0]) keys[b[0]] = keys[b[0]].filter(function (k) { return k !== n; });
    });
    if (c[1]) { if (keys[c[0]].indexOf(n) < 0) keys[c[0]].push(n); }
    else keys[c[0]] = [n];
  }
  capture = null;
  saveKeys();
}, true);
$('keyreset').onclick = function () { keys = defaultKeys(); capture = null; saveKeys(); };
function keyHint(): void {
  const k = function (b: PadButton) { return keys[b].join('/') || '(none)'; };
  $('keys').textContent = 'Arrows: ' + [k('UP'), k('LEFT'), k('DOWN'), k('RIGHT')].join(' ') + ', ✕ ' + k('CROSS') +
    ', ○ ' + k('CIRCLE') + ', □ ' + k('SQUARE') + ', △ ' + k('TRIANGLE') + ', L1 R1 L2 R2 ' +
    [k('L1'), k('R1'), k('L2'), k('R2')].join(' ') + ', Start ' + k('START') + ', Select ' + k('SELECT') +
    '; gamepads too (Settings, Controls).  Click the picture for the keyboard.';
}
function keyArgs(): string[] {
  const d = defaultKeys(), out: string[] = [];
  BUTTONS.forEach(function (b) {
    if (keys[b[0]].join('|') === d[b[0]].join('|')) return;
    if (!keys[b[0]].length) out.push('--key', b[0] + '=none');
    keys[b[0]].forEach(function (k) { out.push('--key', b[0] + '=' + k); });
  });
  return out;
}
drawKeys();
addEventListener('gamepadconnected', function () {
  const g = navigator.getGamepads ? navigator.getGamepads().filter((p): p is Gamepad => !!p) : [];
  $('padlist').textContent = '  Connected: ' + g.map(function (p) { return p.id.replace(/\s*\(.*$/, ''); }).join(', ') + '.';
});
