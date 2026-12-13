/* FutureTankSR: where the GL renderer's OpenGL functions come from.
 * libepoxy's (Linux, Windows); on macOS, OpenGL.framework's own: its
 * core profile is 4.1 (asked for as 3.3 core, forward-compatible:
 * port/host/video_gl.c), and every function the renderer calls is
 * exported by the framework itself, so no loader is needed; in WebAssembly
 * WebGL 2's (emscripten's GLES3 headers).  docs/PORT.md, "macOS". */
#ifndef PORT_GPU_GL_API_H
#define PORT_GPU_GL_API_H

#if defined(__EMSCRIPTEN__)
#include <GLES3/gl3.h>
#elif defined(__APPLE__)
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#include <OpenGL/gl3.h>
#include <stdio.h>

/* libepoxy's two queries gpu_gl.c asks, from the context itself: the
   framework's contexts are desktop OpenGL, its version "4.1 ..." */
static inline int epoxy_is_desktop_gl(void) {
    return 1;
}

static inline int epoxy_gl_version(void) {
    const char *v = (const char *) glGetString(GL_VERSION);
    int major = 0, minor = 0;
    if (!v || sscanf(v, "%d.%d", &major, &minor) != 2)
        return 0;
    return major * 10 + minor;
}
#else
#include <epoxy/gl.h>
#endif

#endif /* PORT_GPU_GL_API_H */
