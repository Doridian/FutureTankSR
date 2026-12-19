// The Emscripten runtime the page's script (port/web/*.ts) runs beside: the
// globals futuretanksr-<v>.js defines (FS, ENV, IDBFS) and what the page and
// the port (port/host/web_lib.ts, audio_lib.ts) keep on Module.  Declarations
// only: the runtime is the generated futuretanksr-<v>.js.  Also read by
// port/tools/web_check.mts, whose page.evaluate callbacks run in the page.

interface EmscriptenFS {
  mkdir(path: string): void;
  mount(type: object, options: object, mountpoint: string): void;
  syncfs(populate: boolean, callback: (err: unknown) => void): void;
  syncfs(callback: (err: unknown) => void): void;
  stat(path: string): object;
  unlink(path: string): void;
  readFile(path: string): Uint8Array;
  writeFile(path: string, data: string | ArrayBufferView): void;
}

declare var FS: EmscriptenFS;
declare var ENV: Record<string, string>;
declare var IDBFS: object;

/* Module.audioStats (port/host/audio.c's sound worklet's counts) */
interface AudioStats {
  rate: number;
  srcRate: number;
  underruns: number;
  silentFrames: number;
  trimmed: number;
  written: number;
  queuedMs: number;
  ratio: number;
  targetMs?: number;
  dipMs?: number;
  apartMs?: number;
  lowMs?: number;
  peak?: number;
  played?: number;     /* the reports with sound in them */
}

/* Module.webAudio: the sound's context, worklet and volume (audio_lib.ts) */
interface WebAudio {
  ctx: AudioContext;
  node: AudioWorkletNode | null;
  gain?: GainNode;
}

/* a file of the kept disc image (port/web/disc.ts) */
interface DiscFile {
  name: string;
  size: number;
  blob: Blob;
}

interface FutureTankModule {
  canvas: HTMLCanvasElement;
  print(s: string): void;
  printErr(s: string): void;
  setStatus(s: string): void;
  preRun: (() => void)[];
  onRuntimeInitialized(): void;
  /* the game wrote its memory card (port/host/web.c) */
  syncSave(): void;
  /* the on-screen buttons held: pad 1's, pad 2's; pad 2 connected (web.c) */
  touchButtons: number;
  touchButtons2: number;
  touchPad2: number;
  /* the disc's files by their path in /disc (web.c reads them) */
  discFiles?: Record<string, DiscFile>;
  /* the files web.c has open (by handle, from 1) and the cache of their
     1 MiB pieces, by "handle:piece" (port/host/web_lib.ts) */
  discHandles?: (DiscFile | null)[];
  discCache?: Map<string, Uint8Array>;
  /* the browser's turns (web_lib.ts's web_wait): the animation frames'
     last spacings (ms), the last frame's time, a count, the display's rate
     from them; the channel of a turn's message and what it resumes */
  __rafDt?: number[];
  __rafLast?: number;
  __rafN?: number;
  __rafHz?: number;
  __turnChan?: MessageChannel;
  __turnNext?: (() => void) | null;
  /* the sound (port/host/audio.c) */
  audioVolume?: number;
  webAudio?: WebAudio;
  audioContext?: AudioContext;
  audioStats?: AudioStats;
  SDL2?: { audioContext?: AudioContext };
  /* emcc's, once futuretanksr-<v>.js is loaded (EXPORTED_RUNTIME_METHODS,
     web.c's EMSCRIPTEN_KEEPALIVE functions) */
  callMain?(args: string[]): void;
  _web_frames?(): number;
  _web_waited_ms?(): number;
  _web_inbetweens?(): number;
  _web_gl_batches?(): number;
  _web_gl_draws?(): number;
  _web_card_reload?(): void;
  _web_card_toggle?(slot: number): void;
  _web_card_present?(slot: number): number;
}

/* the renderer the page finds (port/web/page.ts) */
interface GlInfo {
  ok: boolean;
  name?: string;
  why?: string;
}
