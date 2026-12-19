// The page's sound (port/host/audio.c, "the page's sound: an AudioWorklet",
// which says how it plays): the AudioContext, the worklet that plays the
// samples from a ring of its own, and the buffers posted to it.  An emcc
// --js-library (addToLibrary), compiled by tsc into the build folder
// (port/CMakeLists.txt); audio.c declares these functions extern.
addToLibrary({
  /* the context at `rate` (<= 0: the device's) and the worklet, started
     (asynchronously); its rate, or 0 without AudioWorklet (no secure
     context: the sound then goes through SDL) */
  web_audio_open__sig: 'iidd',
  web_audio_open: function (rate: number, skew: number, target: number): number {
    const AC = globalThis.AudioContext || globalThis.webkitAudioContext;
    if (!AC || !globalThis.AudioWorkletNode || !globalThis.isSecureContext) return 0;
    let ctx: AudioContext;
    if (rate > 0) {
      try { ctx = new AC({ sampleRate: rate, latencyHint: 'interactive' }); }
      catch (e) { ctx = new AC({ latencyHint: 'interactive' }); }
    } else {
      ctx = new AC({ latencyHint: 'interactive' });
      rate = ctx.sampleRate;
    }
    if (!ctx.audioWorklet) { ctx.close(); return 0; }
    const A: WebAudio = Module.webAudio = { ctx: ctx, node: null };
    Module.audioContext = ctx;
    Module.audioStats = { rate: ctx.sampleRate, srcRate: rate, underruns: 0, silentFrames: 0, trimmed: 0, written: 0, queuedMs: 0, ratio: 1 };
    /* the processor, as source (the page stays one file), run in the
       worklet's scope (globalThis there: AudioWorkletGlobalScope) */
    const src = '(' + (function (g: AudioWorkletScope) {
      class Ring extends g.AudioWorkletProcessor {
        cap: number; buf: Float32Array; w: number; r: number; base: number; target0: number; target: number;
        targetMax: number; decay: number; ms: number; band: number; start: number; max: number; last: number[];
        playing: boolean; level: number; low: number; wmin: number; wn: number; ratio: number;
        underruns: number; silent: number; trimmed: number; n: number; lastPut: number; maxApart: number;
        dip: number; peak: number;
        constructor(o: AudioWorkletNodeOptions) {
          super();
          const q = o.processorOptions as WorkletOptions;
          this.cap = 1 << 16;                 /* frames: 1.5 s at 44100 Hz */
          this.buf = new Float32Array(this.cap * 2);
          this.w = 0;                         /* frames written, ever */
          this.r = 0;                         /* the read position (frames, fractional) */
          this.base = q.srcRate / g.sampleRate * q.skew;    /* source frames an output frame */
          this.target0 = q.srcRate * q.target; /* the low point steered to (source frames) */
          this.target = this.target0;         /* raised after a long wait, back down slowly */
          this.targetMax = Math.max(this.target0, q.srcRate * 0.150);
          this.decay = q.srcRate * 0.001;     /* 1 ms a second of playing */
          this.ms = q.srcRate * 0.001;
          this.band = q.srcRate * 0.005;
          this.start = this.target + 10 * this.ms;    /* queued before playing (again) */
          this.max = Math.max(q.srcRate * 0.250, this.target + 100 * this.ms);
          this.last = [0, 0];                 /* the last frame played (a fade from it when dry) */
          this.playing = false;
          this.level = 0;                     /* the level, averaged */
          this.low = 0;                       /* its low points, averaged */
          this.wmin = 1e9; this.wn = 0;       /* the low point of the last 32 quanta */
          this.ratio = this.base;
          this.underruns = 0; this.silent = 0; this.trimmed = 0; this.n = 0;
          this.lastPut = -1; this.maxApart = 0;   /* the longest wait for a buffer (s), since the last report */
          this.dip = 1e9;                     /* the lowest level, since the last report */
          this.peak = 0;                      /* the loudest sample played, since the last report */
          this.port.onmessage = (e: MessageEvent<Int16Array>) => { this.put(e.data); };
        }
        put(f: Int16Array): void {
          const n = f.length >> 1, cap = this.cap, b = this.buf;
          if (this.w + n - this.r > cap - 4) return;          /* (full: only past the trim) */
          for (let i = 0, j = (this.w % cap) * 2; i < n; i++) {
            b[j] = f[2 * i] / 32768; b[j + 1] = f[2 * i + 1] / 32768;
            j += 2;
            if (j === cap * 2) j = 0;
          }
          this.w += n;
          if (this.lastPut >= 0) {
            const apart = g.currentTime - this.lastPut;
            if (apart > this.maxApart) this.maxApart = apart;
            /* a wait longer than the queue is steered to keep: keep
               more from now on (a load, a slow device) */
            const need = apart * g.sampleRate * this.base + 10 * this.ms;
            if (apart < 1 && need > this.target + this.band) this.raise(need);   /* (not a hidden page) */
          }
          this.lastPut = g.currentTime;
        }
        raise(t: number): void {
          this.target = Math.min(t, this.targetMax);
          this.start = this.target + 10 * this.ms;
          this.max = Math.max(this.max, this.target + 100 * this.ms);
        }
        process(inputs: Float32Array[][], outputs: Float32Array[][]): boolean {
          const L = outputs[0][0], R = outputs[0][1] || L, n = L.length, cap = this.cap, b = this.buf;
          let avail = this.w - this.r, i = 0;
          if (avail > this.max) {             /* far behind: on from 40 ms back */
            this.r = this.w - this.start;
            avail = this.start;
            this.playing = false;
            this.trimmed++;
          }
          if (!this.playing && avail >= this.start) {
            this.playing = true;
            this.level = avail;
            this.low = this.target;
            this.wmin = 1e9; this.wn = 0;
          }
          if (this.playing) {
            /* the level, and its low points (each just before the
               next buffer came), over about a second */
            const dt = n / g.sampleRate;
            if (this.target > this.target0) {
              this.target = Math.max(this.target0, this.target - this.decay * dt);
              this.start = this.target + 10 * this.ms;
            }
            this.level += (avail - this.level) * dt;
            if (avail < this.wmin) this.wmin = avail;
            if (avail < this.dip) this.dip = avail;
            if (++this.wn === 32) {
              this.low += (this.wmin - this.low) * 32 * dt;
              this.wmin = 1e9; this.wn = 0;
            }
            const off = this.low - this.target;
            if (off > this.band || off < -this.band) {
              let adj = off / this.target * 0.01;
              if (adj > 0.005) adj = 0.005;
              if (adj < -0.005) adj = -0.005;
              this.ratio = this.base * (1 + adj);
            } else if (this.base === 1 && this.r !== Math.floor(this.r)) {
              /* back in the band: on to the next whole sample, a
                 ten-thousandth faster (under half a second), and
                 from there the samples as they are */
              this.ratio = 1.0001;
            } else {
              this.ratio = this.base;
            }
            let r = this.r;
            const ratio = this.ratio, end = this.w - 2;
            if (ratio === 1 && r === Math.floor(r)) {
              for (; i < n && r < end; i++, r++) {
                const k = (r % cap) * 2;
                L[i] = b[k]; R[i] = b[k + 1];
              }
            } else {
              for (; i < n && r < end; i++, r += ratio) {
                const i0 = Math.floor(r), t = r - i0;
                const km = ((i0 - 1 + cap) % cap) * 2, k0 = (i0 % cap) * 2;
                const k1 = ((i0 + 1) % cap) * 2, k2 = ((i0 + 2) % cap) * 2;
                for (let c = 0; c < 2; c++) {
                  const p0 = b[km + c], p1 = b[k0 + c], p2 = b[k1 + c], p3 = b[k2 + c];
                  const v = p1 + 0.5 * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0)));
                  if (c) R[i] = v; else L[i] = v;
                }
              }
            }
            for (let q = 0; q < i; q++) if (Math.abs(L[q]) > this.peak) this.peak = Math.abs(L[q]);
            if (i > 0) { this.last[0] = L[i - 1]; this.last[1] = R[i - 1]; }
            if (ratio === 1.0001 && r - Math.floor(r) < n * 0.0001)
              r = Math.floor(r);          /* (a shift of a hundredth of a sample) */
            this.r = r;
            if (i < n) {                    /* run dry: more kept from now on */
              this.playing = false;
              this.underruns++;
              this.raise(this.target + 20 * this.ms);
            }
          }
          if (i < n) {
            /* silence, faded to from the last frame (no click) */
            let l = this.last[0], rr = this.last[1];
            this.silent += n - i;
            for (; i < n; i++) { l *= 0.97; rr *= 0.97; L[i] = l; R[i] = rr; }
            this.last[0] = l; this.last[1] = rr;
          }
          if (++this.n % 64 === 0) {          /* (5 times a second at 44.1 kHz) */
            const report: WorkletReport = {
              underruns: this.underruns, silentFrames: this.silent, trimmed: this.trimmed, written: this.w,
              queuedMs: this.level / (this.base * g.sampleRate) * 1000,
              lowMs: this.low / (this.base * g.sampleRate) * 1000, apartMs: this.maxApart * 1000,
              dipMs: this.dip / (this.base * g.sampleRate) * 1000,
              targetMs: this.target / (this.base * g.sampleRate) * 1000,
              ratio: this.ratio / this.base, peak: this.peak };
            this.port.postMessage(report);
          }
          if (this.n % 64 === 0) { this.maxApart = 0; this.dip = 1e9; this.peak = 0; }
          return true;
        }
      }
      g.registerProcessor('port-audio', Ring);
    }).toString() + ')(globalThis);';
    const url = URL.createObjectURL(new Blob([src], { type: 'text/javascript' }));
    ctx.audioWorklet.addModule(url).then(function () {
      const options: WorkletOptions = { srcRate: rate, skew: skew, target: target };
      const node = new AudioWorkletNode(ctx, 'port-audio', { numberOfInputs: 0, outputChannelCount: [2],
                                                            processorOptions: options });
      node.port.onmessage = function (e: MessageEvent<WorkletReport>) {
        const s = Module.audioStats!, d = e.data;
        s.underruns = d.underruns; s.silentFrames = d.silentFrames; s.trimmed = d.trimmed;
        s.queuedMs = d.queuedMs; s.lowMs = d.lowMs; s.ratio = d.ratio; s.written = d.written;
        s.peak = Math.max(s.peak || 0, d.peak); s.played = (s.played || 0) + (d.peak > 0 ? 1 : 0);
        s.apartMs = Math.max(s.apartMs || 0, d.apartMs);
        s.dipMs = Math.min(s.dipMs === undefined ? 1e9 : s.dipMs, d.dipMs);
        s.targetMs = d.targetMs;
      };
      const gain = ctx.createGain();
      gain.gain.value = Module.audioVolume === undefined ? 1 : Module.audioVolume;
      node.connect(gain);
      gain.connect(ctx.destination);
      A.gain = gain;
      A.node = node;
    }).catch(function (e: unknown) { console.warn('audio: ' + e); });
    return rate;
  },

  /* a buffer (frames of host-order s16 pairs) to the worklet: none until it
     has started */
  web_audio_push__sig: 'vpi',
  web_audio_push: function (p: number, frames: number): void {
    const A = Module.webAudio;
    if (!A || !A.node) return;
    const s = HEAP16.slice(p >> 1, (p >> 1) + frames * 2);  /* (the worklet makes them floats) */
    A.node.port.postMessage(s, [s.buffer]);
  },
});
