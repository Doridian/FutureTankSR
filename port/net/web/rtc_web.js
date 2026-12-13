// libdatachannel's C API (port/net/web/rtc/rtc.h) over the browser's
// RTCPeerConnection, RTCDataChannel and WebSocket, for port/net/rtc.c on the
// page (docs/NETPLAY.md, "Transport"; emcc --js-library).  After
// datachannel-wasm's binding (the same author's as libdatachannel's).
//
// Every peer connection, data channel and websocket is an id, as in
// libdatachannel.  The browser's events don't call into the program: each
// is kept as a closure and run by rtc_web_pump(), which rtc.c's nt_poll calls
// on the game's thread, so a callback never runs inside an Asyncify sleep.
// libdatachannel negotiates by itself (a data channel made makes the offer,
// an offer set makes the answer), and so does this.
addToLibrary({
  $RTCW: {
    objs: {},
    next: 1,
    queue: [],
    level: 0,
    logCb: 0,
    add(o) {
      const id = RTCW.next++;
      o.id = id;
      o.ptr = 0;
      o.cb = {};
      RTCW.objs[id] = o;
      return id;
    },
    // a callback of the object's to call at the next pump, with these arguments
    // (strings and byte arrays are copied into the program's memory then)
    post(id, name, args) {
      RTCW.queue.push([id, name, args]);
    },
    log(level, msg) {
      if (level <= RTCW.level && RTCW.logCb) RTCW.queue.push([0, 'log', [level, msg]]);
    },
    iceServers(text) {
      // "stun:HOST:PORT", "turn:USER:PASS@HOST:PORT" (libdatachannel's) as the browser's
      return text.split('\n').filter(Boolean).map((s) => {
        const m = /^(turns?):([^:@]*):([^@]*)@(.*)$/.exec(s);
        return m ? { urls: m[1] + ':' + m[4], username: decodeURIComponent(m[2]), credential: decodeURIComponent(m[3]) }
          : { urls: s };
      });
    },
    dc(pcId, ch) {
      const id = RTCW.add({ kind: 'dc', h: ch, pc: pcId });
      ch.binaryType = 'arraybuffer';
      ch.onopen = () => RTCW.post(id, 'open', []);
      ch.onclose = () => RTCW.post(id, 'closed', []);
      ch.onerror = (e) => RTCW.post(id, 'error', [String((e && e.error && e.error.message) || 'error')]);
      ch.onmessage = (e) => RTCW.post(id, 'message', [e.data]);
      return id;
    },
    close(o) {
      try {
        if (o.kind === 'ws') { o.h.onopen = o.h.onclose = o.h.onerror = o.h.onmessage = null; o.h.close(); }
        else if (o.kind === 'dc') { o.h.onopen = o.h.onclose = o.h.onerror = o.h.onmessage = null; o.h.close(); }
        else { o.h.onicecandidate = o.h.onconnectionstatechange = o.h.ondatachannel = o.h.onnegotiationneeded = null; o.h.close(); }
      } catch (e) {}
      delete RTCW.objs[o.id];
    },
  },

  rtc_web_pump__deps: ['$RTCW', '$stringToNewUTF8', 'malloc', 'free'],
  rtc_web_pump: function () {
    const q = RTCW.queue;
    RTCW.queue = [];
    for (const [id, name, args] of q) {
      if (name === 'log') {
        const s = stringToNewUTF8(args[1]);
        {{{ makeDynCall('vip', 'RTCW.logCb') }}}(args[0], s);
        _free(s);
        continue;
      }
      const o = RTCW.objs[id];
      const cb = o && o.cb[name];
      if (!cb) continue;
      const tmp = [];
      const str = (s) => { const p = stringToNewUTF8(s); tmp.push(p); return p; };
      switch (name) {
        case 'open':
        case 'closed':
          {{{ makeDynCall('vip', 'cb') }}}(id, o.ptr);
          break;
        case 'error':
          {{{ makeDynCall('vipp', 'cb') }}}(id, str(args[0]), o.ptr);
          break;
        case 'message':
          if (typeof args[0] === 'string') {
            {{{ makeDynCall('vipip', 'cb') }}}(id, str(args[0]), -1, o.ptr);
          } else {
            const b = new Uint8Array(args[0]);
            const p = _malloc(b.length || 1);
            tmp.push(p);
            HEAPU8.set(b, p);
            {{{ makeDynCall('vipip', 'cb') }}}(id, p, b.length, o.ptr);
          }
          break;
        case 'desc':
          {{{ makeDynCall('vippp', 'cb') }}}(id, str(args[0]), str(args[1]), o.ptr);
          break;
        case 'cand':
          {{{ makeDynCall('vippp', 'cb') }}}(id, str(args[0]), str(args[1]), o.ptr);
          break;
        case 'state':
          {{{ makeDynCall('viip', 'cb') }}}(id, args[0], o.ptr);
          break;
        case 'dc':
          if (RTCW.objs[args[0]]) {{{ makeDynCall('viip', 'cb') }}}(id, args[0], o.ptr);
          break;
      }
      tmp.forEach((p) => _free(p));
    }
  },

  rtcInitLogger__deps: ['$RTCW'],
  rtcInitLogger: function (level, cb) {
    RTCW.level = level;
    RTCW.logCb = cb;
  },

  rtcCleanup__deps: ['$RTCW'],
  rtcCleanup: function () {
    Object.values(RTCW.objs).forEach((o) => RTCW.close(o));
    RTCW.queue = [];
  },

  rtcSetUserPointer__deps: ['$RTCW'],
  rtcSetUserPointer: function (id, ptr) {
    if (RTCW.objs[id]) RTCW.objs[id].ptr = ptr;
  },

  rtcw_pc_new__deps: ['$RTCW', '$UTF8ToString'],
  rtcw_pc_new: function (ice, relay) {
    if (typeof RTCPeerConnection === 'undefined') {
      RTCW.log(2, 'this browser has no WebRTC (RTCPeerConnection)');
      return -1;
    }
    let pc;
    try {
      pc = new RTCPeerConnection({ iceServers: RTCW.iceServers(UTF8ToString(ice)),
                                   iceTransportPolicy: relay ? 'relay' : 'all' });
    } catch (e) {
      RTCW.log(2, 'RTCPeerConnection: ' + e.message);
      return -1;
    }
    const id = RTCW.add({ kind: 'pc', h: pc, chain: Promise.resolve(), offering: false });
    const o = RTCW.objs[id];
    const fail = (what) => (e) => RTCW.log(2, 'peer connection ' + id + ': ' + what + ': ' + (e && e.message));
    // the description made here, set, then told (libdatachannel's local description callback)
    const describe = () => {
      const d = pc.localDescription;
      if (d) RTCW.post(id, 'desc', [d.sdp, d.type]);
    };
    o.describe = describe;
    o.fail = fail;
    pc.onnegotiationneeded = () => {
      // (the offerer's: its data channel made)
      if (o.offering) return;
      o.offering = true;
      o.chain = o.chain.then(() => pc.setLocalDescription()).then(describe).catch(fail('the offer'));
    };
    pc.onicecandidate = (e) => {
      if (e.candidate && e.candidate.candidate)
        RTCW.post(id, 'cand', [e.candidate.candidate, e.candidate.sdpMid == null ? '0' : e.candidate.sdpMid]);
    };
    const states = { new: 0, connecting: 1, connected: 2, disconnected: 3, failed: 4, closed: 5 };
    const state = () => {
      const s = pc.connectionState !== undefined ? pc.connectionState : pc.iceConnectionState;
      if (s in states) RTCW.post(id, 'state', [states[s]]);
    };
    if ('connectionState' in pc) pc.onconnectionstatechange = state;
    else pc.oniceconnectionstatechange = state;
    pc.ondatachannel = (e) => {
      const dc = RTCW.dc(id, e.channel);
      RTCW.post(id, 'dc', [dc]);
    };
    return id;
  },

  rtcDeletePeerConnection__deps: ['$RTCW'],
  rtcDeletePeerConnection: function (id) {
    const o = RTCW.objs[id];
    if (!o) return -1;
    // (its data channels go with it)
    Object.values(RTCW.objs).forEach((d) => { if (d.kind === 'dc' && d.pc === id) RTCW.close(d); });
    RTCW.close(o);
    return 0;
  },

  rtcSetLocalDescriptionCallback__deps: ['$RTCW'],
  rtcSetLocalDescriptionCallback: function (id, cb) { const o = RTCW.objs[id]; if (!o) return -1; o.cb.desc = cb; return 0; },
  rtcSetLocalCandidateCallback__deps: ['$RTCW'],
  rtcSetLocalCandidateCallback: function (id, cb) { const o = RTCW.objs[id]; if (!o) return -1; o.cb.cand = cb; return 0; },
  rtcSetStateChangeCallback__deps: ['$RTCW'],
  rtcSetStateChangeCallback: function (id, cb) { const o = RTCW.objs[id]; if (!o) return -1; o.cb.state = cb; return 0; },
  rtcSetDataChannelCallback__deps: ['$RTCW'],
  rtcSetDataChannelCallback: function (id, cb) { const o = RTCW.objs[id]; if (!o) return -1; o.cb.dc = cb; return 0; },
  rtcSetOpenCallback__deps: ['$RTCW'],
  rtcSetOpenCallback: function (id, cb) { const o = RTCW.objs[id]; if (!o) return -1; o.cb.open = cb; return 0; },
  rtcSetClosedCallback__deps: ['$RTCW'],
  rtcSetClosedCallback: function (id, cb) { const o = RTCW.objs[id]; if (!o) return -1; o.cb.closed = cb; return 0; },
  rtcSetErrorCallback__deps: ['$RTCW'],
  rtcSetErrorCallback: function (id, cb) { const o = RTCW.objs[id]; if (!o) return -1; o.cb.error = cb; return 0; },
  rtcSetMessageCallback__deps: ['$RTCW'],
  rtcSetMessageCallback: function (id, cb) { const o = RTCW.objs[id]; if (!o) return -1; o.cb.message = cb; return 0; },

  rtcSetRemoteDescription__deps: ['$RTCW', '$UTF8ToString'],
  rtcSetRemoteDescription: function (id, sdp, type) {
    const o = RTCW.objs[id];
    if (!o || o.kind !== 'pc') return -1;
    const pc = o.h;
    const d = { type: UTF8ToString(type), sdp: UTF8ToString(sdp) };
    o.chain = o.chain.then(() => pc.setRemoteDescription(d)).then(() => {
      // (an offer: the answer, as libdatachannel makes it)
      if (d.type === 'offer') return pc.setLocalDescription().then(o.describe);
    }).catch(o.fail('the remote description'));
    return 0;
  },

  rtcAddRemoteCandidate__deps: ['$RTCW', '$UTF8ToString'],
  rtcAddRemoteCandidate: function (id, cand, mid) {
    const o = RTCW.objs[id];
    if (!o || o.kind !== 'pc') return -1;
    // (libdatachannel takes "a=candidate:..." too; the browser doesn't)
    const c = { candidate: UTF8ToString(cand).replace(/^a=/, ''), sdpMid: UTF8ToString(mid) };
    o.chain = o.chain.then(() => o.h.addIceCandidate(c)).catch(o.fail('a remote candidate'));
    return 0;
  },

  rtcw_dc_new__deps: ['$RTCW', '$UTF8ToString'],
  rtcw_dc_new: function (pc, label, ordered, maxRetransmits) {
    const o = RTCW.objs[pc];
    if (!o || o.kind !== 'pc') return -1;
    const init = { ordered: !!ordered };
    if (maxRetransmits >= 0) init.maxRetransmits = maxRetransmits;
    try {
      return RTCW.dc(pc, o.h.createDataChannel(UTF8ToString(label), init));
    } catch (e) {
      RTCW.log(2, 'createDataChannel: ' + e.message);
      return -1;
    }
  },

  rtcDeleteDataChannel__deps: ['$RTCW'],
  rtcDeleteDataChannel: function (id) {
    const o = RTCW.objs[id];
    if (!o) return -1;
    RTCW.close(o);
    return 0;
  },

  rtcw_ws_new__deps: ['$RTCW', '$UTF8ToString'],
  rtcw_ws_new: function (url) {
    let ws;
    try {
      ws = new WebSocket(UTF8ToString(url));
    } catch (e) {
      RTCW.log(2, 'WebSocket: ' + e.message);
      return -1;
    }
    ws.binaryType = 'arraybuffer';
    const id = RTCW.add({ kind: 'ws', h: ws });
    ws.onopen = () => RTCW.post(id, 'open', []);
    ws.onclose = () => RTCW.post(id, 'closed', []);
    ws.onerror = () => RTCW.post(id, 'error', ['the websocket failed (' + ws.url + ')']);
    ws.onmessage = (e) => RTCW.post(id, 'message', [e.data]);
    return id;
  },

  rtcDeleteWebSocket__deps: ['$RTCW'],
  rtcDeleteWebSocket: function (id) {
    const o = RTCW.objs[id];
    if (!o) return -1;
    RTCW.close(o);
    return 0;
  },

  rtcSendMessage__deps: ['$RTCW', '$UTF8ToString'],
  rtcSendMessage: function (id, data, size) {
    const o = RTCW.objs[id];
    if (!o || o.kind === 'pc') return -1;
    const h = o.h;
    if (o.kind === 'ws' ? h.readyState !== 1 : h.readyState !== 'open') return -1;
    try {
      h.send(size < 0 ? UTF8ToString(data) : HEAPU8.slice(data, data + size));
    } catch (e) {
      return -1;
    }
    return 0;
  },

  rtcIsOpen__deps: ['$RTCW'],
  rtcIsOpen: function (id) {
    const o = RTCW.objs[id];
    if (!o) return 0;
    return o.kind === 'ws' ? o.h.readyState === 1 : o.kind === 'dc' ? o.h.readyState === 'open' : 0;
  },
});
