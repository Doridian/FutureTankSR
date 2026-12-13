/*
 * The netplay session: session.h has the model.
 *
 * The packet, little-endian:
 *
 *   0  'F' 'N' 2 sender        magic, version, the sender's player
 *   4  u32 ack                 the sender has the receiver's inputs for every frame below ack
 *   8  u32 first               the sender's inputs from this frame ...
 *   12 u8 count, u8 nhash, s8 adv, 0  ... count of them, and nhash hashes; adv: the
 *                              sender's frame advantage over the receiver (ns_advantage)
 *   16 u32 hash_frame          the newest of the hashes (hashes for hash_frame - nhash + 1 ...)
 *   20 u32 frame               the sender's frame (the next it plays: ns_set_frame)
 *   24 nhash x u64 hash        oldest first
 *   .. count x pad             u16 buttons, s8 x, s8 y, u8 kind, u8 sticks[4] (RX RY LX LY)
 */
#include <stdlib.h>
#include <string.h>

#include "session.h"

struct NetSession {
    int np, local, delay;
    NsPad pads[NS_MAXP][NS_RING];
    uint32_t have[NS_MAXP];             /* each player's pads known for every frame below this */
    uint32_t acked[NS_MAXP];            /* each peer has ours below this */
    uint32_t played;                    /* frames played (a slot is free again NS_RING frames on) */
    uint32_t frame;                     /* the next frame this peer plays (ns_set_frame) */
    uint32_t peer_frame[NS_MAXP];       /* each peer's, the newest its packets said */
    int peer_adv[NS_MAXP];              /* each peer's advantage over this one, as it said */
    int heard[NS_MAXP];
    /* phase 5: a player who left, its pads blank from drop_frame on (ns_drop) */
    int dropped[NS_MAXP];
    uint32_t drop_frame[NS_MAXP];
    /* this peer's hashes, and the peers' ones that came before this peer's */
    struct {
        uint32_t frame;
        int valid;
        uint64_t h;
    } mine[NS_RING], theirs[NS_MAXP][NS_RING];
    uint32_t hashed;                    /* this peer's hashes known below this frame */
    int desync;
    uint32_t desync_frame;
    int desync_peer;
    unsigned long compared;
};

static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

NetSession *ns_new(int nplayers, int local, int delay) {
    NetSession *s;
    int p;
    if (nplayers < 1 || nplayers > NS_MAXP || local < 0 || local >= nplayers || delay < 0 || delay >= NS_RING / 2)
        return NULL;
    s = calloc(1, sizeof *s);
    if (!s)
        return NULL;
    s->np = nplayers;
    s->local = local;
    s->delay = delay;
    /* (the first `delay` frames: every pad blank) */
    for (p = 0; p < nplayers; p++)
        s->have[p] = (uint32_t)delay;
    return s;
}

void ns_free(NetSession *s) { free(s); }

/* player p's pads known below this: a dropped player's every one once its
   pads up to the drop have come */
static uint32_t have_of(const NetSession *s, int p) {
    if (s->dropped[p] && s->have[p] >= s->drop_frame[p])
        return 0xFFFFFFFFu;
    return s->have[p];
}

/* the oldest frame whose pads may still be wanted: the ring's slots from
   here on are in use (with rollback, the frames played since the last
   confirmed one are played again with the pads that come) */
static uint32_t ring_base(const NetSession *s) {
    uint32_t c = ns_confirmed(s);
    return c < s->played ? c : s->played;
}

uint32_t ns_confirmed(const NetSession *s) {
    uint32_t m = have_of(s, 0);
    int p;
    for (p = 1; p < s->np; p++)
        if (have_of(s, p) < m)
            m = have_of(s, p);
    return m;
}

/* the pad player p plays frame f with, if it is known */
static NsPad pad_of(const NetSession *s, int p, uint32_t f) {
    static const NsPad blank;
    if (s->dropped[p] && f >= s->drop_frame[p])
        return blank;
    return s->pads[p][f % NS_RING];
}

int ns_predict(const NetSession *s, uint32_t frame, NsPad out[4]) {
    int p, mask = 0;
    memset(out, 0, 4 * sizeof *out);
    for (p = 0; p < s->np; p++) {
        if (frame < have_of(s, p))
            out[p] = pad_of(s, p, frame);
        else {
            /* (the last pad known; the first `delay` frames' are blank) */
            if (s->have[p] > 0)
                out[p] = s->pads[p][(s->have[p] - 1) % NS_RING];
            mask |= 1 << p;
        }
    }
    return mask;
}

void ns_set_frame(NetSession *s, uint32_t frame) { s->frame = frame; }

int ns_advantage(const NetSession *s, int peer, int *local, int *remote) {
    if (peer < 0 || peer >= s->np || peer == s->local || !s->heard[peer])
        return 0;
    if (local)
        *local = (int)(s->frame - s->peer_frame[peer]);
    if (remote)
        *remote = s->peer_adv[peer];
    return 1;
}

uint32_t ns_next_local(const NetSession *s) { return s->have[s->local]; }

void ns_local(NetSession *s, uint32_t frame, NsPad pad) {
    if (frame != s->have[s->local] || frame >= ring_base(s) + NS_RING)
        return;
    s->pads[s->local][frame % NS_RING] = pad;
    s->have[s->local]++;
}

int ns_ready(const NetSession *s, uint32_t frame) {
    int p;
    for (p = 0; p < s->np; p++)
        if (frame >= have_of(s, p))
            return 0;
    return 1;
}

void ns_pads(const NetSession *s, uint32_t frame, NsPad out[4]) {
    int p;
    memset(out, 0, 4 * sizeof *out);
    for (p = 0; p < s->np; p++)
        out[p] = pad_of(s, p, frame);
}

void ns_played(NetSession *s, uint32_t frame) {
    if (frame + 1 > s->played)
        s->played = frame + 1;
}

static void compare(NetSession *s, int peer, uint32_t frame, uint64_t theirs) {
    uint64_t ours = s->mine[frame % NS_RING].h;
    s->compared++;
    if (ours != theirs && (!s->desync || frame < s->desync_frame)) {
        s->desync = 1;
        s->desync_frame = frame;
        s->desync_peer = peer;
    }
}

void ns_hash(NetSession *s, uint32_t frame, uint64_t hash) {
    int p;
    s->mine[frame % NS_RING].frame = frame;
    s->mine[frame % NS_RING].valid = 1;
    s->mine[frame % NS_RING].h = hash;
    if (frame + 1 > s->hashed)
        s->hashed = frame + 1;
    for (p = 0; p < s->np; p++) {
        if (p == s->local || !s->theirs[p][frame % NS_RING].valid || s->theirs[p][frame % NS_RING].frame != frame)
            continue;
        compare(s, p, frame, s->theirs[p][frame % NS_RING].h);
        s->theirs[p][frame % NS_RING].valid = 2;     /* (compared: not again; FutureTankSR: was 0, which compared a resent hash again) */
    }
}

size_t ns_packet(NetSession *s, int peer, uint8_t *buf) {
    uint32_t first = s->acked[peer], n = s->have[s->local] - first, nh = 0, i;
    uint8_t *p;
    if (n > NS_MAX_SEND)
        n = NS_MAX_SEND;
    while (nh < NS_HASHES && nh < s->hashed && s->mine[(s->hashed - 1 - nh) % NS_RING].valid &&
           s->mine[(s->hashed - 1 - nh) % NS_RING].frame == s->hashed - 1 - nh)
        nh++;
    buf[0] = 'F';
    buf[1] = 'N';
    buf[2] = 2;
    buf[3] = (uint8_t)s->local;
    put32(buf + 4, s->have[peer]);
    put32(buf + 8, first);
    buf[12] = (uint8_t)n;
    buf[13] = (uint8_t)nh;
    {
        int adv = s->heard[peer] ? (int)(s->frame - s->peer_frame[peer]) : 0;
        buf[14] = (uint8_t)(int8_t)(adv < -127 ? -127 : adv > 127 ? 127 : adv);
    }
    buf[15] = 0;
    put32(buf + 16, s->hashed ? s->hashed - 1 : 0);
    put32(buf + 20, s->frame);
    p = buf + 24;
    for (i = 0; i < nh; i++, p += 8) {
        uint64_t h = s->mine[(s->hashed - nh + i) % NS_RING].h;
        put32(p, (uint32_t)h);
        put32(p + 4, (uint32_t)(h >> 32));
    }
    for (i = 0; i < n; i++, p += NS_PAD_BYTES) {
        const NsPad *d = &s->pads[s->local][(first + i) % NS_RING];
        p[0] = (uint8_t)d->buttons;
        p[1] = (uint8_t)(d->buttons >> 8);
        p[2] = (uint8_t)d->x;
        p[3] = (uint8_t)d->y;
        p[4] = d->kind;
        memcpy(p + 5, d->sticks, 4);
    }
    return (size_t)(p - buf);
}

int ns_receive(NetSession *s, int peer, const uint8_t *buf, size_t n) {
    uint32_t ack, first, count, nh, hf, i;
    const uint8_t *p;
    if (n < 24 || buf[0] != 'F' || buf[1] != 'N' || buf[2] != 2 || buf[3] != peer || peer == s->local ||
        peer >= s->np)
        return -1;
    if (s->dropped[peer])
        return 0;               /* (gone: its pads are the drop's) */
    count = buf[12];
    nh = buf[13];
    if (n != 24 + nh * 8 + count * NS_PAD_BYTES)
        return -1;
    ack = get32(buf + 4);
    first = get32(buf + 8);
    hf = get32(buf + 16);
    if (ack > s->acked[peer] && ack <= s->have[s->local])
        s->acked[peer] = ack;
    {
        uint32_t pf = get32(buf + 20);
        /* (unordered: the newest frame the peer has said) */
        if (!s->heard[peer] || (int32_t)(pf - s->peer_frame[peer]) >= 0) {
            s->peer_frame[peer] = pf;
            s->peer_adv[peer] = (int8_t)buf[14];
        }
        s->heard[peer] = 1;
    }
    p = buf + 24;
    for (i = 0; i < nh; i++, p += 8) {
        uint32_t f = hf - (nh - 1 - i);
        uint64_t h = (uint64_t)get32(p) | (uint64_t)get32(p + 4) << 32;
        if (f + NS_RING <= s->hashed)
            continue;           /* (too old to compare) */
        if (f < s->hashed && s->mine[f % NS_RING].valid && s->mine[f % NS_RING].frame == f) {
            if (!(s->theirs[peer][f % NS_RING].frame == f && s->theirs[peer][f % NS_RING].valid == 2))
                compare(s, peer, f, h);
            s->theirs[peer][f % NS_RING].frame = f;
            s->theirs[peer][f % NS_RING].valid = 2;     /* (compared: not again) */
        } else if (f >= s->hashed) {
            s->theirs[peer][f % NS_RING].frame = f;
            s->theirs[peer][f % NS_RING].valid = 1;
            s->theirs[peer][f % NS_RING].h = h;
        }
    }
    for (i = 0; i < count; i++, p += NS_PAD_BYTES) {
        uint32_t f = first + i;
        if (f != s->have[peer] || f >= ring_base(s) + NS_RING)
            continue;           /* (one we have, or past the ring) */
        s->pads[peer][f % NS_RING].buttons = (uint16_t)(p[0] | p[1] << 8);
        s->pads[peer][f % NS_RING].x = (int8_t)p[2];
        s->pads[peer][f % NS_RING].y = (int8_t)p[3];
        s->pads[peer][f % NS_RING].kind = p[4];
        memcpy(s->pads[peer][f % NS_RING].sticks, p + 5, 4);
        s->have[peer]++;
    }
    return 0;
}

int ns_desync(const NetSession *s, uint32_t *frame, int *peer) {
    if (s->desync) {
        if (frame)
            *frame = s->desync_frame;
        if (peer)
            *peer = s->desync_peer;
    }
    return s->desync;
}

unsigned long ns_compared(const NetSession *s) { return s->compared; }

uint32_t ns_have(const NetSession *s, int player) {
    return player >= 0 && player < s->np ? have_of(s, player) : 0;
}

uint32_t ns_have_direct(const NetSession *s, int player) {
    return player >= 0 && player < s->np ? s->have[player] : 0;
}

int ns_pad_known(const NetSession *s, int player, uint32_t frame, NsPad *out) {
    if (player < 0 || player >= s->np || frame >= s->have[player] || frame + NS_RING <= s->have[player])
        return 0;
    *out = s->pads[player][frame % NS_RING];
    return 1;
}

int ns_fill(NetSession *s, int player, uint32_t first, uint32_t count, const NsPad *pads) {
    uint32_t i;
    if (player < 0 || player >= s->np || player == s->local)
        return -1;
    for (i = 0; i < count; i++) {
        uint32_t f = first + i;
        if (f != s->have[player])
            continue;           /* (one we have, or a gap: filled by nothing) */
        if (f >= ring_base(s) + NS_RING)
            break;
        s->pads[player][f % NS_RING] = pads[i];
        s->have[player]++;
    }
    return 0;
}

int ns_drop(NetSession *s, int player, uint32_t frame) {
    if (player < 0 || player >= s->np || player == s->local || s->have[player] < frame)
        return -1;
    s->dropped[player] = 1;
    s->drop_frame[player] = frame;
    s->have[player] = frame;    /* (pads known past the drop are the drop's: blank) */
    return 0;
}

int ns_dropped(const NetSession *s, int player) {
    return player >= 0 && player < s->np && s->dropped[player];
}

uint32_t ns_acked(const NetSession *s, int peer) {
    return peer >= 0 && peer < s->np ? s->acked[peer] : 0;
}
