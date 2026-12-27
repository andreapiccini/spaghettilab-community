/** Actual TCP loopback, same nonblocking pump compiled for lwIP on ESP32-S3. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "unity.h"
#include "radio_socket.h"
#include "sim_control.h"
#include "error_codes.h"
static RadioSocket server;
static int client;
static uint32_t operation;
static uint32_t generation;
static uint8_t bytes[1400];

void setUp(void)
{
    simReset();
    radio_socket_init(&server);
    client = -1;
    RadioConfig config = {.port = 3333};
    strcpy(config.ssid, "loopback-test");
    strcpy(config.password, "temporary-test-code");
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(1));
    TEST_ASSERT_EQUAL(ERR_OK, radio_core_start(RADIO_WIFI, &config, &operation));
    ErrorCode err = radio_socket_start(&server, operation, 0, 1);
    if (err != ERR_OK)
    {
        fprintf(stderr, "TCP loopback setup: %s\n", strerror(errno));
    }
    TEST_ASSERT_EQUAL(ERR_OK, err);

    for (unsigned i = 0; i < sizeof bytes; i++)
    {
        bytes[i] = (uint8_t)(i * 13 + 3);
    }
}

void tearDown(void)
{
    if (client >= 0)
    {
        close(client);
    }
    radio_socket_close(&server);
}

static void pump(void)
{
    ErrorCode err = radio_socket_pump(&server);
    TEST_ASSERT_TRUE(err == ERR_OK || err == HAL_BUSY);
}

static void connectPeer(void)
{
    client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    TEST_ASSERT_TRUE(client >= 0);
    struct sockaddr_in address = {.sin_family = AF_INET,
                                  .sin_port = htons(server.port),
                                  .sin_addr.s_addr = htonl(0x7f000001u)};
    TEST_ASSERT_EQUAL(0, connect(client, (struct sockaddr *)&address, sizeof address));
    TEST_ASSERT_EQUAL(0, fcntl(client, F_SETFL, O_NONBLOCK));

    for (unsigned n = 0; n < 10000 && !server.generation; n++)
    {
        pump();
    }
    TEST_ASSERT_NOT_EQUAL(0, server.generation);
    generation = server.generation;
    RadioEvent event;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_receive(&event));
    TEST_ASSERT_EQUAL(RADIO_CONNECTED_EVENT, event.kind);
}

static void clientWrite(unsigned size)
{
    unsigned at = 0;

    for (unsigned n = 0; n < 10000 && at < size; n++)
    {
        int sent = (int)send(client, bytes + at, size - at, 0);
        if (sent > 0)
        {
            at += (unsigned)sent;
        }
        else
        {
            TEST_ASSERT_TRUE(errno == EAGAIN || errno == EWOULDBLOCK);
        }
        pump();
    }
    TEST_ASSERT_EQUAL(size, at);
}

static void test_real_tcp_fragmented_rx_matches_byte_stream(void)
{
    connectPeer();
    clientWrite(600);
    uint8_t out[600];
    unsigned at = 0;

    for (unsigned n = 0; n < 10000 && at < sizeof out; n++)
    {
        pump();
        RadioEvent event;

        while (hal_radio_receive(&event) == ERR_OK)
        {
            TEST_ASSERT_EQUAL(RADIO_DATA, event.kind);
            TEST_ASSERT_EQUAL(generation, event.generation);
            TEST_ASSERT_LESS_OR_EQUAL(sizeof out, at + event.length);
            memcpy(out + at, event.data, event.length);
            at += event.length;
        }
    }
    TEST_ASSERT_EQUAL(sizeof out, at);
    TEST_ASSERT_EQUAL_MEMORY(bytes, out, sizeof out);
}

static void test_real_tcp_partial_tx_and_backpressure_preserve_all_bytes(void)
{
    connectPeer();
    unsigned queued = 0;
    unsigned received = 0;
    uint8_t out[1400];

    for (unsigned n = 0; n < 10000 && received < sizeof out; n++)
    {
        if (queued < sizeof bytes)
        {
            uint16_t sent = 0;
            ErrorCode err = hal_radio_send(
                RADIO_WIFI, generation, bytes + queued, sizeof bytes - queued, &sent);
            TEST_ASSERT_TRUE(err == ERR_OK || err == HAL_BUSY);
            queued += sent;
        }
        pump();
        int count = (int)recv(client, out + received, sizeof out - received, 0);
        if (count > 0)
        {
            received += (unsigned)count;
        }
        else
        {
            TEST_ASSERT_TRUE(count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK));
        }
    }
    TEST_ASSERT_EQUAL(sizeof out, received);
    TEST_ASSERT_EQUAL_MEMORY(bytes, out, sizeof out);
}

static void test_real_tcp_rx_full_retains_pending_suffix(void)
{
    connectPeer();
    clientWrite(sizeof bytes);

    /* TCP delivery is asynchronous. Wait for actual backpressure rather than
     * assuming50 zero-delay pumps let the kernel deliver all1400bytes. */
    for (unsigned n = 0; n < 1000 && !server.pendingSize; n++)
    {
        pump();
        if (!server.pendingSize)
        {
            struct timespec pause = {0, 1000000};
            nanosleep(&pause, NULL);
        }
    }
    TEST_ASSERT_NOT_EQUAL(0, server.pendingSize);
    uint8_t out[1400];
    unsigned at = 0;

    for (unsigned n = 0; n < 10000 && at < sizeof out; n++)
    {
        RadioEvent event;

        while (hal_radio_receive(&event) == ERR_OK)
        {
            TEST_ASSERT_EQUAL(RADIO_DATA, event.kind);
            TEST_ASSERT_LESS_OR_EQUAL(sizeof out, at + event.length);
            memcpy(out + at, event.data, event.length);
            at += event.length;
        }
        pump();
    }
    TEST_ASSERT_EQUAL(sizeof out, at);
    TEST_ASSERT_EQUAL_MEMORY(bytes, out, sizeof out);
}

static void test_real_reconnect_does_not_inherit_queued_tx_or_late_data(void)
{
    connectPeer();
    uint32_t old = generation;
    uint16_t sent = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_send(RADIO_WIFI, old, bytes, 100, &sent));
    close(client);
    client = -1;

    for (unsigned n = 0; n < 10000 && server.generation; n++)
    {
        pump();
    }
    TEST_ASSERT_EQUAL(0, server.generation);
    RadioEvent event;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_receive(&event));
    TEST_ASSERT_EQUAL(RADIO_DISCONNECTED_EVENT, event.kind);
    connectPeer();
    TEST_ASSERT_NOT_EQUAL(old, generation);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_send(RADIO_WIFI, old, bytes, 1, &sent));

    for (unsigned n = 0; n < 10; n++)
    {
        pump();
    }
    uint8_t out[100];
    TEST_ASSERT_EQUAL(-1, recv(client, out, sizeof out, 0));
    TEST_ASSERT_TRUE(errno == EAGAIN || errno == EWOULDBLOCK);
    clientWrite(64);
    unsigned at = 0;

    for (unsigned n = 0; n < 10000 && at < 64; n++)
    {
        pump();

        while (hal_radio_receive(&event) == ERR_OK)
        {
            TEST_ASSERT_EQUAL(RADIO_DATA, event.kind);
            TEST_ASSERT_EQUAL(generation, event.generation);
            TEST_ASSERT_LESS_OR_EQUAL(64, at + event.length);
            memcpy(out + at, event.data, event.length);
            at += event.length;
        }
    }
    TEST_ASSERT_EQUAL(64, at);
    TEST_ASSERT_EQUAL_MEMORY(bytes, out, 64);
}

static void test_disable_closes_old_listener_and_client(void)
{
    connectPeer();
    int listener = server.listener;
    int peer = server.client;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(0));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, radio_socket_pump(&server));
    TEST_ASSERT_EQUAL(-1, server.listener);
    TEST_ASSERT_EQUAL(-1, server.client);
    TEST_ASSERT_EQUAL(-1, fcntl(listener, F_GETFD));
    TEST_ASSERT_EQUAL(EBADF, errno);
    TEST_ASSERT_EQUAL(-1, fcntl(peer, F_GETFD));
    TEST_ASSERT_EQUAL(EBADF, errno);
}

static void test_address_loss_preserves_disconnect_and_restarts_listener(void)
{
    connectPeer();
    uint32_t old = generation;
    clientWrite(64);
    pump();
    TEST_ASSERT_EQUAL(ERR_OK, radio_core_wait(RADIO_WIFI, operation));
    radio_socket_close(&server);
    RadioEvent event;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_receive(&event));
    TEST_ASSERT_EQUAL(RADIO_DISCONNECTED_EVENT, event.kind);
    TEST_ASSERT_EQUAL(old, event.generation);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_radio_receive(&event));
    RadioStatus status;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_link_status(RADIO_WIFI, &status));
    TEST_ASSERT_EQUAL(RADIO_STARTING, status.state);
    close(client);
    client = -1;
    TEST_ASSERT_EQUAL(ERR_OK, radio_socket_start(&server, operation, 0, 1));
    connectPeer();
    TEST_ASSERT_NOT_EQUAL(old, generation);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, radio_core_feed(RADIO_WIFI, operation, old, bytes, 1));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_real_tcp_fragmented_rx_matches_byte_stream);
    RUN_TEST(test_real_tcp_partial_tx_and_backpressure_preserve_all_bytes);
    RUN_TEST(test_real_tcp_rx_full_retains_pending_suffix);
    RUN_TEST(test_real_reconnect_does_not_inherit_queued_tx_or_late_data);
    RUN_TEST(test_disable_closes_old_listener_and_client);
    RUN_TEST(test_address_loss_preserves_disconnect_and_restarts_listener);
    return UNITY_END();
}
