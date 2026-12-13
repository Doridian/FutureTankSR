/*
 * The netplay session (docs/NETPLAY.md): the players' inputs exchanged
 * frame by frame over an unreliable, unordered link, and the peers' state
 * hashes compared.  It knows nothing of the transport: the host gives it
 * each packet that arrived (ns_receive) and sends what it makes
 * (ns_packet), over WebRTC data channels in a match (phase 3) or the
 * loopback harness's simulated link (port/host/netplay.c).
 *
 * A mesh: every peer sends its own player's inputs to every other peer.
 * Frames are counted from the session's start (0), and the first `delay`
 * frames have every player's pad blank; the local player's pad for frame
 * f is given before frame f - delay is played (the input delay), so a
 * peer can play frame f once every peer's pad for it has arrived
 * (delay-based lockstep: ns_ready).  Each packet carries every input of
 * the sender's the receiver hasn't acknowledged (up to NS_MAX_SEND), the
 * newest frame the sender has of the receiver's, and the sender's latest
 * state hashes, so a lost packet costs nothing but time.
 *
 * Rollback (phase 4, port/host/rollback.c) plays ahead of the pads with
 * predicted ones (ns_predict: a player's last pad repeated) and plays the
 * frames again once the real ones differ; a frame is confirmed when every
 * player's pad for it has come (ns_confirmed), and only confirmed frames'
 * hashes go to ns_hash.  Each packet also carries the sender's frame and
 * its advantage over the receiver, for the peers to steer their clocks
 * to each other (ns_advantage).
 */
#ifndef NET_SESSION_H
#define NET_SESSION_H

#include <stddef.h>
#include <stdint.h>

#define NS_MAXP 4
#define NS_RING 256             /* frames of inputs and hashes kept */
#define NS_MAX_SEND 64          /* inputs in one packet at most */
#define NS_HASHES 8             /* the sender's latest hashes in a packet */
#define NS_PAD_BYTES 9
#define NS_PACKET_MAX (24 + NS_HASHES * 12 + NS_MAX_SEND * NS_PAD_BYTES)

typedef struct {
    uint16_t buttons;
    int8_t x, y;
    uint8_t kind;       /* the pad's answer: 0 digital, 0x73 the DualShock's analog mode, 0x53 the analog joystick */
    uint8_t sticks[4];  /* RX RY LX LY (an analog kind's) */
} NsPad;

typedef struct NetSession NetSession;

/* a session of nplayers (2 to 4), this peer's player `local` (0 based),
   with `delay` frames of input delay */
NetSession *ns_new(int nplayers, int local, int delay);
void ns_free(NetSession *s);

/* the next frame whose local pad is wanted (frame + delay of the next to
   play), and that pad */
uint32_t ns_next_local(const NetSession *s);
void ns_local(NetSession *s, uint32_t frame, NsPad pad);

/* whether every player's pad for frame is here, and the four (blank past
   nplayers); the frame played (its ring slot free again after NS_RING) */
int ns_ready(const NetSession *s, uint32_t frame);
void ns_pads(const NetSession *s, uint32_t frame, NsPad out[4]);
void ns_played(NetSession *s, uint32_t frame);

/* rollback: every player's pad is here for every frame below this (the
   confirmed frames); frame's pads, each player's last known one where its
   own hasn't come: a mask of the players predicted (0: every pad real) */
uint32_t ns_confirmed(const NetSession *s);
int ns_predict(const NetSession *s, uint32_t frame, NsPad out[4]);

/* the next frame this peer plays (sent with the packets); peer's frame
   advantage: local, this peer's frame less the newest the peer said, and
   remote, the peer's own over this one as it said (both include the
   one-way latency, which cancels in local - remote: twice how far this
   peer is ahead).  0 until the peer has been heard from. */
void ns_set_frame(NetSession *s, uint32_t frame);
int ns_advantage(const NetSession *s, int peer, int *local, int *remote);

/* this peer's state hash at frame's boundary (after the frame), compared
   with the peers' as theirs arrive */
void ns_hash(NetSession *s, uint32_t frame, uint64_t hash);

/* the packet for peer (a player), into buf (NS_PACKET_MAX bytes): its
   size; a packet from peer: 0, or -1 if it isn't one */
size_t ns_packet(NetSession *s, int peer, uint8_t *buf);
int ns_receive(NetSession *s, int peer, const uint8_t *buf, size_t n);

/* a desync: the first frame whose hashes differed and the peer (0: none) */
int ns_desync(const NetSession *s, uint32_t *frame, int *peer);
/* how many of the peers' hashes were compared with this peer's */
unsigned long ns_compared(const NetSession *s);

/* player's pads known for every frame below this; the frame below which
   peer has acknowledged every one of this peer's (a match's end: a peer
   lingers until the others have all its inputs) */
uint32_t ns_have(const NetSession *s, int player);
uint32_t ns_acked(const NetSession *s, int peer);

/* A player who left (phase 5, netmatch.c's hand-over to the CPU): the
   peers agree on a frame F at or past every one's pads of it; each fills
   in the pads it lacks below F (ns_fill: from the peers that have them),
   then ns_drop: from F on the player's pads are blank and known, nothing
   more of its is taken, and it is no longer waited for.  ns_have_direct
   is the pads come from it (or filled), not the drop's; ns_pad_known one
   of them still in the ring. */
uint32_t ns_have_direct(const NetSession *s, int player);
int ns_pad_known(const NetSession *s, int player, uint32_t frame, NsPad *out);
int ns_fill(NetSession *s, int player, uint32_t first, uint32_t count, const NsPad *pads);
int ns_drop(NetSession *s, int player, uint32_t frame);     /* 0, or -1: its pads below frame aren't all here */
int ns_dropped(const NetSession *s, int player);

#endif
