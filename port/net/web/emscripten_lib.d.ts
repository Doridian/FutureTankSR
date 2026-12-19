// What an emcc --js-library (rtc_web.ts; port/host's web_lib.ts and
// audio_lib.ts) uses of Emscripten's library
// mechanism and runtime: declarations only.  The library's functions are
// copied into the generated futuretanksr-<v>.js, where these are globals
// (each named in the function's __deps).

/* emcc's: the library's object, merged into its own (src/lib/*.js) */
declare function addToLibrary(lib: Record<string, unknown>): void;

declare const HEAPU8: Uint8Array;
declare const HEAP16: Int16Array;
declare const HEAPF64: Float64Array;
declare function UTF8ToString(ptr: number, maxBytesToRead?: number): string;
declare function stringToNewUTF8(s: string): number;
declare function _malloc(size: number): number;
declare function _free(ptr: number): void;
/* a call of a function pointer of signature sig ('vip': void (int, void *)) */
declare function dynCall(sig: string, ptr: number, args?: number[]): unknown;
