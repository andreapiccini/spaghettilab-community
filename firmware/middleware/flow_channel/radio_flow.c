/** RAD-02..04: physical USB configuration; wireless dispatch follows below. */
#include <string.h>
#include "radio_flow.h"
#include "radio_protocol.h"
#include "flow_private.h"
#include "hmac_sha256.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "error_codes.h"

typedef struct
{
    uint8_t input[CODEC_MAX_PACKET];
    uint8_t output[CODEC_MAX_PACKET];
    uint16_t input_len;
    uint16_t length;
    uint16_t sent;
    uint16_t rawLength;
    uint32_t generation;
    uint32_t epoch;
    uint64_t ticket;
    uint64_t deadline;
    uint8_t discard;
    uint8_t kind;
    uint8_t delimiter;
    uint8_t retiring;
    uint8_t retired;
    uint32_t retireId;
    uint64_t drainedAt;
} RadioLink;

typedef struct
{
    RadioPairing pair;
    RadioLink links[RADIO_TRANSPORT_COUNT];
} RadioFlow;

static RadioFlow *radio;

static ErrorCode ensureState(void)
{
    if (radio)
    {
        return ERR_OK;
    }
    RadioFlow *created = NULL;
    ErrorCode err = hal_big_alloc(sizeof *created, (void **)&created);
    if (err == ERR_OK)
    {
        memset(created, 0, sizeof *created);
        radio_pairing_init(&created->pair);
        radio = created;
    }
    return err;
}

ErrorCode flow_radio_init(void)
{
    radio = NULL;
    return flow_channel_register(sbb_Frame_radio_control_tag, flow_radio_control);
}

static FlowChannel channelFor(unsigned transport)
{
    if (transport == RADIO_WIFI)
    {
        return CHANNEL_WIFI;
    }
    else
    {
        return CHANNEL_BLE;
    }
}

static void forget(unsigned transport)
{
    RadioLink *link = &radio->links[transport];
    uint32_t generation = link->generation;
    crypto_wipe(link, sizeof *link);
    if (generation)
    {
        radio_pairing_disconnect(&radio->pair, (RadioTransport)transport, generation);
    }
    flow_channel_radio_lost(channelFor(transport));
}

void flow_radio_close(FlowChannel channel)
{
    if (!radio || !flow_channel_is_radio(channel))
    {
        return;
    }
    unsigned transport = (unsigned)channel - CHANNEL_WIFI;
    RadioStatus status;
    if (hal_radio_link_status((RadioTransport)transport, &status) == ERR_OK && status.connected)
    {
        (void)hal_radio_disconnect((RadioTransport)transport, status.generation);
    }
    forget(transport);
}

void flow_radio_close_all(void)
{
    if (!radio)
    {
        return;
    }

    for (unsigned i = 0; i < RADIO_TRANSPORT_COUNT; i++)
    {
        flow_radio_close(channelFor(i));
    }
}

void flow_radio_clear_tx(void)
{
    if (!radio)
    {
        return;
    }

    for (unsigned i = 0; i < RADIO_TRANSPORT_COUNT; i++)
    {
        RadioLink *link = &radio->links[i];
        if (link->kind == 2)
        {
            if (link->sent)
            {
                link->delimiter = 1;
            }
            crypto_wipe(link->output, sizeof link->output);
            link->length = link->sent = link->kind = 0;
            link->ticket = 0;
        }
    }
}

/* The HAL copies wire bytes. A Flow entry retires only when the entire signed
 * wire packet was admitted. No Frame lock is acquired from the TX path. */
ErrorCode flow_radio_send(FlowChannel channel, uint64_t ticket, uint32_t epoch, const uint8_t *raw,
                          uint16_t length, uint16_t *accepted, uint8_t *pin)
{
    if (accepted)
    {
        *accepted = 0;
    }
    if (pin)
    {
        *pin = 0;
    }
    if (!radio || !flow_channel_is_radio(channel) || !accepted || !pin || !raw || !length ||
        length > FLOW_RADIO_RAW_MAX)
    {
        return COM_INVALID_MESSAGE;
    }
    unsigned transport = (unsigned)channel - CHANNEL_WIFI;
    RadioLink *link = &radio->links[transport];
    RadioSecurity *security =
        radio_pairing_session(&radio->pair, (RadioTransport)transport, link->generation);
    if (!security)
    {
        return HAL_FORBIDDEN;
    }
    if (link->kind == 1)
    {
        return HAL_BUSY;
    }
    if (link->length && (link->ticket != ticket || link->epoch != epoch))
    {
        return HAL_BUSY;
    }
    if (link->delimiter)
    {
        const uint8_t zero = 0;
        uint16_t sent = 0;
        ErrorCode err =
            hal_radio_send((RadioTransport)transport, link->generation, &zero, 1, &sent);
        if (sent != 1)
        {
            if (err == ERR_OK)
            {
                return HAL_BUSY;
            }
            else
            {
                return err;
            }
        }
        link->delimiter = 0;
    }
    if (!link->length)
    {
        uint8_t sealed[CODEC_MAX_PACKET];
        uint16_t n = 0;
        ErrorCode err = radio_security_seal_raw(security, raw, length, sealed, sizeof sealed, &n);
        if (err == ERR_OK)
        {
            err = message_codec_frame(sealed, n, link->output, sizeof link->output, &link->length);
        }
        crypto_wipe(sealed, sizeof sealed);
        if (err != ERR_OK)
        {
            return err;
        }
        link->ticket = ticket;
        link->epoch = epoch;
        link->rawLength = length;
        link->sent = 0;
        link->kind = 2;
    }
    uint16_t sent = 0;
    ErrorCode err = hal_radio_send((RadioTransport)transport,
                                   link->generation,
                                   link->output + link->sent,
                                   (uint16_t)(link->length - link->sent),
                                   &sent);
    if (sent > link->length - link->sent)
    {
        return HAL_IO;
    }
    link->sent += sent;
    if (link->sent == link->length)
    {
        *accepted = link->rawLength;
        crypto_wipe(link->output, sizeof link->output);
        link->length = link->sent = link->kind = 0;
        return ERR_OK;
    }
    if (link->sent)
    {
        *pin = 1;
    }
    else
    {
        link->length = link->kind = 0;
        crypto_wipe(link->output, sizeof link->output);
    }
    if (err == ERR_OK)
    {
        return HAL_BUSY;
    }
    else
    {
        return err;
    }
}

static uint8_t availableOwner(FlowChannel channel)
{
    uint8_t linked = 0;
    (void)flow_channel_linked(&linked);
    return !linked || flow_channel_active_channel() == channel;
}

static void handshake(unsigned transport, const uint8_t *raw, uint16_t length, sbb_Frame *frame)
{
    RadioLink *link = &radio->links[transport];
    if (link->length || !frame->request_id || frame->target_board || frame->security.size ||
        radio_protocol_handshake(&frame->body.radio_handshake) != ERR_OK ||
        message_codec_canonical(frame, raw, length) != ERR_OK)
    {
        return;
    }
    RadioChallenge challenge;
    uint8_t proof[32] = {0};
    ErrorCode err;
    uint8_t begin = frame->body.radio_handshake.stage == sbb_RadioHandshake_Stage_BEGIN;
    if (begin)
    {
        err = radio_pairing_begin(&radio->pair,
                                  (RadioTransport)transport,
                                  link->generation,
                                  frame->body.radio_handshake.client_nonce.bytes,
                                  &challenge);
    }
    else
    {
        err = radio_pairing_accept(&radio->pair,
                                   (RadioTransport)transport,
                                   link->generation,
                                   frame->body.radio_handshake.session,
                                   frame->body.radio_handshake.proof.bytes,
                                   proof);
        if (err == ERR_OK)
        {
            challenge = radio->pair.links[transport].challenge;
        }
    }
    if (err != ERR_OK)
    {
        crypto_wipe(&challenge, sizeof challenge);
        crypto_wipe(proof, sizeof proof);
        flow_radio_close(channelFor(transport));
        return;
    }
    sbb_Frame *out = flow_reply_acquire();
    out->request_id = frame->request_id;
    out->which_body = sbb_Frame_radio_handshake_tag;
    if (begin)
    {
        err = radio_protocol_challenge(&out->body.radio_handshake, &challenge);
    }
    else
    {
        err = radio_protocol_accept(&out->body.radio_handshake, &challenge, proof);
    }
    uint8_t bytes[CODEC_MAX_PACKET];
    uint16_t n = 0;
    if (err == ERR_OK)
    {
        err = message_codec_encode(out, bytes, sizeof bytes, &n);
    }
    flow_channel_frame_release();
    if (err == ERR_OK)
    {
        err = message_codec_frame(bytes, n, link->output, sizeof link->output, &link->length);
    }
    crypto_wipe(bytes, sizeof bytes);
    crypto_wipe(&challenge, sizeof challenge);
    crypto_wipe(proof, sizeof proof);
    if (err != ERR_OK)
    {
        flow_radio_close(channelFor(transport));
        return;
    }
    link->kind = 1;
    link->sent = 0;
    if (!begin)
    {
        link->deadline = hal_time_us() + 5000000;
    }
}

static void packet(unsigned transport, const uint8_t *wire, uint16_t length)
{
    RadioLink *link = &radio->links[transport];
    FlowChannel channel = channelFor(transport);
    if (!availableOwner(channel))
    {
        flow_radio_close(channel);
        return;
    }
    uint8_t raw[CODEC_MAX_PACKET];
    uint16_t n = 0;
    if (message_codec_unframe(wire, length, raw, sizeof raw, &n) != ERR_OK)
    {
        return;
    }
    sbb_Frame *frame = flow_receive_scratch();
    RadioSecurity *security =
        radio_pairing_session(&radio->pair, (RadioTransport)transport, link->generation);
    if (!security)
    {
        if (message_codec_decode(raw, n, frame) == ERR_OK &&
            frame->which_body == sbb_Frame_radio_handshake_tag)
        {
            handshake(transport, raw, n, frame);
        }
        return;
    }
    if (radio_security_open(security, raw, n, frame) != ERR_OK)
    {
        return;
    }
    if (link->retiring && frame->which_body != sbb_Frame_ping_tag &&
        !((frame->which_body == sbb_Frame_factory_reset_tag ||
           frame->which_body == sbb_Frame_firmware_end_tag) &&
          frame->request_id == link->retireId))
    {
        return;
    }
    memset(&frame->security, 0, sizeof frame->security);
    if (message_codec_encode(frame, raw, FLOW_RADIO_RAW_MAX, &n) != ERR_OK)
    {
        return;
    }
    (void)flow_channel_on_radio(channel, raw, n);
}

void flow_radio_round(void)
{
    if (!radio)
    {
        return;
    }
    RadioEvent event;

    for (unsigned work = 0; work < 16 && hal_radio_receive(&event) == ERR_OK; work++)
    {
        if (event.transport >= RADIO_TRANSPORT_COUNT)
        {
            continue;
        }
        unsigned transport = event.transport;
        RadioLink *link = &radio->links[transport];
        if (event.kind == RADIO_CONNECTED_EVENT)
        {
            RadioStatus status;
            if (!event.generation ||
                hal_radio_link_status((RadioTransport)transport, &status) != ERR_OK ||
                !status.connected || status.generation != event.generation)
            {
                continue;
            }
            forget(transport);
            link->generation = event.generation;
            link->deadline = hal_time_us() + 5000000;
            if (!availableOwner(channelFor(transport)))
            {
                flow_radio_close(channelFor(transport));
            }
        }
        else if (event.generation && event.generation == link->generation)
        {
            if (event.kind == RADIO_DISCONNECTED_EVENT)
            {
                forget(transport);
                continue;
            }
            if (event.kind != RADIO_DATA || event.length > sizeof event.data)
            {
                continue;
            }

            for (unsigned i = 0; i < event.length && link->generation == event.generation; i++)
            {
                uint8_t byte = event.data[i];
                if (!byte)
                {
                    if (!link->discard && link->input_len)
                    {
                        packet(transport, link->input, link->input_len);
                    }
                    link->discard = 0;
                    link->input_len = 0;
                }
                else if (!link->discard)
                {
                    if (link->input_len >= sizeof link->input - 1)
                    {
                        link->input_len = 0;
                        link->discard = 1;
                    }
                    else
                    {
                        link->input[link->input_len++] = byte;
                    }
                }
            }
        }
    }

    for (unsigned i = 0; i < RADIO_TRANSPORT_COUNT; i++)
    {
        RadioLink *link = &radio->links[i];
        if (!link->generation)
        {
            continue;
        }
        uint8_t linked = 0;
        (void)flow_channel_linked(&linked);
        if ((!linked || flow_channel_active_channel() != channelFor(i)) &&
            hal_time_us() >= link->deadline)
        {
            flow_radio_close(channelFor(i));
            continue;
        }
        if (link->retired)
        {
            if (flow_channel_tx_pending(link->epoch))
            {
                link->drainedAt = 0;
            }
            else if (!link->drainedAt)
            {
                link->drainedAt = hal_time_us();
            }
            else if (hal_time_us() - link->drainedAt >= 100000)
            {
                flow_radio_close(channelFor(i));
                continue;
            }
        }
        if (link->kind == 1 && link->length)
        {
            uint16_t sent = 0;
            ErrorCode err = hal_radio_send((RadioTransport)i,
                                           link->generation,
                                           link->output + link->sent,
                                           (uint16_t)(link->length - link->sent),
                                           &sent);
            if (sent > link->length - link->sent)
            {
                flow_radio_close(channelFor(i));
                continue;
            }
            link->sent += sent;
            if (link->sent == link->length)
            {
                crypto_wipe(link->output, sizeof link->output);
                link->length = link->sent = link->kind = 0;
            }
            else if (err != ERR_OK && err != HAL_BUSY)
            {
                flow_radio_close(channelFor(i));
            }
        }
    }
}

void flow_radio_control(FlowChannel channel, const sbb_Frame *frame)
{
    if (channel != CHANNEL_USB || flow_channel_active_channel() != CHANNEL_USB)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, HAL_FORBIDDEN, 0);
        return;
    }
    RadioConfig config;
    const sbb_RadioControl *w = &frame->body.radio_control;
    ErrorCode err = radio_protocol_control(w, &config);
    uint8_t code[16] = {0};
    if (err == ERR_OK)
    {
        switch (w->action)
        {
            case sbb_RadioControl_Action_STATUS:
                break;
            case sbb_RadioControl_Action_WIFI_START:
            case sbb_RadioControl_Action_BLE_START:
            {
                uint8_t wasOn = 0;
                (void)hal_radio_status(&wasOn);
                err = ensureState();
                if (err == ERR_OK)
                {
                    err = hal_radio_enable(1);
                }
                if (err == ERR_OK)
                {
                    const RadioConfig *selectedConfig;
                    if (w->action == sbb_RadioControl_Action_WIFI_START)
                    {
                        selectedConfig = &config;
                    }
                    else
                    {
                        selectedConfig = NULL;
                    }
                    RadioTransport selectedTransport;
                    if (w->action == sbb_RadioControl_Action_WIFI_START)
                    {
                        selectedTransport = RADIO_WIFI;
                    }
                    else
                    {
                        selectedTransport = RADIO_BLE;
                    }
                    err = hal_radio_connect(selectedTransport, selectedConfig);
                }
                if (err != ERR_OK && !wasOn)
                {
                    (void)hal_radio_enable(0);
                }
                break;
            }
            case sbb_RadioControl_Action_STOP:
                flow_radio_close_all();
                err = hal_radio_enable(0);
                break;
            case sbb_RadioControl_Action_PAIR:
                err = ensureState();
                if (err == ERR_OK)
                {
                    uint8_t probe;
                    err = hal_radio_random(&probe, 1);
                    probe = 0;
                }
                if (err == ERR_OK)
                {
                    flow_radio_close_all();
                    err = radio_pairing_generate(&radio->pair, code);
                    if (err == ERR_OK)
                    {
                        uint64_t uid = 0;
                        uint8_t psk[32];
                        (void)hal_unique_id(&uid);
                        radio_pairing_derive(code, uid, psk);
                        err = hal_radio_pairing_key(psk);
                        crypto_wipe(psk, sizeof psk);
                        if (err != ERR_OK)
                        {
                            (void)radio_pairing_revoke(&radio->pair);
                            crypto_wipe(code, sizeof code);
                        }
                    }
                }
                break;
            case sbb_RadioControl_Action_REVOKE:
                err = ensureState();
                if (err == ERR_OK)
                {
                    flow_radio_close_all();
                    err = radio_pairing_revoke(&radio->pair);
                    (void)hal_radio_pairing_key(NULL);
                }
                break;
            default:
                err = COM_INVALID_MESSAGE;
                break;
        }
    }
    crypto_wipe(&config, sizeof config);
    uint64_t board = 0;
    (void)hal_unique_id(&board);
    uint8_t on = 0;
    (void)hal_radio_status(&on);
    RadioStatus wifi = {0};
    RadioStatus ble = {0};
    (void)hal_radio_link_status(RADIO_WIFI, &wifi);
    (void)hal_radio_link_status(RADIO_BLE, &ble);
    uint8_t psk[32] = {0};
    ErrorCode stored;
    if (err == ERR_OK && w->action == sbb_RadioControl_Action_PAIR)
    {
        stored = ERR_OK; /* just verified by the service */
    }
    else
    {
        stored = hal_radio_secret_get(psk);
    }
    crypto_wipe(psk, sizeof psk);
    sbb_Frame *out = flow_reply_acquire();
    out->request_id = frame->request_id;
    out->which_body = sbb_Frame_radio_control_tag;
    sbb_RadioControl *response = &out->body.radio_control;
    response->action = w->action;
    response->error = err;
    response->board = board;
    response->enabled = on;
    response->wifi_state = (sbb_RadioControl_LinkState)wifi.state;
    response->ble_state = (sbb_RadioControl_LinkState)ble.state;
    response->paired = stored == ERR_OK && (!radio || !radio->pair.blocked);
    if (err == ERR_OK && w->action == sbb_RadioControl_Action_PAIR)
    {
        response->pairing_code.size = 16;
        memcpy(response->pairing_code.bytes, code, 16);
    }
    if (err == ERR_OK && w->action == sbb_RadioControl_Action_STATUS)
    {
        if (stored != ERR_OK && stored != HAL_UNKNOWN_ID)
        {
            response->error = stored;
        }
        if (radio && radio->pair.blocked)
        {
            response->error = HAL_IO;
        }
    }
    (void)flow_reply_send(CHANNEL_USB, PRIORITY_REPLY, 0);
    crypto_wipe(code, sizeof code);
}

void flow_channel_retire_radio(uint32_t epoch, uint32_t request_id)
{
    if (!radio || epoch != flow_channel_epoch() || !request_id)
    {
        return;
    }
    FlowChannel owner = flow_channel_active_channel();
    if (flow_channel_is_radio(owner))
    {
        flow_tx_retire(owner, request_id);
    }

    for (unsigned i = 0; i < RADIO_TRANSPORT_COUNT; i++)
    {
        if (channelFor(i) != owner)
        {
            flow_radio_close(channelFor(i));
        }
        else
        {
            RadioLink *link = &radio->links[i];
            link->retiring = 1;
            link->retireId = request_id;
            link->epoch = epoch;
            link->retired = 0;
            link->drainedAt = 0;
        }
    }
}

void flow_channel_retire_radio_finish(uint32_t epoch, uint32_t request_id)
{
    if (!radio || epoch != flow_channel_epoch())
    {
        return;
    }

    for (unsigned i = 0; i < RADIO_TRANSPORT_COUNT; i++)
    {
        RadioLink *link = &radio->links[i];
        if (link->retiring && link->epoch == epoch && link->retireId == request_id)
        {
            link->retired = 1;
        }
    }
}
