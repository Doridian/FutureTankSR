/* FutureTankSR: the host's own interfaces (port/host), between main.c, the
   disc, the executable's data, the window and the input. */
#ifndef HOST_H
#define HOST_H

#include <stdint.h>
#include <stdio.h>

#include "port.h"

/* the options (main.c) */
extern int host_headless;      /* --headless, or no SDL: no window */
extern int host_quiet;         /* -q */
extern long host_max_frames;   /* --frames N: stop after N vertical blanks (0: never) */
extern int host_no_pace;       /* --fast (headless's default): no waiting for the host's clock */
extern const char *host_shot_dir; /* --shots DIR: a BMP of the picture every --shot-every frames */
extern long host_shot_every;
extern long host_shot_from;    /* --shot-from N: no shots before frame N */
extern const char *host_renderer; /* --renderer soft|gl (default: gl with a window, soft headless) */
extern int host_gl_scale;      /* --scale N (0: --scale window, the default) */
extern int host_gl_msaa;       /* --msaa N */
extern int host_gl_dither;     /* --dither (1), --no-dither (0); -1: the GPU's at scale 1, none above */

extern int host_no_sound;      /* --no-sound: no audio device (the sound is still made: --wav) */
extern int host_hq_audio;      /* --hq-audio (1), --no-hq-audio (0): audio.c */
extern int host_audio_rate;    /* --audio-rate N (0: the device's) */
extern const char *host_aspect; /* --aspect (NULL: window with a window, 4:3 headless); --no-widescreen 4:3 */
extern int host_hud_centre;    /* --hud centre */
extern int host_debug_menu;    /* --debug-menu: intro.c */
extern int host_skip_intro;    /* --skip-intro (1), --no-skip-intro (0): intro.c */
extern double host_draw_distance; /* --draw-distance N (0: max): distance.c */

extern int host_view_player;   /* --view N: player N-1's own view of two players (-1: split screen) */
extern int host_windows;       /* --windows 2: each player's own view in a window of its own */

/* views.c: --view (its walk of DrawOTag's table attached) */
void host_views_init(void);
void host_views_report(void);

/* distance.c: --draw-distance (its walk of DrawOTag's table attached) */
void host_distance_init(void);
void host_heap_report(void); /* distance.c: the game heap's least room, at the end */
void host_distance_report(void);

/* audio.c: the SPU's output to SDL and --wav's file; the CD drive's clock */
void host_audio_init(const char *wav_path);

/* disc.c */
void host_disc_open(const char *path);
int host_disc_try(const char *path);
const char *host_disc_error(void);
uint8_t *host_disc_load(const char *name, uint32_t *size);

/* exefill.c: the executable's data the C declares and the asm defined
   (gen/exe_fill.c's table), from the disc's executable */
void host_exe_fill(void);

/* video.c: the window (SDL), the picture from VRAM's display area; init
   attaches the renderer to libgpu */
void host_video_init(void);
void host_video_frame(void);  /* the picture to the window; events */
void host_video_events(void); /* the window's events alone */
void host_frame_point(void);  /* a point in the game's frame where the page may show it (main.c, interp.c) */
void host_video_inbetween(void); /* an in-between image (interp.c) to the window */
int host_quit_requested(void);
uint32_t host_frame_hash(void);
void host_frame_shot(const char *path);
/* two windows (--windows 2, views.c): the second window's target begun
   (*r: the renderer to draw it with, NULL the attached one, which now
   draws into it; 0: none), its picture taken and the target ended; its
   picture as a BMP (the first window's when there is none) */
struct PsxRenderer;
int host_video_alt_begin(const struct PsxRenderer **r);
void host_video_alt_end(void);
void host_frame_shot2(const char *path);

/* video_gl.c: --renderer gl (the window's GL context, or an offscreen one
   headless, and port/gpu's GL renderer); 0 when it can't run here */
int host_gl_init(void);
const uint32_t *host_gl_picture(int *w, int *h); /* RGBA bytes at the internal resolution */
void host_gl_present(void);
int host_gl_display_hz(void);      /* the window's display's refresh (0: unknown, headless) */
/* two windows (video.c): the twin begun for picture slot (0 or 1) at VRAM's
   x, y, w, h (0: no twin), and ended, the picture taken (into the second
   window's framebuffer for slot; with want_rgba, also as RGBA bytes,
   returned); slot's picture (-1: the first window's) to the second window */
int host_gl_alt_begin(int slot, int x, int y, int w, int h);
const uint32_t *host_gl_alt_end(int slot, int want_rgba, int *w, int *h);
void host_gl_present2(int slot);
double host_gl_bench(void);       /* --bench: the GL renderer's counts this frame (prof.h), the GPU's ms of a recent frame (-1: none) */

/* wide.c: widescreen (--aspect's value: 0 for 4:3, -1 the window's; the
   GL renderer's hooks) */
double host_aspect_parse(const char *s);
struct PsxGl;
void host_wide_attach(struct PsxGl *gl);
double host_wide_aspect(void); /* the wide picture's aspect now (4:3 when it is off) */
/* libgpu's hint hook: --hd-text's glyphs and the HUD's sides, chained */
void host_hints_attach(void);

/* state.c: --state-log, the game's variables digested each frame */
void host_state_open(const char *path);
void host_state_dump_at(long frame);
void host_state_frame(uint32_t frame);
int host_state_on(void);
void host_state_skip(void);
void host_state_hold(void);             /* (rollback: the lines held until confirmed) */
void host_state_release(uint32_t upto); /* the held lines of the frames below upto */
void host_state_call(int hook, uint32_t value); /* rand(), srand() (port_timing_check) */
void host_digest_open(const char *path); /* --digest-log (digest.c) */
void host_digest_at(const char *list);
int host_digest_on(void);
void host_digest_frame(uint32_t frame, uint32_t picture);
void host_digest_point(uint32_t frame); /* (timing.c: the emulator's VSync call in frame) */

/* input.c: the keyboard and game controllers as the two pads */
void host_input_event(const void *sdl_event);
void host_input_poll(void);
/* --input: controller 1 from a script (tools/src/psx_run.c's format) */
void host_input_script(const char *path);
void host_input_script_pad(const char *path, int pad); /* --input2: controller 2's */
void host_input_pads(const char *path); /* --pads: both, an online match's (--net-log) */
/* --key BUTTON=KEY: the keyboard's mapping (SDL's key names) */
void host_input_key(const char *spec);
/* --analog auto|on|off: the DualShock's analog mode (input.c) */
void host_input_analog(const char *mode);
int host_input_analog_local(int port, uint8_t sticks[4]);
void host_input_analog_set(int port, int kind, const uint8_t sticks[4]);

/* netplay.c: an online match (--netplay): its options (1 when argv[*i]
   is one, *i moved past its value), the set-up before the cards and the
   intro's choice, the room joined and the hellos agreed (before the
   game's main), the pads each frame (down: the two pads' buttons, active
   high, as the local sources made them; the match's, both peers' the
   same, put in their place), the end */
extern int host_net_on;
extern int host_net_local;     /* this instance's player, 0 or 1 */
int host_net_option(int argc, char **argv, int *i);
/* rollback.c: the game on a fiber, snapshots (-DPORT_ROLLBACK=ON) */
int host_rb_option(int argc, char **argv, int *i);
/* fn(arg) on the host's loop (the game's fiber switched away meanwhile);
   a plain call outside rollback's fiber */
void host_rb_on_loop(void (*fn)(void *), void *arg);
#ifdef PORT_ROLLBACK
extern int host_resim, host_rb_check, host_rb_fiber, host_rb_slots;
extern void (*host_rb_hook)(void);
void host_rb_save(uint32_t frame);
void host_rb_restore(uint32_t frame);
void host_rb_yield(void);
void host_rb_run(void (*entry)(void));
void host_rb_report(void);
#else
#define host_resim 0
#endif
uint32_t *host_audio_frac(void);
const char *host_net_transport(void);  /* the build's transport, for --version ("none": no --netplay) */
void host_net_preinit(void);
void host_net_init(void);
void host_net_pads(uint16_t down[2]);
void host_net_finish(void);

/* timing.c: --timing, the emulator's timing (psx_run's $PSX_RUN_TRACE);
   --timing-hooks lists the hooks for psx_run (the PlayStation's symbol,
   the name, the flags) */
void port_timing_load(const char *path);
void port_timing_list(FILE *o);

/* mods.c: --mod PATH (1 when argv[*i] is one, *i moved past its value);
   after the disc is open, the mods read and their files put in the
   disc's (host_mods_sector: a mod's sector at lba, NULL if none;
   host_mods_file: a file the disc's directory has at *lba, a mod's lba
   and size in its place); the mods' digest (0: none) */
int host_mods_option(int argc, char **argv, int *i);
void host_mods_open(void);
uint64_t host_mods_digest(void);
const uint8_t *host_mods_sector(uint32_t lba);
void host_mods_file(uint32_t *lba, uint32_t *size);

/* cards.c: the memory cards' files; --card1/--card2 (1 when argv[*i] is
   one, *i moved past its value) */
int host_cards_option(int argc, char **argv, int *i);
void host_cards_init(void);
/* a card changed while running (slot 0 or 1, spec out, in, none, blank or
   a file; slot -1: the two swapped), at the next frame's start
   (host_cards_frame, from input.c's poll) */
void host_card_change(int slot, const char *spec);
void host_cards_frame(void);
int host_card_present(int slot);
/* slot's card file (NULL: none, a blank card or never one) */
const char *host_card_path(int slot);
/* the file a slot without one gets from the card menu (malloc'd; NULL: a
   blank card): card1.mcd or card2.mcd beside the other slot's file, else in
   the data directory */
char *host_card_new_path(int slot);
/* the card menu's (menu.c) and the page's (web.c) one action on a slot: its
   card taken out, or put back in (its file, else host_card_new_path's);
   nothing while a change for it waits for the next frame */
void host_card_toggle(int slot);
/* menu.c: the memory cards' menu on the window (F8; a gamepad's touchpad
   or misc button, or both sticks pressed) */
extern int host_menu_open;
int host_menu_event(const void *sdl_event); /* 1: the menu took the event */
void host_menu_draw_gl(int dw, int dh);     /* over the picture, before the swap (video_gl.c) */
void host_menu_draw_sdl(void *sdl_renderer); /* over the picture, before the present (video.c) */
/* the player's data directory (malloc'd, no trailing separator; NULL: none):
   $XDG_DATA_HOME/futuretanksr or ~/.local/share/futuretanksr,
   %APPDATA%\FutureTankSR, ~/Library/Application Support/FutureTankSR */
char *host_data_dir(void);
void host_make_dirs(const char *path); /* each directory above the file `path` */

/* discfind.c: the disc when none is given (a package started from its
   icon): the one picked before, or the system's file dialog; NULL headless
   or without SDL.  host_error_box: a fatal message in a box too, with a
   window */
const char *host_find_disc(void);
void host_error_box(const char *msg);

#ifdef _WIN32
/* win32.c: Windows' side (docs/PORT.md, "Windows") */
void host_win32_console(void);  /* the console let go when it is only ours (started from Explorer) */
int host_win32_sync(FILE *f);   /* the file's data to the disk (fsync's) */
int host_win32_replace(const char *from, const char *to); /* rename over `to` (MoveFileEx) */
#endif

#ifdef PORT_WASM_WEB
/* web.c: the page's side (the WebAssembly build in a browser) */
int host_web_file_open(const char *path, double *size); /* a .bin the player gave: its handle, 0: none */
int host_web_file_read(int h, long off, void *buf, int n);
int host_web_turn(double next);    /* main.c's pace: a browser's turn while `next` is ahead */
void host_web_turn_once(void);     /* a browser's turn now (main.c's pictures inside the game's frame) */
int host_web_display_hz(void);
double host_web_turn_time(void);   /* when the last turn came: the refresh the picture made in it shows after */     /* the display's rate, from the animation frames (0: unknown) */
void host_web_cards_written(void); /* a card's file changed: to IndexedDB */
void host_web_inbetween_shown(void); /* main.c presented an in-between image (counted for the page's tests) */
uint16_t host_web_touch_buttons(int pad); /* the page's on-screen buttons held, pad 0's or 1's (pad bits, active high) */
int host_web_touch_pad2(void);           /* the on-screen buttons have connected pad 2 */
#endif

#endif /* HOST_H */
