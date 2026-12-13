/*
 * The netplay transport over libdatachannel: rtc.h has the model.
 *
 * Matchbox's signaling (matchbox_protocol, JSON over the room's websocket):
 * the server sends {"IdAssigned": id} first, then {"NewPeer": id} for each
 * peer that joins after this one, {"PeerLeft": id}, and {"Signal":
 * {"sender": id, "data": D}}; a peer sends {"Signal": {"receiver": id,
 * "data": D}} and "KeepAlive".  D is {"Offer": sdp}, {"Answer": sdp} or
 * {"IceCandidate": json}, json being an RTCIceCandidateInit's text
 * ({"candidate": ..., "sdpMid": ..., ...}).  As in matchbox_socket, the
 * peer told of a new one makes the offer (so two never offer to each
 * other), and the offerer holds its candidates until the answer has come.
 * The answerer's data channel is the offerer's (in-band, "futuretanksr").
 *
 * On the page the same code runs over the browser's WebRTC and WebSocket
 * (port/net/web: libdatachannel's C API bound to them); there the
 * callbacks come from nt_poll itself (rtc_web_pump), not other threads.
 */
#ifdef PORT_HAVE_RTC

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <rtc/rtc.h>

#include "json.h"
#include "rtc.h"

void port_log(const char *fmt, ...);

enum { Q_WS_OPEN, Q_WS_CLOSED, Q_WS_ERROR, Q_WS_MSG, Q_DESC, Q_CAND, Q_PC_STATE, Q_DC, Q_DC_OPEN, Q_DC_CLOSED, Q_DC_MSG };

typedef struct QItem {
    struct QItem *next;
    int kind, link, id, state;
    char *a, *b;        /* (malloc'd) */
    size_t size;
} QItem;

typedef struct {
    char *s;
} Str;

typedef struct {
    int used, pc, dc, offerer, remote_set, answered, open, closed;
    char id[64];
    /* the remote candidates before the remote description, and the
       offerer's own before the answer: "candidate\nmid" each */
    char **pend_remote, **pend_local;
    int npend_remote, npend_local;
} Link;

struct NetTransport {
    int ws;
    char self[64];
    Link link[NT_MAX_LINKS];
    int nlinks;
    const char **ice;
    int nice;
    pthread_mutex_t mu;
    QItem *head, *tail;
    char *last;         /* the last event's message, freed at the next poll */
    double last_keepalive;
    int ws_open, ws_down;
};

static NetTransport *g;         /* (one transport in a process: the callbacks find it here) */
int nt_relay_only;              /* only relayed candidates (TURN): rtc.h */

static double now_s(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static char *dup_n(const char *s, size_t n) {
    char *d = malloc(n + 1);
    if (d) {
        memcpy(d, s, n);
        d[n] = 0;
    }
    return d;
}

static char *dup_s(const char *s) { return s ? dup_n(s, strlen(s)) : NULL; }

static void push(int kind, int link, int id, int state, char *a, char *b, size_t size) {
    QItem *q = calloc(1, sizeof *q);
    if (!q || !g)
        return;
    q->kind = kind;
    q->link = link;
    q->id = id;
    q->state = state;
    q->a = a;
    q->b = b;
    q->size = size;
    pthread_mutex_lock(&g->mu);
    if (g->tail)
        g->tail->next = q;
    else
        g->head = q;
    g->tail = q;
    pthread_mutex_unlock(&g->mu);
}

static int link_of(void *ptr) { return (int)(intptr_t)ptr - 1; }

/* ---- libdatachannel's callbacks (its threads: they only queue) ---------------------- */

static void RTC_API cb_ws_open(int id, void *ptr) {
    (void)id, (void)ptr;
    push(Q_WS_OPEN, -1, id, 0, NULL, NULL, 0);
}

static void RTC_API cb_ws_closed(int id, void *ptr) {
    (void)ptr;
    push(Q_WS_CLOSED, -1, id, 0, NULL, NULL, 0);
}

static void RTC_API cb_ws_error(int id, const char *err, void *ptr) {
    (void)ptr;
    push(Q_WS_ERROR, -1, id, 0, dup_s(err), NULL, 0);
}

static void RTC_API cb_ws_msg(int id, const char *msg, int size, void *ptr) {
    (void)ptr;
    push(Q_WS_MSG, -1, id, 0, size < 0 ? dup_s(msg) : dup_n(msg, (size_t)size), NULL, 0);
}

static void RTC_API cb_desc(int pc, const char *sdp, const char *type, void *ptr) {
    push(Q_DESC, link_of(ptr), pc, 0, dup_s(sdp), dup_s(type), 0);
}

static void RTC_API cb_cand(int pc, const char *cand, const char *mid, void *ptr) {
    push(Q_CAND, link_of(ptr), pc, 0, dup_s(cand), dup_s(mid ? mid : "0"), 0);
}

static void RTC_API cb_pc_state(int pc, rtcState state, void *ptr) {
    push(Q_PC_STATE, link_of(ptr), pc, (int)state, NULL, NULL, 0);
}

static void RTC_API cb_dc_open(int dc, void *ptr) { push(Q_DC_OPEN, link_of(ptr), dc, 0, NULL, NULL, 0); }

static void RTC_API cb_dc_closed(int dc, void *ptr) { push(Q_DC_CLOSED, link_of(ptr), dc, 0, NULL, NULL, 0); }

static void RTC_API cb_dc_error(int dc, const char *err, void *ptr) {
    (void)dc, (void)ptr;
    port_log("netplay: link %d's channel: %s\n", link_of(ptr), err);
}

static void RTC_API cb_dc_msg(int dc, const char *msg, int size, void *ptr) {
    if (size < 0)
        size = (int)strlen(msg);
    push(Q_DC_MSG, link_of(ptr), dc, 0, dup_n(msg, (size_t)size), NULL, (size_t)size);
}

static void dc_callbacks(int dc, void *ptr) {
    rtcSetUserPointer(dc, ptr);
    rtcSetOpenCallback(dc, cb_dc_open);
    rtcSetClosedCallback(dc, cb_dc_closed);
    rtcSetErrorCallback(dc, cb_dc_error);
    rtcSetMessageCallback(dc, cb_dc_msg);
}

static void RTC_API cb_dc(int pc, int dc, void *ptr) {
    /* (the answerer's: the offerer's channel; the callbacks set here, before
       it can open, and the link told) */
    (void)pc;
    push(Q_DC, link_of(ptr), dc, 0, NULL, NULL, 0);
    dc_callbacks(dc, ptr);
}

static void RTC_API cb_log(rtcLogLevel level, const char *msg) {
    (void)level;
    port_log("libdatachannel: %s\n", msg);
}

/* ---- signaling ------------------------------------------------------------------------- */

static void ws_send(NetTransport *t, const char *text) {
    if (t->ws >= 0 && t->ws_open && rtcSendMessage(t->ws, text, -1) < 0)
        port_log("netplay: the signaling server: a message wasn't sent\n");
}

/* {"Signal":{"receiver":id,"data":{kind:value}}}, value already JSON */
static void signal_to(NetTransport *t, Link *l, const char *kind, const char *value) {
    char *rid = json_quote(l->id);
    size_t n = strlen(value) + strlen(rid) + strlen(kind) + 64;
    char *m = malloc(n);
    if (m && rid) {
        snprintf(m, n, "{\"Signal\":{\"receiver\":%s,\"data\":{\"%s\":%s}}}", rid, kind, value);
        ws_send(t, m);
    }
    free(m);
    free(rid);
}

static void send_candidate(NetTransport *t, Link *l, const char *cand, const char *mid) {
    char *qc = json_quote(cand), *qm = json_quote(mid), *init, *q;
    size_t n = strlen(qc) + strlen(qm) + 96;
    init = malloc(n);
    snprintf(init, n, "{\"candidate\":%s,\"sdpMid\":%s,\"sdpMLineIndex\":0,\"usernameFragment\":null}", qc, qm);
    q = json_quote(init);
    signal_to(t, l, "IceCandidate", q);
    free(q);
    free(init);
    free(qc);
    free(qm);
}

static void add_pending(char ***list, int *n, const char *cand, const char *mid) {
    size_t m = strlen(cand) + strlen(mid) + 2;
    char *s = malloc(m), **nl = realloc(*list, (size_t)(*n + 1) * sizeof **list);
    if (!s || !nl) {
        free(s);
        return;
    }
    snprintf(s, m, "%s\n%s", cand, mid);
    *list = nl;
    (*list)[(*n)++] = s;
}

static void flush_remote(Link *l) {
    for (int i = 0; i < l->npend_remote; i++) {
        char *nl = strchr(l->pend_remote[i], '\n');
        *nl = 0;
        rtcAddRemoteCandidate(l->pc, l->pend_remote[i], nl + 1);
        free(l->pend_remote[i]);
    }
    free(l->pend_remote);
    l->pend_remote = NULL;
    l->npend_remote = 0;
}

static void flush_local(NetTransport *t, Link *l) {
    for (int i = 0; i < l->npend_local; i++) {
        char *nl = strchr(l->pend_local[i], '\n');
        *nl = 0;
        send_candidate(t, l, l->pend_local[i], nl + 1);
        free(l->pend_local[i]);
    }
    free(l->pend_local);
    l->pend_local = NULL;
    l->npend_local = 0;
}

static Link *find(NetTransport *t, const char *id) {
    for (int i = 0; i < t->nlinks; i++)
        if (!strcmp(t->link[i].id, id) && !t->link[i].closed)
            return &t->link[i];
    return NULL;
}

static Link *new_link(NetTransport *t, const char *id, int offerer) {
    Link *l;
    rtcConfiguration c;
    int k;
    if (t->nlinks >= NT_MAX_LINKS) {
        port_log("netplay: too many peers in the room (%d)\n", NT_MAX_LINKS);
        return NULL;
    }
    k = t->nlinks++;
    l = &t->link[k];
    memset(l, 0, sizeof *l);
    l->used = 1;
    l->dc = -1;
    l->offerer = offerer;
    snprintf(l->id, sizeof l->id, "%s", id);
    memset(&c, 0, sizeof c);
    c.iceServers = t->ice;
    c.iceServersCount = t->nice;
    if (nt_relay_only)
        c.iceTransportPolicy = RTC_TRANSPORT_POLICY_RELAY;
    l->pc = rtcCreatePeerConnection(&c);
    if (l->pc < 0) {
        port_log("netplay: can't make a peer connection\n");
        l->closed = 1;
        return NULL;
    }
    rtcSetUserPointer(l->pc, (void *)(intptr_t)(k + 1));
    rtcSetLocalDescriptionCallback(l->pc, cb_desc);
    rtcSetLocalCandidateCallback(l->pc, cb_cand);
    rtcSetStateChangeCallback(l->pc, cb_pc_state);
    rtcSetDataChannelCallback(l->pc, cb_dc);
    if (offerer) {
        rtcDataChannelInit init;
        memset(&init, 0, sizeof init);
        init.reliability.unordered = true;
        init.reliability.unreliable = true;
        init.reliability.maxRetransmits = 0;
        /* (makes the offer: cb_desc) */
        l->dc = rtcCreateDataChannelEx(l->pc, "futuretanksr", &init);
        if (l->dc < 0) {
            port_log("netplay: can't make a data channel\n");
            l->closed = 1;
            return NULL;
        }
        dc_callbacks(l->dc, (void *)(intptr_t)(k + 1));
    }
    return l;
}

/* a message of the server's; an event for the caller, or NT_EV_NONE */
static int ws_message(NetTransport *t, const char *msg, NtEvent *ev) {
    char key[32], *s;
    const char *v = json_first(msg, key, sizeof key);
    if (!v) {
        port_log("netplay: the signaling server sent %.80s\n", msg);
        return NT_EV_NONE;
    }
    if (!strcmp(key, "IdAssigned")) {
        if ((s = json_string(v))) {
            snprintf(t->self, sizeof t->self, "%s", s);
            free(s);
            return NT_EV_ID;
        }
    } else if (!strcmp(key, "NewPeer")) {
        if ((s = json_string(v))) {
            if (!find(t, s))
                new_link(t, s, 1);
            free(s);
        }
    } else if (!strcmp(key, "PeerLeft")) {
        Link *l;
        if ((s = json_string(v))) {
            l = find(t, s);
            free(s);
            if (l) {
                l->closed = 1;
                ev->link = (int)(l - t->link);
                return NT_EV_CLOSED;
            }
        }
    } else if (!strcmp(key, "Signal")) {
        char *sender = json_string(json_get(v, "sender")), kind[32];
        const char *data = json_get(v, "data"), *dv = data ? json_first(data, kind, sizeof kind) : NULL;
        Link *l = sender ? find(t, sender) : NULL;
        char *val = dv ? json_string(dv) : NULL;
        if (sender && val) {
            if (!strcmp(kind, "Offer")) {
                if (!l)
                    l = new_link(t, sender, 0);
                if (l && !l->offerer && !l->remote_set) {
                    rtcSetRemoteDescription(l->pc, val, "offer");
                    l->remote_set = 1;
                    flush_remote(l);
                }
            } else if (!strcmp(kind, "Answer")) {
                if (l && l->offerer && !l->remote_set) {
                    rtcSetRemoteDescription(l->pc, val, "answer");
                    l->remote_set = l->answered = 1;
                    flush_remote(l);
                    flush_local(t, l);
                }
            } else if (!strcmp(kind, "IceCandidate") && l) {
                char *cand = json_string(json_get(val, "candidate")), *mid = json_string(json_get(val, "sdpMid"));
                if (cand && *cand) {
                    if (l->remote_set)
                        rtcAddRemoteCandidate(l->pc, cand, mid ? mid : "0");
                    else
                        add_pending(&l->pend_remote, &l->npend_remote, cand, mid ? mid : "0");
                }
                free(cand);
                free(mid);
            }
        }
        free(val);
        free(sender);
    }
    return NT_EV_NONE;
}

/* ---- the transport ------------------------------------------------------------------ */

NetTransport *nt_open(const char *url, const char *const *ice, int nice, int log_level) {
    NetTransport *t;
    rtcWsConfiguration wc;
    if (g)
        return NULL;
    t = calloc(1, sizeof *t);
    if (!t)
        return NULL;
    pthread_mutex_init(&t->mu, NULL);
    t->ws = -1;
    t->ice = calloc((size_t)(nice + 1), sizeof *t->ice);
    for (int i = 0; i < nice; i++)
        t->ice[i] = dup_s(ice[i]);
    t->nice = nice;
    g = t;
    rtcInitLogger(log_level <= 0 ? RTC_LOG_NONE : (rtcLogLevel)log_level, cb_log);
    memset(&wc, 0, sizeof wc);
    t->ws = rtcCreateWebSocketEx(url, &wc);
    if (t->ws < 0) {
        port_log("netplay: %s: not a websocket's url\n", url);
        nt_close(t);
        return NULL;
    }
    rtcSetOpenCallback(t->ws, cb_ws_open);
    rtcSetClosedCallback(t->ws, cb_ws_closed);
    rtcSetErrorCallback(t->ws, cb_ws_error);
    rtcSetMessageCallback(t->ws, cb_ws_msg);
    return t;
}

void nt_close(NetTransport *t) {
    if (!t)
        return;
    for (int i = 0; i < t->nlinks; i++) {
        Link *l = &t->link[i];
        if (l->dc >= 0)
            rtcDeleteDataChannel(l->dc);
        if (l->pc >= 0)
            rtcDeletePeerConnection(l->pc);
        for (int k = 0; k < l->npend_remote; k++)
            free(l->pend_remote[k]);
        for (int k = 0; k < l->npend_local; k++)
            free(l->pend_local[k]);
        free(l->pend_remote);
        free(l->pend_local);
    }
    if (t->ws >= 0)
        rtcDeleteWebSocket(t->ws);
    /* (no callback runs past this) */
    rtcCleanup();
    while (t->head) {
        QItem *q = t->head;
        t->head = q->next;
        free(q->a);
        free(q->b);
        free(q);
    }
    for (int i = 0; i < t->nice; i++)
        free((void *)t->ice[i]);
    free(t->ice);
    free(t->last);
    pthread_mutex_destroy(&t->mu);
    g = NULL;
    free(t);
}

int nt_poll(NetTransport *t, NtEvent *ev) {
#ifdef __EMSCRIPTEN__
    /* (the browser's events since the last poll: their callbacks queue) */
    rtc_web_pump();
#endif
    memset(ev, 0, sizeof *ev);
    ev->link = -1;
    free(t->last);
    t->last = NULL;
    if (t->ws_open && now_s() - t->last_keepalive > 10) {
        ws_send(t, "\"KeepAlive\"");
        t->last_keepalive = now_s();
    }
    for (;;) {
        QItem *q;
        Link *l;
        int type = NT_EV_NONE;
        pthread_mutex_lock(&t->mu);
        q = t->head;
        if (q && !(t->head = q->next))
            t->tail = NULL;
        pthread_mutex_unlock(&t->mu);
        if (!q)
            return NT_EV_NONE;
        l = q->link >= 0 && q->link < t->nlinks ? &t->link[q->link] : NULL;
        switch (q->kind) {
        case Q_WS_OPEN:
            t->ws_open = 1;
            t->last_keepalive = now_s();
            break;
        case Q_WS_ERROR:
        case Q_WS_CLOSED:
            if (!t->ws_down) {
                t->ws_down = 1;
                t->ws_open = 0;
                t->last = dup_s(q->kind == Q_WS_ERROR && q->a ? q->a : "the connection closed");
                ev->data = t->last;
                ev->size = strlen(t->last);
                type = NT_EV_ERROR;
            }
            break;
        case Q_WS_MSG:
            type = ws_message(t, q->a ? q->a : "", ev);
            break;
        case Q_DESC:
            if (l && !l->closed) {
                char *sdp = json_quote(q->a);
                signal_to(t, l, !strcmp(q->b, "offer") ? "Offer" : "Answer", sdp);
                free(sdp);
            }
            break;
        case Q_CAND:
            if (l && !l->closed) {
                if (l->offerer && !l->answered)
                    add_pending(&l->pend_local, &l->npend_local, q->a, q->b);
                else
                    send_candidate(t, l, q->a, q->b);
            }
            break;
        case Q_PC_STATE:
            if (l && !l->closed && (q->state == RTC_FAILED || q->state == RTC_CLOSED)) {
                l->closed = 1;
                ev->link = q->link;
                type = NT_EV_CLOSED;
            }
            break;
        case Q_DC:
            if (l && l->dc < 0) {
                l->dc = q->id;
                if (rtcIsOpen(l->dc) && !l->open && !l->closed) {
                    l->open = 1;
                    ev->link = q->link;
                    type = NT_EV_OPEN;
                }
            }
            break;
        case Q_DC_OPEN:
            if (l && !l->open && !l->closed) {
                l->open = 1;
                if (l->dc < 0)
                    l->dc = q->id;
                ev->link = q->link;
                type = NT_EV_OPEN;
            }
            break;
        case Q_DC_CLOSED:
            if (l && !l->closed) {
                l->closed = 1;
                ev->link = q->link;
                type = NT_EV_CLOSED;
            }
            break;
        case Q_DC_MSG:
            if (l && l->open && !l->closed) {
                t->last = q->a;
                q->a = NULL;
                ev->link = q->link;
                ev->data = t->last;
                ev->size = q->size;
                type = NT_EV_MESSAGE;
            }
            break;
        }
        free(q->a);
        free(q->b);
        free(q);
        if (type != NT_EV_NONE) {
            ev->type = type;
            return type;
        }
    }
}

int nt_send(NetTransport *t, int link, const void *data, size_t size) {
    Link *l;
    if (link < 0 || link >= t->nlinks)
        return -1;
    l = &t->link[link];
    if (!l->open || l->closed || l->dc < 0)
        return -1;
    return rtcSendMessage(l->dc, data, (int)size) < 0 ? -1 : 0;
}

const char *nt_self_id(const NetTransport *t) { return t->self; }

const char *nt_link_id(const NetTransport *t, int link) {
    return link >= 0 && link < t->nlinks ? t->link[link].id : "";
}

int nt_link_state(const NetTransport *t, int link) {
    if (link < 0 || link >= t->nlinks)
        return 0;
    return t->link[link].closed ? 2 : t->link[link].open ? 1 : 0;
}

int nt_link_find(const NetTransport *t, const char *id) {
    int found = -1;
    /* (the newest: a peer's id is the server's, once) */
    for (int i = 0; i < t->nlinks; i++)
        if (!strcmp(t->link[i].id, id))
            found = i;
    return found;
}

#ifndef __EMSCRIPTEN__
/* ---- nt_selftest: two peer connections in this process, joined to each
   other directly (no signaling server: the descriptions and candidates
   handed across here), a data channel opened between them and a message
   sent each way.  Host candidates only, on this machine.  It exercises
   what a match needs of the build (ICE, DTLS through the TLS library
   linked in, SCTP): a package's check. ---- */
typedef struct {
    pthread_mutex_t mu;
    char *desc[2], *dtype[2];
    char *cand[2][64], *cmid[2][64];
    int ncand[2], open[2], got[2], dc[2];
} SelfTest;

static SelfTest *st;

static int st_side(void *ptr) { return (int)(intptr_t)ptr; }

static void RTC_API st_desc(int pc, const char *sdp, const char *type, void *ptr) {
    int s = st_side(ptr);
    (void)pc;
    pthread_mutex_lock(&st->mu);
    free(st->desc[s]);
    free(st->dtype[s]);
    st->desc[s] = dup_s(sdp);
    st->dtype[s] = dup_s(type);
    pthread_mutex_unlock(&st->mu);
}

static void RTC_API st_cand(int pc, const char *cand, const char *mid, void *ptr) {
    int s = st_side(ptr);
    (void)pc;
    pthread_mutex_lock(&st->mu);
    if (st->ncand[s] < 64) {
        st->cand[s][st->ncand[s]] = dup_s(cand);
        st->cmid[s][st->ncand[s]++] = dup_s(mid);
    }
    pthread_mutex_unlock(&st->mu);
}

static void RTC_API st_open(int dc, void *ptr) {
    (void)dc;
    pthread_mutex_lock(&st->mu);
    st->open[st_side(ptr)] = 1;
    pthread_mutex_unlock(&st->mu);
}

static void RTC_API st_msg(int dc, const char *msg, int size, void *ptr) {
    (void)dc;
    pthread_mutex_lock(&st->mu);
    if (size == 5 && memcmp(msg, "hello", 5) == 0)
        st->got[st_side(ptr)] = 1;
    pthread_mutex_unlock(&st->mu);
}

static void st_channel(int dc, int s) {
    rtcSetUserPointer(dc, (void *)(intptr_t)s);
    rtcSetOpenCallback(dc, st_open);
    rtcSetMessageCallback(dc, st_msg);
    pthread_mutex_lock(&st->mu);
    st->dc[s] = dc;
    pthread_mutex_unlock(&st->mu);
}

static void RTC_API st_dc_cb(int pc, int dc, void *ptr) {
    (void)pc;
    st_channel(dc, st_side(ptr));
    /* (open already: the callback came after the channel opened) */
    if (rtcIsOpen(dc))
        st_open(dc, ptr);
}

int nt_selftest(double timeout_s) {
    rtcConfiguration c;
    rtcDataChannelInit di;
    int pc[2], ok = 0, applied[2] = {0, 0}, done[2] = {0, 0}, sent[2] = {0, 0}, dc0;
    double t0 = now_s();

    if (g || st)
        return -1;
    st = calloc(1, sizeof *st);
    if (!st)
        return -1;
    pthread_mutex_init(&st->mu, NULL);
    st->dc[0] = st->dc[1] = -1;
    rtcInitLogger(RTC_LOG_NONE, NULL);
    memset(&c, 0, sizeof c);
    for (int s = 0; s < 2; s++) {
        pc[s] = rtcCreatePeerConnection(&c);
        if (pc[s] < 0) {
            port_log("netplay: self-test: no peer connection\n");
            return -1;
        }
        rtcSetUserPointer(pc[s], (void *)(intptr_t)s);
        rtcSetLocalDescriptionCallback(pc[s], st_desc);
        rtcSetLocalCandidateCallback(pc[s], st_cand);
        rtcSetDataChannelCallback(pc[s], st_dc_cb);
    }
    memset(&di, 0, sizeof di);
    di.reliability.unordered = true;
    di.reliability.maxRetransmits = 0;
    dc0 = rtcCreateDataChannelEx(pc[0], "futuretanksr", &di);
    st_channel(dc0, 0);
    while (!ok && now_s() - t0 < timeout_s) {
        struct timespec ts = {0, 2000000};
        char *desc = NULL, *type = NULL, *cand = NULL, *mid = NULL;
        int to = -1;

        /* one thing at a time handed across, outside the lock (the calls
           may call back) */
        pthread_mutex_lock(&st->mu);
        for (int s = 0; s < 2 && to < 0; s++) {
            int o = 1 - s;
            if (st->desc[s] && !applied[o]) {
                desc = dup_s(st->desc[s]);
                type = dup_s(st->dtype[s]);
                applied[o] = 1;
                to = o;
            } else if (applied[o] && done[s] < st->ncand[s]) {
                cand = dup_s(st->cand[s][done[s]]);
                mid = dup_s(st->cmid[s][done[s]]);
                done[s]++;
                to = o;
            }
        }
        for (int s = 0; s < 2; s++) {
            if (st->open[s] && !sent[s] && st->dc[s] >= 0) {
                sent[s] = 1;
                pthread_mutex_unlock(&st->mu);
                rtcSendMessage(st->dc[s], "hello", 5);
                pthread_mutex_lock(&st->mu);
            }
        }
        ok = st->got[0] && st->got[1];
        pthread_mutex_unlock(&st->mu);
        if (desc)
            rtcSetRemoteDescription(pc[to], desc, type);
        if (cand)
            rtcAddRemoteCandidate(pc[to], cand, mid);
        free(desc);
        free(type);
        free(cand);
        free(mid);
        if (to < 0 && !ok)
            nanosleep(&ts, NULL);
    }
    for (int s = 0; s < 2; s++)
        rtcDeletePeerConnection(pc[s]);
    rtcCleanup();
    port_log("netplay: self-test: %s (%.2f s)\n",
             ok ? "a data channel opened between two peers here, a message each way" : "no data channel",
             now_s() - t0);
    return ok ? 0 : -1;
}
#else
int nt_selftest(double timeout_s) { (void)timeout_s; return -1; }
#endif

#else /* no transport: --netplay says so (port/host/netplay.c) */

#include "rtc.h"

int nt_relay_only;

NetTransport *nt_open(const char *url, const char *const *ice, int nice, int log_level) {
    (void)url, (void)ice, (void)nice, (void)log_level;
    return NULL;
}
void nt_close(NetTransport *t) { (void)t; }
int nt_poll(NetTransport *t, NtEvent *ev) {
    (void)t;
    ev->type = NT_EV_NONE;
    return NT_EV_NONE;
}
int nt_send(NetTransport *t, int link, const void *data, size_t size) {
    (void)t, (void)link, (void)data, (void)size;
    return -1;
}
const char *nt_self_id(const NetTransport *t) { (void)t; return ""; }
const char *nt_link_id(const NetTransport *t, int link) { (void)t, (void)link; return ""; }
int nt_link_state(const NetTransport *t, int link) { (void)t, (void)link; return 0; }
int nt_link_find(const NetTransport *t, const char *id) { (void)t, (void)id; return -1; }
int nt_selftest(double timeout_s) { (void)timeout_s; return -1; }

#endif
