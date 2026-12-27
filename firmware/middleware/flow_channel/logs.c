/** LOG-03: bounded low-priority batches and record-accurate loss accounting. */
#include <string.h>
#include "flow_private.h"
#include "diagnostics.h"
#include "hal_platform_services.h"
#include "error_codes.h"

static struct
{
    uint32_t epoch;
    uint32_t cursor;
    uint32_t lost;
    uint64_t sentAt;
    uint8_t active;
} stream;

static LogRecord records[32];

static uint32_t add(uint32_t a, uint32_t b)
{
    if (UINT32_MAX - a < b)
    {
        return UINT32_MAX;
    }
    else
    {
        return a + b;
    }
}

static void put(uint8_t *p, uint32_t n, unsigned width)
{
    for (unsigned i = 0; i < width; ++i)
    {
        p[i] = (uint8_t)(n >> (8 * i));
    }
}

ErrorCode flow_logs_init(void)
{
    memset(&stream, 0, sizeof stream);
    return ERR_OK;
}

void flow_logs_round(uint8_t linked)
{
    if (!linked)
    {
        stream.active = 0;
        return;
    }
    uint32_t epoch = flow_channel_epoch();
    uint64_t now = hal_time_us();
    if (!stream.active || stream.epoch != epoch)
    {
        uint32_t next;
        if (diagnostics_window(&stream.cursor, &next, &stream.lost) != ERR_OK)
        {
            return;
        }
        stream.epoch = epoch;
        stream.sentAt = now;
        stream.active = 1;
    }
    uint16_t count;
    uint32_t next;
    uint32_t missed;
    if (diagnostics_read_detailed(stream.cursor, records, 32, &count, &next, &missed) != ERR_OK)
    {
        return;
    }
    uint8_t due = now - stream.sentAt >= 100000;
    if (count < 32 && !due)
    {
        return;
    }
    FlowLogTxState tx;
    if (flow_tx_log_state(&tx) != ERR_OK)
    {
        return;
    }
    uint32_t local = add(stream.lost, missed);
    uint32_t lost = add(local, tx.evicted);
    if (!count && (lost <= tx.deliveredLoss || (tx.pending && tx.pendingLoss >= lost)))
    {
        return;
    }
    sbb_Frame *frame = flow_reply_acquire();
    frame->which_body = sbb_Frame_log_tag;
    sbb_Log *log = &frame->body.log;
    log->records.size = count * 16;
    log->lost = lost;

    for (unsigned i = 0; i < count; ++i)
    {
        const LogRecord *r = &records[i];
        uint8_t *p = log->records.bytes + i * 16;
        put(p, r->time_ms, 4);
        put(p + 4, r->message_id, 2);
        p[6] = r->source;
        p[7] = r->level_boot;
        put(p + 8, (uint32_t)r->arg0, 4);
        put(p + 12, (uint32_t)r->arg1, 4);
    }
    ErrorCode err = flow_reply_send(CHANNEL_USB, PRIORITY_LOG, epoch);
    stream.sentAt = now;
    /* A refused low-priority batch is deliberately skipped; the next delivered
     * Log reports all its records. Later TX evictions are counted separately. */
    if (err == ERR_OK)
    {
        stream.lost = local;
    }
    else
    {
        stream.lost = add(local, count);
    }
    stream.cursor = next;
}
