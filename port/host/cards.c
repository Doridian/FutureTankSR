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
   never depends on the user's saves. */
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

int host_cards_option(int argc, char **argv, int *i) {
    const char *a = argv[*i];

    if ((strcmp(a, "--card1") == 0 || strcmp(a, "--card2") == 0) && *i + 1 < argc) {
        cards[a[6] - '1'].spec = argv[++*i];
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

    cards[slot].path = strdup(path);
    cards[slot].present = 1;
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

uint8_t *port_card_image(int slot) {
    if (slot < 0 || slot > 1 || !cards[slot].present) {
        return NULL;
    }
    return cards[slot].image;
}
