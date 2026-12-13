/* FutureTankSR: the memory cards as files (docs/PORT.md, "Memory cards").
   Each slot holds a card image of 128 KiB, the card's 1024 frames of 128
   bytes as the hardware stores them (psx-spx, "Memory Card Data Format"):
   the format emulators use (.mcd, .mcr, .srm), so a card is interchangeable
   with theirs.  DexDrive's (.gme: a 3904-byte header) and the .mem/.vgs
   images (64 bytes) are read too, their header kept when written.

   A card file that doesn't exist is created, formatted as PCSX-ReARMed
   formats a new card (the header frame, 15 free directory frames, 20
   broken-sector frames, the rest zeros).  port/psyq's libcard and the
   BIOS's "bu" files change the image in memory and call port_card_flush()
   at the end of each operation that changed it: the whole image is
   written to a temporary file beside it, which then replaces the card file
   (rename), so a card file is never left half written.

   Options (main.c hands them over): --card1 and --card2, each a file,
   `none` (no card in the slot) or `blank` (a formatted card that is kept
   in memory only).  With a window, slot 1 defaults to card1.mcd in the
   user's data directory ($XDG_DATA_HOME/futuretanksr, else
   ~/.local/share/futuretanksr; %APPDATA%\FutureTankSR on Windows,
   ~/Library/Application Support/FutureTankSR on macOS) and slot 2
   to none; headless runs default to a blank card in slot 1 and none in
   slot 2, as tools/src/psx_run.c runs the emulator, so that a test run
   never depends on the user's saves.

   While running, a card can be taken out, put back, swapped with the other
   slot's or replaced (host_card_change): with a window, F9 and F10 take
   slot 1's and slot 2's card out and put it back, F11 swaps the two, and a
   card file dropped on the window goes in slot 1 (slot 2 with Shift),
   and F8 opens a menu for the same (menu.c, host_card_toggle: a slot
   that never had a file gets card1.mcd or card2.mcd, host_card_new_path);
   the page's settings import a card (web.c); --card-event FRAME,SLOT,SPEC
   does the same at a frame, for tests (SLOT 1 or 2, SPEC out, in, none,
   blank or a file; or FRAME,swap).  A change is made at the start of a
   frame, between the game's card operations, which each finish within a
   frame (libcard.c), and a card put in has its new-card flag set, as the
   hardware sets it on insertion, so the game sees a new card.  A card
   taken out keeps its image (a blank one too) for when it is put back; a
   file's is read again then.  Not in an online match (its cards must be
   the same on both sides).  --card-timing: the card's own time
   (libcard.c). */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#endif

#include "host.h"

#define CARD_SIZE (128 * 1024)

static struct {
    const char *spec;    /* the option's value, NULL: the default */
    char *path;          /* the file, NULL: none (no card, or blank) */
    int present;
    uint8_t image[CARD_SIZE];
    uint8_t header[3904]; /* a .gme's or .mem's header, kept */
    size_t header_len;
} cards[2];

/* the changes asked for (host_card_change), made at the next frame */
#define MAX_CHANGES 64
static struct change {
    uint32_t frame;      /* 0: the next */
    int slot;            /* 0, 1; -1: swap */
    char *spec;          /* out, in, none, blank, a file */
} changes[MAX_CHANGES];
static int nchanges;

static void queue(uint32_t frame, int slot, const char *spec) {
    if (nchanges == MAX_CHANGES) {
        port_log("cards: too many changes at once: one left out\n");
        return;
    }
    changes[nchanges].frame = frame;
    changes[nchanges].slot = slot;
    changes[nchanges].spec = spec ? strdup(spec) : NULL;
    nchanges++;
}

int host_cards_option(int argc, char **argv, int *i) {
    const char *a = argv[*i];

    if ((strcmp(a, "--card1") == 0 || strcmp(a, "--card2") == 0) && *i + 1 < argc) {
        cards[a[6] - '1'].spec = argv[++*i];
        return 1;
    }
    if (strcmp(a, "--card-timing") == 0) {
        port_card_timing = 1;
        return 1;
    }
    if (strcmp(a, "--card-event") == 0 && *i + 1 < argc) {
        const char *v = argv[++*i];
        char slot[8] = "";
        unsigned frame;
        int n = 0;

        if (sscanf(v, "%u,%7[^,]%n", &frame, slot, &n) < 2 || frame == 0) {
            port_fatal("--card-event %s: FRAME,SLOT,SPEC or FRAME,swap\n", v);
        }
        if (strcmp(slot, "swap") == 0) {
            queue(frame, -1, NULL);
        } else if ((strcmp(slot, "1") == 0 || strcmp(slot, "2") == 0) && v[n] == ',' && v[n + 1]) {
            queue(frame, slot[0] - '1', v + n + 1);
        } else {
            port_fatal("--card-event %s: FRAME,SLOT,SPEC or FRAME,swap\n", v);
        }
        return 1;
    }
    return 0;
}

/* a new card: as PCSX-ReARMed's libretro frontend makes one (its
   init_memcard), which is what Psy-Q's _card_format writes but for the
   broken-sector frames' next-block field (0xFFFF here, 0 from
   _card_format) */
static void format_blank(uint8_t *m) {
    int i, j;

    memset(m, 0, CARD_SIZE);
    m[0] = 'M';
    m[1] = 'C';
    for (i = 1; i < 16; i++) {
        uint8_t *f = m + i * 128;

        f[0] = 0xA0;
        f[8] = f[9] = 0xFF;
    }
    for (i = 16; i < 36; i++) {
        uint8_t *f = m + i * 128;

        f[0] = f[1] = f[2] = f[3] = 0xFF;
        f[8] = f[9] = 0xFF;
    }
    for (i = 0; i < 36; i++) {
        uint8_t *f = m + i * 128, x = 0;

        for (j = 0; j < 127; j++) {
            x ^= f[j];
        }
        f[127] = x;
    }
}

void host_make_dirs(const char *path) {
    char buf[1024];
    char *p;

    snprintf(buf, sizeof(buf), "%s", path);
    for (p = buf + 1; *p; p++) {
        if (*p == '/' || *p == '\\') {
            char c = *p;

            *p = 0;
#ifdef _WIN32
            _mkdir(buf);
#else
            mkdir(buf, 0777);
#endif
            *p = c;
        }
    }
}

char *host_data_dir(void) {
    const char *base = NULL;
    const char *sub = "futuretanksr";
#ifndef _WIN32
    char buf[1024];
#endif

#ifdef _WIN32
    base = getenv("APPDATA");
    sub = "FutureTankSR";
#elif defined(__APPLE__)
    const char *home = getenv("HOME");

    if (home && *home) {
        snprintf(buf, sizeof(buf), "%s/Library/Application Support", home);
        base = buf;
    }
    sub = "FutureTankSR";
#else
    const char *xdg = getenv("XDG_DATA_HOME");
    const char *home = getenv("HOME");

    if (xdg && *xdg) {
        base = xdg;
    } else if (home && *home) {
        snprintf(buf, sizeof(buf), "%s/.local/share", home);
        base = buf;
    }
#endif
    if (!base) {
        return NULL;
    }
    {
        char path[1100];

        snprintf(path, sizeof(path), "%s/%s", base, sub);
        return strdup(path);
    }
}

static char *default_path(void) {
    char *dir = host_data_dir();
    char path[1200];

    if (!dir) {
        return NULL;
    }
    snprintf(path, sizeof(path), "%s/card1.mcd", dir);
    free(dir);
    return strdup(path);
}

void port_card_flush(int slot) {
    char tmp[1100];
    FILE *f;
    int ok;

    if (slot < 0 || slot > 1 || !cards[slot].present || !cards[slot].path) {
        return;
    }
    snprintf(tmp, sizeof(tmp), "%s.tmp", cards[slot].path);
    f = fopen(tmp, "wb");
    if (!f) {
        port_log("card %d: %s: %s (not saved)\n", slot + 1, tmp, strerror(errno));
        return;
    }
    ok = fwrite(cards[slot].header, 1, cards[slot].header_len, f) == cards[slot].header_len &&
         fwrite(cards[slot].image, 1, CARD_SIZE, f) == CARD_SIZE && fflush(f) == 0;
#ifdef _WIN32
    ok = ok && host_win32_sync(f);
#else
    ok = ok && fsync(fileno(f)) == 0;
#endif
    ok = fclose(f) == 0 && ok;
    /* (Windows' rename doesn't replace a file: MoveFileEx, win32.c) */
#ifdef _WIN32
    if (!ok || !host_win32_replace(tmp, cards[slot].path)) {
#else
    if (!ok || rename(tmp, cards[slot].path) != 0) {
#endif
        port_log("card %d: %s: %s (not saved)\n", slot + 1, cards[slot].path, strerror(errno));
        remove(tmp);
    }
#ifdef PORT_WASM_WEB
    host_web_cards_written();
#endif
}

static void load(int slot, const char *path) {
    FILE *f = fopen(path, "rb");
    long size;

    if (cards[slot].path != path) {
        free(cards[slot].path);
        cards[slot].path = strdup(path);
    }
    cards[slot].present = 1;
    cards[slot].header_len = 0;
    if (!f) {
        if (errno != ENOENT) {
            port_fatal("card %d: %s: %s\n", slot + 1, path, strerror(errno));
        }
        host_make_dirs(path);
        format_blank(cards[slot].image);
        port_log("card %d: %s (new, formatted)\n", slot + 1, path);
        port_card_flush(slot);
        return;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size == CARD_SIZE + 3904 || size == CARD_SIZE + 64) {
        cards[slot].header_len = (size_t) (size - CARD_SIZE);
    } else if (size != CARD_SIZE) {
        port_fatal("card %d: %s is %ld bytes, not a memory card image (128 KiB)\n", slot + 1, path, size);
    }
    if (fread(cards[slot].header, 1, cards[slot].header_len, f) != cards[slot].header_len ||
        fread(cards[slot].image, 1, CARD_SIZE, f) != CARD_SIZE) {
        port_fatal("card %d: %s: can't read it\n", slot + 1, path);
    }
    fclose(f);
    port_log("card %d: %s\n", slot + 1, path);
}

int host_cards_blank; /* an online match (netplay.c): blank cards, not kept, unless --card1 says */

void host_cards_init(void) {
    int slot;

    for (slot = 0; slot < 2; slot++) {
        const char *spec = cards[slot].spec;
        char *def = NULL;

        if (!spec) {
            if (slot == 1) {
                spec = "none";
            } else if (host_headless || host_cards_blank) {
                spec = "blank";
            } else {
                def = default_path();
                spec = def ? def : "blank";
            }
        }
        if (strcmp(spec, "none") == 0) {
            cards[slot].present = 0;
        } else if (strcmp(spec, "blank") == 0) {
            cards[slot].present = 1;
            format_blank(cards[slot].image);
        } else {
            load(slot, spec);
        }
        free(def);
    }
}

/* ---- while running ---------------------------------------------------- */

void host_card_change(int slot, const char *spec) {
    if (host_net_on) {
        port_log("cards: not in an online match (both sides' cards must be the same)\n");
        return;
    }
    queue(0, slot, spec);
}

static void apply(const struct change *c) {
    int slot = c->slot;

    if (slot < 0) {
        static uint8_t tmp[sizeof(cards[0])];

        memcpy(tmp, &cards[0], sizeof(cards[0]));
        memcpy(&cards[0], &cards[1], sizeof(cards[0]));
        memcpy(&cards[1], tmp, sizeof(cards[0]));
        port_log("frame %u: the cards swapped (slot 1: %s, slot 2: %s)\n", port_vblanks + 1,
                 cards[0].present ? (cards[0].path ? cards[0].path : "blank") : "none",
                 cards[1].present ? (cards[1].path ? cards[1].path : "blank") : "none");
        port_card_changed(0);
        port_card_changed(1);
        return;
    }
    if (strcmp(c->spec, "out") == 0 || strcmp(c->spec, "none") == 0) {
        if (strcmp(c->spec, "none") == 0) {
            free(cards[slot].path);
            cards[slot].path = NULL;
            format_blank(cards[slot].image);
        }
        if (cards[slot].present) {
            cards[slot].present = 0;
            port_log("frame %u: card %d taken out\n", port_vblanks + 1, slot + 1);
            port_card_changed(slot);
        }
        return;
    }
    if (strcmp(c->spec, "in") == 0) {
        if (cards[slot].present) {
            return;
        }
        if (cards[slot].path) {
            load(slot, cards[slot].path);
        } else {
            cards[slot].present = 1;
        }
        port_log("frame %u: card %d put in (%s)\n", port_vblanks + 1, slot + 1,
                 cards[slot].path ? cards[slot].path : "blank");
    } else if (strcmp(c->spec, "blank") == 0) {
        free(cards[slot].path);
        cards[slot].path = NULL;
        cards[slot].header_len = 0;
        format_blank(cards[slot].image);
        cards[slot].present = 1;
        port_log("frame %u: card %d: a blank card put in\n", port_vblanks + 1, slot + 1);
    } else {
        load(slot, c->spec);
        port_log("frame %u: card %d put in\n", port_vblanks + 1, slot + 1);
    }
    port_card_changed(slot);
}

void host_cards_frame(void) {
    int i, n = 0;

    for (i = 0; i < nchanges; i++) {
        if (changes[i].frame == 0 || changes[i].frame <= port_vblanks + 1) {
            apply(&changes[i]);
            free(changes[i].spec);
        } else {
            changes[n++] = changes[i];
        }
    }
    nchanges = n;
}

int host_card_present(int slot) {
    return slot >= 0 && slot < 2 && cards[slot].present;
}

const char *host_card_path(int slot) {
    return slot >= 0 && slot < 2 ? cards[slot].path : NULL;
}

char *host_card_new_path(int slot) {
    const char *other = cards[slot ^ 1].path;
    char path[1200];

    if (other) {
        const char *sep = strrchr(other, '/');
#ifdef _WIN32
        const char *bs = strrchr(other, '\\');

        if (bs && (!sep || bs > sep)) {
            sep = bs;
        }
#endif
        /* (never the other slot's own file: a card is in one slot) */
        if (sep) {
            snprintf(path, sizeof(path), "%.*s/card%d.mcd", (int) (sep - other), other, slot + 1);
            if (strcmp(path, other) != 0) {
                return strdup(path);
            }
        }
    }
    {
        char *dir = host_data_dir();

        if (!dir) {
            return NULL;
        }
        snprintf(path, sizeof(path), "%s/card%d.mcd", dir, slot + 1);
        free(dir);
        return other && strcmp(path, other) == 0 ? NULL : strdup(path);
    }
}

void host_card_toggle(int slot) {
    int i;

    if (slot < 0 || slot > 1) {
        return;
    }
    for (i = 0; i < nchanges; i++) {
        if (changes[i].frame == 0 && (changes[i].slot == slot || changes[i].slot < 0)) {
            return;
        }
    }
    if (cards[slot].present) {
        host_card_change(slot, "out");
    } else if (cards[slot].path) {
        host_card_change(slot, "in");
    } else {
        char *path = host_card_new_path(slot);

        host_card_change(slot, path ? path : "in");
        free(path);
    }
}

uint8_t *port_card_image(int slot) {
    if (slot < 0 || slot > 1 || !cards[slot].present) {
        return NULL;
    }
    return cards[slot].image;
}
