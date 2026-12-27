/** RAD-02: deterministic radio hardware boundary, not a second Flow dispatcher. */
#include <string.h>
#include "hal_radio.h"
#include "radio_core.h"
#include "sim_control.h"
#include "error_codes.h"
static uint32_t operations[RADIO_TRANSPORT_COUNT];

void simRadioReset(void)
{
    memset(operations, 0, sizeof operations);
    radioCoreReset();
}

ErrorCode hal_radio_enable(uint8_t on)
{
    ErrorCode err = radio_core_enable(on);
    if (err == ERR_OK && !on)
    {
        memset(operations, 0, sizeof operations);
    }
    return err;
}

ErrorCode hal_radio_status(uint8_t *enabled)
{
    return radio_core_status(enabled);
}

ErrorCode hal_radio_connect(RadioTransport kind, const RadioConfig *config)
{
    if ((unsigned)kind >= RADIO_TRANSPORT_COUNT)
    {
        return HAL_INVALID_PARAM;
    }
    ErrorCode err = radio_core_start(kind, config, &operations[kind]);
    if (err == ERR_OK)
    {
        err = radio_core_ready(kind, operations[kind]);
    }
    return err;
}

ErrorCode hal_radio_link_status(RadioTransport kind, RadioStatus *status)
{
    return radio_core_link_status(kind, status);
}

ErrorCode hal_radio_receive(RadioEvent *event)
{
    return radio_core_receive(event);
}

ErrorCode hal_radio_send(RadioTransport kind, uint32_t generation, const uint8_t *bytes,
                         uint16_t size, uint16_t *sent)
{
    return radio_core_send(kind, generation, bytes, size, sent);
}

ErrorCode hal_radio_disconnect(RadioTransport kind, uint32_t generation)
{
    if ((unsigned)kind >= RADIO_TRANSPORT_COUNT)
    {
        return HAL_INVALID_PARAM;
    }
    return radio_core_detach(kind, operations[kind], generation);
}

ErrorCode simRadioPeer(RadioTransport kind, uint8_t on, uint32_t *generation)
{
    if ((unsigned)kind >= RADIO_TRANSPORT_COUNT || on > 1 || !generation)
    {
        return HAL_INVALID_PARAM;
    }
    if (on)
    {
        return radio_core_attach(kind, operations[kind], generation);
    }
    else
    {
        return radio_core_detach(kind, operations[kind], *generation);
    }
}

ErrorCode simRadioInject(RadioTransport kind, uint32_t generation, const uint8_t *bytes,
                         uint16_t size)
{
    if ((unsigned)kind >= RADIO_TRANSPORT_COUNT)
    {
        return HAL_INVALID_PARAM;
    }
    return radio_core_feed(kind, operations[kind], generation, bytes, size);
}

uint16_t simRadioTake(RadioTransport kind, uint32_t generation, uint8_t *bytes, uint16_t capacity)
{
    uint16_t size = 0;
    if (radio_core_tx_peek(kind, generation, bytes, capacity, &size) != ERR_OK)
    {
        return 0;
    }
    if (radio_core_tx_consume(kind, generation, size) == ERR_OK)
    {
        return size;
    }
    else
    {
        return 0;
    }
}

ErrorCode hal_radio_tx_pending(RadioTransport kind, uint32_t generation, uint16_t *bytes)
{
    return radio_core_tx_pending(kind, generation, bytes);
}

uint32_t simRadioOperation(RadioTransport transport)
{
    if ((unsigned)transport < RADIO_TRANSPORT_COUNT)
    {
        return operations[transport];
    }
    else
    {
        return 0;
    }
}

ErrorCode hal_radio_pairing_key(const uint8_t psk[32])
{
    (void)psk;
    return ERR_OK;
} /* SMP itself is modeled only by the SDK-boundary tests. */
