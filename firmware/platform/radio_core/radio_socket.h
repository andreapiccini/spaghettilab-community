/** Shared nonblocking TCP stream pump: actual POSIX/lwIP sockets, no Flow dispatch. */
#pragma once
#include "radio_core.h"

typedef struct
{
    int listener;
    int client;
    uint32_t operation;
    uint32_t generation;
    uint16_t port;
    uint8_t pendingSize;
    uint8_t pending[64];
} RadioSocket;

void radio_socket_init(RadioSocket *socket);
/** Call only on an initialized/closed socket. Port0 is for loopback tests. */
ErrorCode radio_socket_start(RadioSocket *socket, uint32_t operation, uint16_t port,
                             uint8_t loopback);
/** One bounded nonblocking accept/read/write turn; never waits for a peer.
 * Backpressure retains pending RX bytes. Client loss leaves the listener up. */
ErrorCode radio_socket_pump(RadioSocket *socket);
void radio_socket_close(RadioSocket *socket);
