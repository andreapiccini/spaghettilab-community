/** Test-only fixed-key peer. Never linked into production. */
#include <stdio.h>
#include <string.h>
#include "radio_security.h"
#include "error_codes.h"
static sbb_Frame frame;

static int nibble(char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f')
    {
        return c - 'a' + 10;
    }
    return -1;
}

int main(void)
{
    RadioSecurity s;
    uint8_t key[32];
    uint8_t nonce[32];
    uint8_t raw[600];
    char line[1204];

    for (unsigned i = 0; i < 32; i++)
    {
        key[i] = (uint8_t)i;
        nonce[i] = (uint8_t)(i + 32);
    }
    if (radio_security_start(&s, key, 0x12345678, 17, nonce, 1) != ERR_OK)
    {
        return 1;
    }

    while (fgets(line, sizeof line, stdin))
    {
        size_t n = strcspn(line, "\r\n");
        int valid = n && !(n & 1) && n <= 1200;

        for (size_t i = 0; valid && i < n / 2; i++)
        {
            int a = nibble(line[2 * i]);
            int b = nibble(line[2 * i + 1]);
            if (a < 0 || b < 0)
            {
                valid = 0;
            }
            else
            {
                raw[i] = (uint8_t)((a << 4) | b);
            }
        }
        uint16_t len = 0;
        if (!valid || radio_security_open(&s, raw, (uint16_t)(n / 2), &frame) != ERR_OK)
        {
            puts("ERR");
            fflush(stdout);
            continue;
        }
        frame.security.size = 0;
        if (radioSecuritySeal(&s, &frame, raw, sizeof raw, &len) != ERR_OK)
        {
            puts("ERR");
            fflush(stdout);
            continue;
        }

        for (unsigned i = 0; i < len; i++)
        {
            printf("%02x", raw[i]);
        }
        putchar('\n');
        fflush(stdout);
    }
    radioSecurityClear(&s);
    return 0;
}
