#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#ifdef ESP_PLATFORM
#include "lwip/sockets.h"
#else
#include <sys/socket.h>
#include <netinet/in.h>
#endif
#include "radio_socket.h"
#include "error_codes.h"

static uint8_t temporary(int error)
{
    return error == EAGAIN || error == EWOULDBLOCK || error == EINTR;
}

static void clientClose(RadioSocket *s)
{
    if (s->client >= 0)
    {
        close(s->client);
    }
    if (s->generation)
    {
        (void)radio_core_detach(RADIO_WIFI, s->operation, s->generation);
    }
    s->client = -1;
    s->generation = 0;
    s->pendingSize = 0;
}

void radio_socket_init(RadioSocket *s)
{
    if (s)
    {
        memset(s, 0, sizeof *s);
        s->listener = s->client = -1;
    }
}

void radio_socket_close(RadioSocket *s)
{
    if (!s)
    {
        return;
    }
    clientClose(s);
    if (s->listener >= 0)
    {
        close(s->listener);
    }
    radio_socket_init(s);
}

ErrorCode radio_socket_start(RadioSocket *s, uint32_t operation, uint16_t port, uint8_t loopback)
{
    if (!s || !operation || loopback > 1 || (!port && !loopback))
    {
        return HAL_INVALID_PARAM;
    }
    if (s->listener >= 0 || s->client >= 0)
    {
        return HAL_BUSY;
    }
    int fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd < 0)
    {
        return HAL_IO;
    }
    int yes = 1;
    (void)setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    uint32_t selectedAddress;
    if (loopback)
    {
        selectedAddress = 0x7f000001u;
    }
    else
    {
        selectedAddress = INADDR_ANY;
    }
    struct sockaddr_in address = {
        .sin_family = AF_INET, .sin_port = htons(port), .sin_addr.s_addr = htonl(selectedAddress)};
    if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0 ||
        bind(fd, (struct sockaddr *)&address, sizeof address) < 0 || listen(fd, 1) < 0)
    {
        close(fd);
        return HAL_IO;
    }
    socklen_t size = sizeof address;
    if (getsockname(fd, (struct sockaddr *)&address, &size) < 0)
    {
        close(fd);
        return HAL_IO;
    }
    ErrorCode err = radio_core_ready(RADIO_WIFI, operation);
    if (err != ERR_OK)
    {
        close(fd);
        return err;
    }
    s->operation = operation;
    s->listener = fd;
    s->port = ntohs(address.sin_port);
    return ERR_OK;
}

ErrorCode radio_socket_pump(RadioSocket *s)
{
    if (!s || s->listener < 0)
    {
        return HAL_INVALID_PARAM;
    }
    RadioConfig config;
    if (radio_core_configuration(RADIO_WIFI, s->operation, &config) != ERR_OK)
    {
        radio_socket_close(s);
        return HAL_UNKNOWN_ID;
    }
    if (s->client >= 0)
    {
        RadioStatus status;
        ErrorCode err = radio_core_link_status(RADIO_WIFI, &status);
        if (err != ERR_OK || !status.connected || status.generation != s->generation)
        {
            clientClose(s);
            return ERR_OK;
        }
    }
    if (s->client < 0)
    {
        int fd = accept(s->listener, NULL, NULL);
        if (fd < 0)
        {
            if (temporary(errno))
            {
                return HAL_BUSY;
            }
            else
            {
                return HAL_IO;
            }
        }
        if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0)
        {
            close(fd);
            return HAL_IO;
        }
#ifdef SO_NOSIGPIPE
        int yes = 1;
        (void)setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof yes);
#endif
        uint32_t generation = 0;
        ErrorCode err = radio_core_attach(RADIO_WIFI, s->operation, &generation);
        if (err != ERR_OK)
        {
            close(fd);
            return err;
        }
        s->client = fd;
        s->generation = generation;
        s->pendingSize = 0;
    }
    if (!s->pendingSize)
    {
        int n = (int)recv(s->client, s->pending, sizeof s->pending, 0);
        if (n == 0)
        {
            clientClose(s);
            return ERR_OK;
        }
        if (n < 0)
        {
            if (!temporary(errno))
            {
                clientClose(s);
                return ERR_OK;
            }
        }
        else
        {
            s->pendingSize = (uint8_t)n;
        }
    }
    if (s->pendingSize)
    {
        ErrorCode err =
            radio_core_feed(RADIO_WIFI, s->operation, s->generation, s->pending, s->pendingSize);
        if (err == ERR_OK)
        {
            s->pendingSize = 0;
        }
        else if (err != HAL_BUSY)
        {
            clientClose(s);
            return err;
        }
    }
    uint8_t bytes[256];
    uint16_t size = 0;
    ErrorCode err = radio_core_tx_peek(RADIO_WIFI, s->generation, bytes, sizeof bytes, &size);
    if (err == HAL_BUSY)
    {
        return ERR_OK;
    }
    if (err != ERR_OK)
    {
        clientClose(s);
        return err;
    }
    int flags = 0;
#ifdef MSG_NOSIGNAL
    flags = MSG_NOSIGNAL;
#endif
    int n = (int)send(s->client, bytes, size, flags);
    if (n <= 0)
    {
        if (n == 0 || !temporary(errno))
        {
            clientClose(s);
        }
        return ERR_OK;
    }
    err = radio_core_tx_consume(RADIO_WIFI, s->generation, (uint16_t)n);
    if (err != ERR_OK)
    {
        clientClose(s);
    }
    return err;
}
