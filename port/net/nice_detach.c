/*
 * A fix for libdatachannel built with libnice (the system's, as nixpkgs'
 * is; PORT_NETPLAY=FETCH's is libjuice and never calls this): its ICE
 * transport's destructor, on one of its pool threads, detaches the
 * receive callback with nice_agent_attach_recv(agent, ..., NULL, NULL)
 * before it removes the stream on the glib loop's thread.  Since libnice
 * 0.1.23 nice_agent_attach_recv always installs its own wrapper, with the
 * caller's function in a closure it frees and replaces, so a NULL
 * function no longer detaches anything: a datagram that comes in before
 * the stream is gone (a peer's close_notify, its last packets) has the
 * loop's thread call NULL; and one already being dispatched when the
 * closure is freed calls through the freed closure.  Either crashes the
 * process at exit, in component_io_cb (docs/NETPLAY.md, "The match over
 * WebRTC").
 *
 * The executable's nice_agent_attach_recv comes before libnice's
 * (exported for libdatachannel: CMakeLists.txt): a function is passed
 * through; a detach really detaches (nice_agent_attach_recv_ex with no
 * function) and runs on the thread that owns the context, as the stream's
 * removal does, so that no dispatch is under way while the closure goes.
 * libnice and glib are found in the process (dlsym), not linked.
 */
#if defined(PORT_HAVE_RTC) && defined(PORT_NICE_DETACH_FIX)

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <dlfcn.h>
#include <pthread.h>
#include <stddef.h>

typedef int gboolean;
typedef unsigned int guint;
typedef void *gpointer;
typedef struct GMainContext GMainContext;
typedef struct NiceAgent NiceAgent;
typedef void (*NiceAgentRecvFunc)(NiceAgent *agent, guint stream_id, guint component_id, guint len, char *buf,
                                  gpointer data);
typedef void (*GDestroyNotify)(gpointer data);
typedef gboolean (*GSourceFunc)(gpointer data);

#define G_PRIORITY_HIGH (-100)

typedef gboolean (*AttachFn)(NiceAgent *, guint, guint, GMainContext *, NiceAgentRecvFunc, gpointer);
typedef gboolean (*AttachExFn)(NiceAgent *, guint, guint, GMainContext *, void *func, gpointer, GDestroyNotify);

static struct {
    pthread_once_t once;
    AttachFn attach;
    AttachExFn attach_ex;
    GMainContext *(*context_default)(void);
    gboolean (*is_owner)(GMainContext *);
    void (*invoke_full)(GMainContext *, int, GSourceFunc, gpointer, GDestroyNotify);
} nd = {PTHREAD_ONCE_INIT};

static void nd_init(void) {
    nd.attach = (AttachFn)dlsym(RTLD_NEXT, "nice_agent_attach_recv");
    nd.attach_ex = (AttachExFn)dlsym(RTLD_DEFAULT, "nice_agent_attach_recv_ex");
    nd.context_default = (GMainContext * (*)(void)) dlsym(RTLD_DEFAULT, "g_main_context_default");
    nd.is_owner = (gboolean(*)(GMainContext *))dlsym(RTLD_DEFAULT, "g_main_context_is_owner");
    nd.invoke_full =
        (void (*)(GMainContext *, int, GSourceFunc, gpointer, GDestroyNotify))dlsym(RTLD_DEFAULT, "g_main_context_invoke_full");
}

typedef struct {
    NiceAgent *agent;
    guint stream, component;
    GMainContext *ctx;
    gboolean ret;
    int done;
    pthread_mutex_t mu;
    pthread_cond_t cv;
} Detach;

static gboolean detach_now(Detach *d) {
    /* (the _ex call with no function clears the callback; without _ex, an
       older libnice, whose NULL function detaches) */
    return nd.attach_ex ? nd.attach_ex(d->agent, d->stream, d->component, d->ctx, NULL, NULL, NULL)
                        : nd.attach(d->agent, d->stream, d->component, d->ctx, NULL, NULL);
}

static gboolean detach_on_loop(gpointer p) {
    Detach *d = p;
    gboolean ret = detach_now(d);
    pthread_mutex_lock(&d->mu);
    d->ret = ret;
    d->done = 1;
    pthread_cond_signal(&d->cv);
    pthread_mutex_unlock(&d->mu);
    return 0; /* (G_SOURCE_REMOVE) */
}

__attribute__((visibility("default"))) gboolean nice_agent_attach_recv(NiceAgent *agent, guint stream_id,
                                                                     guint component_id, GMainContext *ctx,
                                                                     NiceAgentRecvFunc func, gpointer data) {
    Detach d;
    pthread_once(&nd.once, nd_init);
    if (!nd.attach)
        return 0;
    if (func || !nd.context_default || !nd.is_owner || !nd.invoke_full)
        return nd.attach(agent, stream_id, component_id, ctx, func, data);
    d.agent = agent;
    d.stream = stream_id;
    d.component = component_id;
    d.ctx = ctx ? ctx : nd.context_default();
    d.ret = 0;
    d.done = 0;
    if (nd.is_owner(d.ctx))
        return detach_now(&d);
    /* (as libdatachannel waits for the stream's removal right after: the
       loop runs as long as there is a transport) */
    pthread_mutex_init(&d.mu, NULL);
    pthread_cond_init(&d.cv, NULL);
    nd.invoke_full(d.ctx, G_PRIORITY_HIGH, detach_on_loop, &d, NULL);
    pthread_mutex_lock(&d.mu);
    while (!d.done)
        pthread_cond_wait(&d.cv, &d.mu);
    pthread_mutex_unlock(&d.mu);
    pthread_cond_destroy(&d.cv);
    pthread_mutex_destroy(&d.mu);
    return d.ret;
}

#endif
