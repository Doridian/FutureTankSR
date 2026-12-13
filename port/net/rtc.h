/*
 * The netplay transport (docs/NETPLAY.md, "Transport"): WebRTC data
 * channels to every other peer of a room, found and connected through a
 * signaling server that speaks matchbox's protocol (matchbox_server, or
 * port/tools/signal_server.py).  Natively it is libdatachannel's C API
 * (its websocket client for the signaling too); on the page, the same
 * C API over the browser's RTCPeerConnection and WebSocket (port/net/web).
 *
 * The room's peers are links, numbered from 0 in the order they appear.
 * Each link's one data channel is unordered and unreliable (no
 * retransmits): the session (session.c) repeats what wasn't acknowledged.
 * libdatachannel calls back on its own threads; those calls only queue,
 * and everything is done on the caller's thread in nt_poll.
 */
#ifndef NET_RTC_H
#define NET_RTC_H

#include <stddef.h>

#define NT_MAX_LINKS 16

typedef struct NetTransport NetTransport;

enum {
    NT_EV_NONE,
    NT_EV_ID,           /* the server gave this peer its id (nt_self_id) */
    NT_EV_OPEN,         /* link's data channel is open: messages can go both ways */
    NT_EV_MESSAGE,      /* a message from link (data, size) */
    NT_EV_CLOSED,       /* link is gone (it left the room, or the connection failed) */
    NT_EV_ERROR,        /* the signaling server's connection failed or closed (text) */
};

typedef struct {
    int type, link;
    const char *data;   /* the message's (valid until the next nt_poll) */
    size_t size;
} NtEvent;

/* the room's url (ws://host:port/room), the ICE servers (stun:..., turn:...),
   libdatachannel's log level (0 none ... 6 verbose) */
NetTransport *nt_open(const char *url, const char *const *ice, int nice, int log_level);
/* set before nt_open: only relayed candidates, through a TURN server (no
   host or server-reflexive ones: neither peer's address is given to the
   other) */
extern int nt_relay_only;
void nt_close(NetTransport *t);
/* the next event (NT_EV_NONE: none waiting) */
int nt_poll(NetTransport *t, NtEvent *ev);
/* a message to link, if its channel is open: 0, else -1 */
int nt_send(NetTransport *t, int link, const void *data, size_t size);
/* the server's id of this peer, of link ("" until known) */
const char *nt_self_id(const NetTransport *t);
const char *nt_link_id(const NetTransport *t, int link);
/* link's state: 0 connecting (or no such link), 1 open, 2 closed; the
   link of a peer by its id (-1: none) */
int nt_link_state(const NetTransport *t, int link);
int nt_link_find(const NetTransport *t, const char *id);
/* natively: two peer connections in this process joined directly, a data
   channel opened and a message sent each way (a package's check): 0 if it
   worked within timeout_s seconds, -1 if not or no transport */
int nt_selftest(double timeout_s);
#define nt_link_open(t, link) (nt_link_state(t, link) == 1)

#endif
