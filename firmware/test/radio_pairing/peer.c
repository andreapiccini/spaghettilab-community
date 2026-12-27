/** Test-only trusted USB pipe plus radio handshake peer; no production API. */
#include <stdio.h>
#include <string.h>
#include "radio_pairing.h"
#include "radio_protocol.h"
#include "sim_control.h"
#include "error_codes.h"
static RadioPairing pair;
static sbb_Frame frame;
static uint32_t generation;

static int nibble(char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    else
    {
        if (c >= 'a' && c <= 'f')
        {
            return c - 'a' + 10;
        }
        else
        {
            return -1;
        }
    }
}

static int unhex(const char *text, uint8_t *out, unsigned max)
{
    unsigned n = 0;
    size_t len = strcspn(text, "\r\n");
    if (len & 1)
    {
        return -1;
    }

    for (size_t i = 0; i < len; i += 2)
    {
        int a = nibble(text[i]);
        int b = nibble(text[i + 1]);
        if (a < 0 || b < 0 || n == max)
        {
            return -1;
        }
        out[n++] = (uint8_t)((a << 4) | b);
    }
    return (int)n;
}

static void hex(const uint8_t *bytes, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
    {
        printf("%02x", bytes[i]);
    }
}

int main(void)
{
    simReset();
    radio_pairing_init(&pair);
    if (simSetUniqueId(0x12345678) != ERR_OK)
    {
        return 1;
    }
    RadioConfig cfg = {.port = 3333};
    strcpy(cfg.ssid, "pairing-test");
    strcpy(cfg.password, "temporary-test-code");
    if (hal_radio_enable(1) != ERR_OK || hal_radio_connect(RADIO_WIFI, &cfg) != ERR_OK ||
        simRadioPeer(RADIO_WIFI, 1, &generation) != ERR_OK)
    {
        return 2;
    }
    uint8_t code[16];
    if (radio_pairing_generate(&pair, code) != ERR_OK)
    {
        return 3;
    }
    printf("CODE ");
    hex(code, 16);
    putchar('\n');
    fflush(stdout);
    char line[1400];
    uint8_t raw[600];

    while (fgets(line, sizeof line, stdin))
    {
        if (!strncmp(line, "WIRE ", 5))
        {
            int n = unhex(line + 5, raw, sizeof raw);
            uint16_t size = 0;
            if (n < 0 || message_codec_decode(raw, (uint16_t)n, &frame) != ERR_OK ||
                message_codec_canonical(&frame, raw, (uint16_t)n) != ERR_OK || !frame.request_id ||
                frame.target_board || frame.security.size ||
                frame.which_body != sbb_Frame_radio_handshake_tag ||
                radio_protocol_handshake(&frame.body.radio_handshake) != ERR_OK)
            {
                puts("ERR");
            }
            else
            {
                uint32_t id = frame.request_id;
                RadioChallenge c;
                uint8_t proof[32];
                ErrorCode err;
                if (frame.body.radio_handshake.stage == sbb_RadioHandshake_Stage_BEGIN)
                {
                    err = radio_pairing_begin(&pair,
                                              RADIO_WIFI,
                                              generation,
                                              frame.body.radio_handshake.client_nonce.bytes,
                                              &c);
                    if (err == ERR_OK)
                    {
                        memset(&frame, 0, sizeof frame);
                        frame.request_id = id;
                        frame.which_body = sbb_Frame_radio_handshake_tag;
                        err = radio_protocol_challenge(&frame.body.radio_handshake, &c);
                    }
                }
                else
                {
                    c = pair.links[RADIO_WIFI].challenge;
                    err = radio_pairing_accept(&pair,
                                               RADIO_WIFI,
                                               generation,
                                               frame.body.radio_handshake.session,
                                               frame.body.radio_handshake.proof.bytes,
                                               proof);
                    if (err == ERR_OK)
                    {
                        memset(&frame, 0, sizeof frame);
                        frame.request_id = id;
                        frame.which_body = sbb_Frame_radio_handshake_tag;
                        err = radio_protocol_accept(&frame.body.radio_handshake, &c, proof);
                    }
                }
                if (err == ERR_OK)
                {
                    err = message_codec_encode(&frame, raw, sizeof raw, &size);
                }
                if (err != ERR_OK)
                {
                    puts("ERR");
                }
                else
                {
                    printf("WIRE ");
                    hex(raw, size);
                    putchar('\n');
                }
            }
        }
        else if (!strncmp(line, "BEGIN ", 6))
        {
            RadioChallenge c;
            int n = unhex(line + 6, raw, 32);
            if (n != 32 || radio_pairing_begin(&pair, RADIO_WIFI, generation, raw, &c) != ERR_OK)
            {
                puts("ERR");
            }
            else
            {
                printf("CHALLENGE %016llx %016llx %u ",
                       (unsigned long long)c.uid,
                       (unsigned long long)c.session,
                       c.transport);
                hex(c.client_nonce, 32);
                putchar(' ');
                hex(c.nonce, 32);
                putchar(' ');
                hex(c.proof, 32);
                putchar('\n');
            }
        }
        else if (!strncmp(line, "AUTH ", 5))
        {
            unsigned long long sid;
            char proof[65];
            uint8_t reply[32];
            if (sscanf(line + 5, "%16llx %64s", &sid, proof) != 2 || unhex(proof, raw, 32) != 32 ||
                radio_pairing_accept(&pair, RADIO_WIFI, generation, (uint64_t)sid, raw, reply) !=
                    ERR_OK)
            {
                puts("ERR");
            }
            else
            {
                printf("ACCEPT ");
                hex(reply, 32);
                putchar('\n');
            }
        }
        else if (!strncmp(line, "FRAME ", 6))
        {
            int n = unhex(line + 6, raw, sizeof raw);
            RadioSecurity *s = radio_pairing_session(&pair, RADIO_WIFI, generation);
            uint16_t size = 0;
            if (n < 0 || !s || radio_security_open(s, raw, (uint16_t)n, &frame) != ERR_OK)
            {
                puts("ERR");
            }
            else
            {
                frame.security.size = 0;
                uint8_t unsignedRaw[600];
                uint16_t unsignedLen = 0;
                ErrorCode err =
                    message_codec_encode(&frame, unsignedRaw, sizeof unsignedRaw, &unsignedLen);
                if (err == ERR_OK)
                {
                    err = radio_security_seal_raw(
                        s, unsignedRaw, unsignedLen, raw, sizeof raw, &size);
                }
                if (err != ERR_OK)
                {
                    puts("ERR");
                }
                else
                {
                    printf("FRAME ");
                    hex(raw, size);
                    putchar('\n');
                }
            }
        }
        else if (!strncmp(line, "DISCONNECT", 10))
        {
            uint32_t old = generation;
            if (simRadioPeer(RADIO_WIFI, 0, &old) != ERR_OK)
            {
                return 4;
            }
            radio_pairing_disconnect(&pair, RADIO_WIFI, old);
            if (simRadioPeer(RADIO_WIFI, 1, &generation) != ERR_OK)
            {
                return 5;
            }
            puts("DONE");
        }
        else if (!strncmp(line, "REVOKE", 6))
        {
            const char *selectedText;
            if (radio_pairing_revoke(&pair) == ERR_OK)
            {
                selectedText = "DONE";
            }
            else
            {
                selectedText = "ERR";
            }
            puts(selectedText);
        }
        else
        {
            puts("ERR");
        }
        fflush(stdout);
    }
    radio_pairing_init(&pair);
    simReset();
    return 0;
}
