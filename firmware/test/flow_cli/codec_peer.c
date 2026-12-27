/* Decode and re-encode Python-generated frames with the firmware codec. */
#include <stdio.h>
#include <string.h>
#include "crc32.h"
#include "pb_encode.h"
#include "message_codec.h"
static sbb_Frame message;

int main(int argc, char **argv)
{
    uint8_t topologyCrc = argc == 2 && !strcmp(argv[1], "--topology-crc");
    if (argc != 1 && !topologyCrc)
    {
        return 7;
    }
    uint8_t wire[600];
    uint8_t raw[600];
    uint8_t encoded[600];
    uint16_t size;
    uint16_t framed;
    size_t n = fread(wire, 1, sizeof wire, stdin);
    if (!n || wire[n - 1] != 0)
    {
        return 1;
    }
    if (message_codec_unframe(wire, (uint16_t)(n - 1), raw, sizeof raw, &size))
    {
        return 2;
    }
    if (message_codec_decode(raw, size, &message))
    {
        return 3;
    }
    uint32_t checksum = 0;
    if (topologyCrc && message.which_body == sbb_Frame_topology_transfer_tag &&
        message.body.topology_transfer.action == sbb_TopologyTransfer_Action_DATA)
    {
        pb_ostream_t stream = pb_ostream_from_buffer(raw, sizeof raw);
        if (!pb_encode(&stream, sbb_TopologyTransfer_fields, &message.body.topology_transfer))
        {
            return 8;
        }
        uint8_t prefix[2] = {
            (uint8_t)stream.bytes_written,
            (uint8_t)(stream.bytes_written >> 8),
        };
        checksum = crc32_update(0, prefix, 2);
        checksum = crc32_update(checksum, raw, (uint32_t)stream.bytes_written);
    }
    if (message_codec_encode(&message, raw, sizeof raw, &size))
    {
        return 4;
    }
    if (message_codec_frame(raw, size, encoded, sizeof encoded, &framed))
    {
        return 5;
    }
    if (topologyCrc)
    {
        uint8_t prefix[4];

        for (unsigned i = 0; i < 4; i++)
        {
            prefix[i] = (uint8_t)(checksum >> (8 * i));
        }
        if (fwrite(prefix, 1, 4, stdout) != 4)
        {
            return 9;
        }
    }
    if (fwrite(encoded, 1, framed, stdout) == framed)
    {
        return 0;
    }
    else
    {
        return 6;
    }
}
