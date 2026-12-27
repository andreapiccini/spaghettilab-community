#include <string.h>
#include "radio_protocol.h"
#include "error_codes.h"

static unsigned bounded(const char *text, unsigned max)
{
    unsigned n = 0;

    while (n < max && text[n])
    {
        n++;
    }
    return n;
}

ErrorCode radio_protocol_control(const sbb_RadioControl *w, RadioConfig *config)
{
    if (config)
    {
        memset(config, 0, sizeof *config);
    }
    if (!w || !config || (unsigned)w->action > sbb_RadioControl_Action_REVOKE || w->enabled ||
        w->wifi_state || w->ble_state || w->paired || w->pairing_code.size || w->board || w->error)
    {
        return COM_INVALID_MESSAGE;
    }
    if (w->action != sbb_RadioControl_Action_WIFI_START)
    {
        if (w->station || w->ssid[0] || w->password[0] || w->port)
        {
            return COM_INVALID_MESSAGE;
        }
        else
        {
            return ERR_OK;
        }
    }
    unsigned ssid = bounded(w->ssid, sizeof w->ssid);
    unsigned pass = bounded(w->password, sizeof w->password);
    if (!ssid || ssid >= sizeof w->ssid || pass < 8 || pass >= 64 || !w->port || w->port > 65535)
    {
        return COM_INVALID_MESSAGE;
    }
    config->wifi_station = w->station;
    config->port = (uint16_t)w->port;
    memcpy(config->ssid, w->ssid, ssid + 1);
    memcpy(config->password, w->password, pass + 1);
    return ERR_OK;
}

ErrorCode radio_protocol_handshake(const sbb_RadioHandshake *w)
{
    if (!w || w->board || w->transport || w->nonce.size)
    {
        return COM_INVALID_MESSAGE;
    }
    if (w->stage == sbb_RadioHandshake_Stage_BEGIN)
    {
        if (w->client_nonce.size == 32 && !w->proof.size && !w->session)
        {
            return ERR_OK;
        }
        else
        {
            return COM_INVALID_MESSAGE;
        }
    }
    if (w->stage == sbb_RadioHandshake_Stage_AUTH)
    {
        if (!w->client_nonce.size && w->proof.size == 32 && w->session)
        {
            return ERR_OK;
        }
        else
        {
            return COM_INVALID_MESSAGE;
        }
    }
    return COM_INVALID_MESSAGE;
}

ErrorCode radio_protocol_challenge(sbb_RadioHandshake *w, const RadioChallenge *c)
{
    if (!w)
    {
        return COM_INVALID_MESSAGE;
    }
    memset(w, 0, sizeof *w);
    if (!c || !c->uid || !c->session || c->transport >= RADIO_TRANSPORT_COUNT)
    {
        return COM_INVALID_MESSAGE;
    }
    w->stage = sbb_RadioHandshake_Stage_CHALLENGE;
    w->board = c->uid;
    w->session = c->session;
    w->transport = c->transport;
    w->client_nonce.size = w->nonce.size = w->proof.size = 32;
    memcpy(w->client_nonce.bytes, c->client_nonce, 32);
    memcpy(w->nonce.bytes, c->nonce, 32);
    memcpy(w->proof.bytes, c->proof, 32);
    return ERR_OK;
}

ErrorCode radio_protocol_accept(sbb_RadioHandshake *w, const RadioChallenge *c,
                                const uint8_t proof[32])
{
    if (!w)
    {
        return COM_INVALID_MESSAGE;
    }
    memset(w, 0, sizeof *w);
    if (!c || !proof || !c->uid || !c->session || c->transport >= RADIO_TRANSPORT_COUNT)
    {
        return COM_INVALID_MESSAGE;
    }
    w->stage = sbb_RadioHandshake_Stage_ACCEPT;
    w->board = c->uid;
    w->session = c->session;
    w->transport = c->transport;
    w->proof.size = 32;
    memcpy(w->proof.bytes, proof, 32);
    return ERR_OK;
}
