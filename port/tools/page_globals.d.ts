// The page's globals that web_check.mts's page.evaluate and addInitScript
// callbacks use (they run in the page): its script's (port/web/page.ts)
// and the counters web_check.mts adds itself.

declare var Module: FutureTankModule;
declare const glInfo: GlInfo;
declare function chosenRenderer(): string;

interface Window {
  __raf: number;     /* the animation frames so far */
  __draws: number;   /* WebGL's draw calls so far */
}
