// The page's script (port/web/page.ts): the online match.

/* ---- the online match (docs/NETPLAY.md): Host or Join start the game
   with --netplay; a match's memory cards are blank (both players' must
   be the same), so the page's own card is left out ---- */
let netRole: 'host' | 'join' | null = null;
(function () {
  const q = new URLSearchParams(location.search);
  const keep = function (id: string, key: string) {
    const v = q.get(key) || localStorage.getItem('futuretanksr.net' + key);
    if (v) input(id).value = v;
    input(id).onchange = function () { localStorage.setItem('futuretanksr.net' + key, input(id).value); };
  };
  keep('netroom', 'room');
  keep('netserver', 'server');
  keep('netdelay', 'delay');
  keep('netrollback', 'rollback');
  keep('netice', 'ice');
  if (q.get('relay') === '1' || localStorage.getItem('futuretanksr.netrelay') === '1') input('netrelay').checked = true;
  input('netrelay').onchange = function () { localStorage.setItem('futuretanksr.netrelay', input('netrelay').checked ? '1' : '0'); };
  if (q.get('room')) $('net', HTMLDetailsElement).open = true;
  const go = function (role: 'host' | 'join') {
    if (!ready || !disc || disc.error) { showStatus('Choose the disc first'); return; }
    if (role === 'host' && !input('netroom').value.trim()) {
      const a = 'ABCDEFGHJKLMNPQRSTUVWXYZ';
      let c = '';
      for (let i = 0; i < 6; i++) c += a[Math.floor(Math.random() * a.length)];
      input('netroom').value = c;
    }
    if (role === 'join' && !input('netroom').value.trim()) { showStatus('The host\'s room code first'); return; }
    netRole = role;
    const link = location.origin + location.pathname + '?room=' + encodeURIComponent(input('netroom').value.trim()) +
      '&server=' + encodeURIComponent(input('netserver').value.trim()) +
      (input('netice').value.trim() ? '&ice=' + encodeURIComponent(input('netice').value.trim()) : '') +
      (input('netrelay').checked ? '&relay=1' : '');
    $('netlink').textContent = 'For player 2: ' + link;
    start();
  };
  $('nethost').onclick = function () { go('host'); };
  $('netjoin').onclick = function () { go('join'); };
})();
function netArgs(args: string[]): string[] {
  $('net').hidden = true;
  const matched = netRole || args.indexOf('--netplay') >= 0;
  if (!matched) return args;
  const k = args.indexOf('--card1');
  if (k >= 0) args.splice(k, 2);
  if (netRole) {
    args.push('--netplay', netRole, input('netroom').value.trim(), '--net-server', input('netserver').value.trim(),
              '--net-delay', String(parseInt(input('netdelay').value, 10) || 0));
    const rb = parseInt(input('netrollback').value, 10) || 0;
    if (rb > 0) args.push('--net-rollback', String(Math.min(rb, 16)));
    input('netice').value.trim().split(/\s+/).filter(Boolean).forEach(function (u) { args.push('--net-ice', u); });
    if (input('netrelay').checked) args.push('--net-relay');
    showStatus('Online match: room ' + input('netroom').value.trim() + ', waiting for the other player...');
  }
  return args;
}
