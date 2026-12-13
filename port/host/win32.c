/* FutureTankSR: Windows' side of the host (docs/PORT.md, "Windows").  The
   rest of the host is portable C; what Windows does differently is here:
   the console, a file's data to the disk and a rename over a file (the
   memory cards, cards.c).  The data directory is %APPDATA%\FutureTankSR
   (cards.c's host_data_dir).  clock_gettime and nanosleep (main.c) are
   MinGW-w64's winpthreads', linked in. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <errno.h>
#include <io.h>
#include <stdio.h>

#include "host.h"

/* futuretanksr.exe is a console program, so that --help, the log and
   --hash reach a terminal; started from Explorer (or a shortcut) it gets a
   console of its own, which is let go here once there is a window to play
   in.  A console shared with the shell that started it stays. */
void host_win32_console(void) {
    DWORD pids[2];

    if (host_headless) {
        return;
    }
    if (GetConsoleProcessList(pids, 2) == 1) {
        FreeConsole();
        /* (the log has nowhere to go now) */
        host_quiet = 1;
    }
}

/* the file's data to the disk before it replaces the card (fsync's) */
int host_win32_sync(FILE *f) {
    return _commit(_fileno(f)) == 0;
}

/* `from` renamed over `to` in one step (rename refuses an existing file on
   Windows), through to the disk */
int host_win32_replace(const char *from, const char *to) {
    if (MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        return 1;
    }
    errno = GetLastError() == ERROR_ACCESS_DENIED ? EACCES : EIO;
    return 0;
}
#endif
