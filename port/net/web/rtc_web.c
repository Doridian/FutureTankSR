/*
 * The browser's WebRTC behind libdatachannel's C API (rtc/rtc.h here):
 * what takes a struct is unpacked here and handed to rtc_web.js as plain
 * values; the rest is rtc_web.js's.
 */
#ifdef __EMSCRIPTEN__

#include <stdlib.h>
#include <string.h>

#include "rtc/rtc.h"

/* rtc_web.js's */
int rtcw_pc_new(const char *ice, int relay);
int rtcw_dc_new(int pc, const char *label, int ordered, int max_retransmits);
int rtcw_ws_new(const char *url);

int rtcCreatePeerConnection(const rtcConfiguration *config) {
    /* the ICE servers as one string, a line each */
    size_t n = 1;
    char *ice;
    int pc;
    for (int i = 0; i < config->iceServersCount; i++)
        n += strlen(config->iceServers[i]) + 1;
    ice = malloc(n);
    if (!ice)
        return -1;
    ice[0] = 0;
    for (int i = 0; i < config->iceServersCount; i++) {
        strcat(ice, config->iceServers[i]);
        strcat(ice, "\n");
    }
    pc = rtcw_pc_new(ice, config->iceTransportPolicy == RTC_TRANSPORT_POLICY_RELAY);
    free(ice);
    return pc;
}

int rtcCreateDataChannelEx(int pc, const char *label, const rtcDataChannelInit *init) {
    const rtcReliability *r = &init->reliability;
    return rtcw_dc_new(pc, label, !r->unordered, r->unreliable ? (int)r->maxRetransmits : -1);
}

int rtcCreateWebSocketEx(const char *url, const rtcWsConfiguration *config) {
    (void)config;
    return rtcw_ws_new(url);
}

#endif
