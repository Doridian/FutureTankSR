/* FutureTankSR: --skip-intro, straight to the main menu (docs/PORT.md,
 * "Skipping the logos and the introductions").
 *
 * Before its main menu the game shows, in this order: eu's anti-piracy
 * screen (3370's main: PIRACY.TIM for 200 frames, which nothing cuts
 * short), the intro movie (STEEL.STR, 48EB4's func_80058ECC through
 * func_80012C48(0)) and the logos (3370's func_80014A0C: BG.TIM and
 * CHANT.TIM, 600 frames each).  The game's C asks port_skip_intro() at
 * each, under TARGET_PC, and leaves it out the game's own way:
 *  1. the anti-piracy screen: not shown (its TIM not loaded, its 200
 *     frames not waited);
 *  2. the movie: as when CROSS is held as it starts (func_80058ECC's own
 *     test): the stream isn't opened, no frame decoded;
 *  3. the logos: as when the pads' flags that end them are set
 *     (func_80014A0C's own first test): neither TIM loaded.
 * Everything around them (func_80012C48's sound and display set-up, the
 * front end's state machine) runs as before, and none of the three draws a
 * random number (no rand() call before the first mission: mission1's
 * --state-log), so the game reaches its main menu with the state it has
 * when a player skips them, less what showing them leaves behind (VRAM,
 * the movie player's and the pads' variables: docs/PORT.md has the
 * comparison).
 *
 * On by default with a window, as DozerEncore lets its logos be skipped;
 * off headless and with --input (a script plays the original's screens:
 * make port-check, shift-check), --skip-intro and --no-skip-intro choose.
 * The movie is left out once, at boot: the debug menu's movie player
 * still plays it.  The logos are left out each time the front end starts
 * again (SELECT and START in a mission).
 */
#include "host.h"

int host_skip_intro = -1; /* --skip-intro (1), --no-skip-intro (0); -1: on with a window, off headless or with --input */
int host_debug_menu;       /* --debug-menu */

/* --debug-menu: the game's own debug menu (8E34's func_800194E8: "Super
   Shields", "Split Screen", the sound test, "Load Level", "Test Movie"),
   opened once where the main menu would be shown, as the front end opens it
   from the main menu's item -2 when func_8002BCB8 is true (its D_801014CE
   0xE3).  A developer's tool: it changes the game's course, so it is never
   on by default, and a script with it is a script of its own. */
int port_debug_menu(void) {
    if (host_debug_menu != 1) {
        return 0;
    }
    host_debug_menu = 2;
    port_log("debug-menu: the debug menu in place of the main menu (frame %u)\n", port_vblanks);
    return 1;
}

int port_skip_intro(int what) {
    static int movie_done;

    if (host_skip_intro <= 0) {
        return 0;
    }
    if (what == 2) {
        if (movie_done) {
            return 0;
        }
        movie_done = 1;
    }
    port_log("skip-intro: %s left out (frame %u)\n",
             what == 1 ? "the anti-piracy screen" : what == 2 ? "the intro movie" : "the logos", port_vblanks);
    return 1;
}
