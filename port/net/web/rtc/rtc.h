/*
 * The part of libdatachannel's C API (rtc/rtc.h) that port/net/rtc.c uses,
 * for WebAssembly, where it is the browser's WebRTC and WebSocket
 * (port/net/web/rtc_web.js and rtc_web.c; docs/NETPLAY.md, "Transport").
 * The names, the callbacks' arguments and the meanings are libdatachannel's
 * (MPL-2.0: NOTICES.md); the structs hold only the fields rtc.c sets, so
 * their layout is this file's own.  datachannel-wasm, the same author's
 * C++ API over the browser's, was the reference for the binding.
 */
#ifndef PORT_WEB_RTC_H
#define PORT_WEB_RTC_H

#include <stdbool.h>

#define RTC_API

typedef enum {
    RTC_NEW = 0,
    RTC_CONNECTING = 1,
    RTC_CONNECTED = 2,
    RTC_DISCONNECTED = 3,
    RTC_FAILED = 4,
    RTC_CLOSED = 5
} rtcState;

typedef enum {
    RTC_LOG_NONE = 0,
    RTC_LOG_FATAL = 1,
    RTC_LOG_ERROR = 2,
    RTC_LOG_WARNING = 3,
    RTC_LOG_INFO = 4,
    RTC_LOG_DEBUG = 5,
    RTC_LOG_VERBOSE = 6
} rtcLogLevel;

typedef enum { RTC_TRANSPORT_POLICY_ALL = 0, RTC_TRANSPORT_POLICY_RELAY = 1 } rtcTransportPolicy;

typedef struct {
    const char **iceServers;    /* "stun:HOST:PORT", "turn:USER:PASS@HOST:PORT" */
    int iceServersCount;
    rtcTransportPolicy iceTransportPolicy; /* (the browser's iceTransportPolicy) */
} rtcConfiguration;

typedef struct {
    bool unordered;
    bool unreliable;
    unsigned int maxPacketLifeTime;
    unsigned int maxRetransmits;
} rtcReliability;

typedef struct {
    rtcReliability reliability;
} rtcDataChannelInit;

typedef struct {
    int unused;
} rtcWsConfiguration;

/* a message's size: >= 0 binary, < 0 a NUL-terminated string */
typedef void(RTC_API *rtcLogCallbackFunc)(rtcLogLevel level, const char *message);
typedef void(RTC_API *rtcDescriptionCallbackFunc)(int pc, const char *sdp, const char *type, void *ptr);
typedef void(RTC_API *rtcCandidateCallbackFunc)(int pc, const char *cand, const char *mid, void *ptr);
typedef void(RTC_API *rtcStateChangeCallbackFunc)(int pc, rtcState state, void *ptr);
typedef void(RTC_API *rtcDataChannelCallbackFunc)(int pc, int dc, void *ptr);
typedef void(RTC_API *rtcOpenCallbackFunc)(int id, void *ptr);
typedef void(RTC_API *rtcClosedCallbackFunc)(int id, void *ptr);
typedef void(RTC_API *rtcErrorCallbackFunc)(int id, const char *error, void *ptr);
typedef void(RTC_API *rtcMessageCallbackFunc)(int id, const char *message, int size, void *ptr);

void rtcInitLogger(rtcLogLevel level, rtcLogCallbackFunc cb);
void rtcCleanup(void);
void rtcSetUserPointer(int id, void *ptr);

int rtcCreatePeerConnection(const rtcConfiguration *config);
int rtcDeletePeerConnection(int pc);
int rtcSetLocalDescriptionCallback(int pc, rtcDescriptionCallbackFunc cb);
int rtcSetLocalCandidateCallback(int pc, rtcCandidateCallbackFunc cb);
int rtcSetStateChangeCallback(int pc, rtcStateChangeCallbackFunc cb);
int rtcSetDataChannelCallback(int pc, rtcDataChannelCallbackFunc cb);
int rtcSetRemoteDescription(int pc, const char *sdp, const char *type);
int rtcAddRemoteCandidate(int pc, const char *cand, const char *mid);

int rtcCreateDataChannelEx(int pc, const char *label, const rtcDataChannelInit *init);
int rtcDeleteDataChannel(int dc);

int rtcCreateWebSocketEx(const char *url, const rtcWsConfiguration *config);
int rtcDeleteWebSocket(int ws);

/* a data channel's or a websocket's */
int rtcSetOpenCallback(int id, rtcOpenCallbackFunc cb);
int rtcSetClosedCallback(int id, rtcClosedCallbackFunc cb);
int rtcSetErrorCallback(int id, rtcErrorCallbackFunc cb);
int rtcSetMessageCallback(int id, rtcMessageCallbackFunc cb);
int rtcSendMessage(int id, const char *data, int size);
bool rtcIsOpen(int id);

/* The binding's own: the browser's events since the last call, each one's
   callback called now, on the caller's thread (rtc.c's nt_poll).  The
   browser runs its events only while the program waits (Asyncify's
   sleeps), so they are kept until this asks for them rather than calling
   into the program from an event handler. */
void rtc_web_pump(void);

#endif
