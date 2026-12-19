// What port/host's emcc --js-libraries (web_lib.ts, audio_lib.ts) use
// besides Emscripten's runtime (port/net/web/emscripten_lib.d.ts) and the
// page's Module (port/web/emscripten.d.ts): declarations only.

/* the page's Module, as the generated futuretanksr-<v>.js has it */
declare var Module: FutureTankModule;

/* Safari's AudioContext before it had the unprefixed one */
declare var webkitAudioContext: typeof AudioContext | undefined;

/* what audio_lib.ts's worklet uses of its scope (AudioWorkletGlobalScope,
   which the DOM's declarations don't describe), given to it as an argument */
interface AudioWorkletScope {
  readonly sampleRate: number;
  readonly currentTime: number;
  AudioWorkletProcessor: new () => { readonly port: MessagePort };
  registerProcessor(name: string, processor: new (options: AudioWorkletNodeOptions) => object): void;
}

/* the worklet's processorOptions: the source's rate, the clock's skew and
   the queue's target (s) */
interface WorkletOptions {
  srcRate: number;
  skew: number;
  target: number;
}

/* the worklet's counts, five times a second (into Module.audioStats) */
interface WorkletReport {
  underruns: number;
  silentFrames: number;
  trimmed: number;
  written: number;
  queuedMs: number;
  lowMs: number;
  apartMs: number;
  dipMs: number;
  targetMs: number;
  ratio: number;
  peak: number;
}
