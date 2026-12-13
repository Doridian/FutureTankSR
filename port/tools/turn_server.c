/* A STUN and TURN server for trying the online match's TURN option here
 * (docs/NETPLAY.md, "Internet play"): libjuice's own server (the one a
 * PORT_NETPLAY=FETCH build fetches with libdatachannel; built there as
 * futuretanksr_turn, not by default).  Not for the internet: one user, no
 * limits beyond libjuice's defaults.
 *
 *   futuretanksr_turn [PORT [USER PASS [BIND]]]   (3478 test test 127.0.0.1)
 *
 * Prints "turn: listening on BIND:PORT" and serves until killed. */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <juice/juice.h>

static volatile sig_atomic_t stop;

static void on_signal(int s) {
    (void)s;
    stop = 1;
}

int main(int argc, char **argv) {
    juice_server_credentials_t cred = {argc > 3 ? argv[2] : "test", argc > 3 ? argv[3] : "test", 0};
    juice_server_config_t c;
    juice_server_t *srv;

    memset(&c, 0, sizeof c);
    c.port = (uint16_t)(argc > 1 ? atoi(argv[1]) : 3478);
    c.credentials = &cred;
    c.credentials_count = 1;
    c.max_allocations = 16;
    c.max_peers = 16;
    c.bind_address = argc > 4 ? argv[4] : "127.0.0.1";
    c.relay_port_range_begin = 49200;
    c.relay_port_range_end = 49300;
    c.realm = "futuretanksr";
    juice_set_log_level(getenv("TURN_LOG") ? JUICE_LOG_LEVEL_DEBUG : JUICE_LOG_LEVEL_WARN);
    srv = juice_server_create(&c);
    if (!srv) {
        fprintf(stderr, "turn: can't serve on %s:%u\n", c.bind_address, c.port);
        return 1;
    }
    printf("turn: listening on %s:%u (user %s)\n", c.bind_address, juice_server_get_port(srv), cred.username);
    fflush(stdout);
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    while (!stop)
        usleep(100000);
    juice_server_destroy(srv);
    return 0;
}
