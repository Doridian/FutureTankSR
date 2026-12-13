/* FutureTankSR: the disc when none is given on the command line (a package
   started from its icon, docs/PORT.md "Packages").  With a window to come,
   the disc the player picked before (disc-path.<v>.txt in the data
   directory, cards.c's host_data_dir), or the system's file dialog asks
   for it (Windows' open dialog, osascript's `choose file` on macOS, zenity
   or kdialog on Linux), or, where there is none of those, a window of the
   port's own takes it dropped on it (what it wants in its title: SDL's
   message box can't be counted on there).  A disc is taken only if it is
   Steel Reign's of this build's version (disc.c's host_disc_try); another
   is refused and it asks again.  Headless, or without SDL, nothing is
   asked: the disc is the command line's.

   From Fuse64's port/host/romfind.c (the same author's, AGPL-3.0; it is
   DozerEncore's), for a disc image in place of a ROM. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

#if defined(PORT_HAVE_SDL) && !defined(__EMSCRIPTEN__)

#include <SDL.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#else
#include <sys/wait.h>
#endif

#if VERSION_EU
#define DISC_NAME "Steel Reign (Europe)"
#else
#define DISC_NAME "Steel Reign (USA)"
#endif

void host_error_box(const char *msg) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "FutureTankSR", msg, NULL);
}

/* this build's disc: Steel Reign's, of this version (nothing kept open:
   main.c opens it again) */
static int ours(const char *path) {
    return host_disc_try(path) && strcmp(port_disc_version(), PORT_VERSION_NAME) == 0;
}

static void chomp(char *s) {
    size_t n = strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r'))
        s[--n] = 0;
}

#define PROMPT "Choose your " DISC_NAME " disc image (its .cue sheet)"

/* the system's file dialog; the path picked (malloc'd), or NULL (*none:
   there is no dialog to ask with) */
static char *ask(int *none) {
    *none = 0;
#if defined(_WIN32)
    char path[MAX_PATH] = "";
    OPENFILENAMEA ofn;
    memset(&ofn, 0, sizeof ofn);
    ofn.lStructSize = sizeof ofn;
    ofn.lpstrFilter = "Disc images (*.cue;*.bin)\0*.cue;*.bin\0All files\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = sizeof path;
    ofn.lpstrTitle = PROMPT;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameA(&ofn) ? strdup(path) : NULL;
#else
    static const char *const cmds[] = {
#ifdef __APPLE__
        "osascript -e 'POSIX path of (choose file with prompt \"" PROMPT "\")' 2>/dev/null",
#else
        "zenity --file-selection --title='" PROMPT "' "
        "--file-filter='Disc images | *.cue *.bin' --file-filter='All files | *' 2>/dev/null",
        "kdialog --getopenfilename . 'Disc images (*.cue *.bin)' --title '" PROMPT "' 2>/dev/null",
#endif
    };
    for (size_t i = 0; i < sizeof cmds / sizeof cmds[0]; i++) {
        FILE *p = popen(cmds[i], "r");
        if (!p)
            continue;
        char path[4096] = "";
        int got = fgets(path, sizeof path, p) != NULL;
        int rc = pclose(p);
        chomp(path);
        if (got && rc == 0 && *path)
            return strdup(path);
        if (rc != -1 && WIFEXITED(rc) && WEXITSTATUS(rc) != 127)
            return NULL; /* (the dialog ran, and was cancelled) */
    }
    *none = 1;
    return NULL;
#endif
}

/* Where there is no dialog (no zenity or kdialog): a window that takes the
   disc dropped on it, what it wants in its title.  The file dropped
   (malloc'd); NULL: no window (closing it quits). */
static char *drop(const char *err) {
    /* (main is the program's own, not SDL_main) */
    SDL_SetMainReady();
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0) {
        port_log("no file dialog, and no window either: %s\n", SDL_GetError());
        return NULL;
    }
    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);
    char title[512];
    snprintf(title, sizeof title, "FutureTankSR: %s%sdrop your %s disc's .cue on this window", err ? err : "",
             err ? " " : "", DISC_NAME);
    SDL_Window *win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 720, 300, 0);
    char *got = NULL;
    if (win) {
        SDL_Surface *s = SDL_GetWindowSurface(win);
        if (s) {
            SDL_FillRect(s, NULL, SDL_MapRGB(s->format, 0x20, 0x20, 0x24));
            SDL_UpdateWindowSurface(win);
        }
        SDL_Event e;
        while (!got && SDL_WaitEvent(&e)) {
            if (e.type == SDL_QUIT) {
                port_log("no disc: start futuretanksr with your %s disc's .cue as its argument, or drop it on "
                         "its window\n",
                         DISC_NAME);
                exit(1); /* (the player closed it: no box) */
            }
            if (e.type == SDL_DROPFILE) {
                got = strdup(e.drop.file);
                SDL_free(e.drop.file);
            } else if (e.type == SDL_WINDOWEVENT && s && e.window.event == SDL_WINDOWEVENT_EXPOSED) {
                SDL_UpdateWindowSurface(win);
            }
        }
        SDL_DestroyWindow(win);
    } else {
        port_log("no file dialog, and no window either: %s\n", SDL_GetError());
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return got;
}

const char *host_find_disc(void) {
    if (host_headless)
        return NULL;
    char *dir = host_data_dir();
    if (!dir)
        return NULL;
    size_t n = strlen(dir) + 32;
    char *kept = malloc(n);
    snprintf(kept, n, "%s/disc-path." PORT_VERSION_NAME ".txt", dir);
    free(dir);
    char path[4096] = "";
    FILE *f = fopen(kept, "r");
    if (f) {
        if (!fgets(path, sizeof path, f))
            *path = 0;
        fclose(f);
        chomp(path);
        if (*path && ours(path)) {
            free(kept);
            return strdup(path);
        }
    }
    char *picked = NULL;
    int none = 0;
    char err[256] = "";
    for (;;) {
        if (!none)
            picked = ask(&none);
        if (none)
            picked = drop(*err ? err : NULL);
        if (!picked)
            port_fatal("no disc: start futuretanksr with your %s disc's .cue as its argument, or pick it when it "
                       "asks\n",
                       DISC_NAME);
        if (ours(picked))
            break;
        if (none) {
            const char *base = strrchr(picked, '/');
            snprintf(err, sizeof err, "%s isn't the %s disc.", base ? base + 1 : picked, DISC_NAME);
        } else {
            host_error_box("That isn't the " DISC_NAME " disc this build is for (its .cue sheet, or the data "
                           "track's .bin). Choose another.");
        }
        free(picked);
    }
    host_make_dirs(kept);
    if ((f = fopen(kept, "w"))) {
        fprintf(f, "%s\n", picked);
        fclose(f);
    }
    free(kept);
    return picked;
}

#else

void host_error_box(const char *msg) {
    (void) msg;
}

const char *host_find_disc(void) {
    return NULL;
}

#endif
