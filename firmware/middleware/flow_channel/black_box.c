/** LOG-02: last-crash pages fit the existing 600 B packets and dedup cache. */
#include <string.h>
#include "flow_private.h"
#include "diagnostics.h"
#include "hal_platform_services.h"
#include "error_codes.h"

ErrorCode flow_black_box_init(void)
{
    return ERR_OK;
}

static LogRecord records[32];

static void put(uint8_t *p, uint32_t n, unsigned width)
{
    for (unsigned i = 0; i < width; ++i)
    {
        p[i] = (uint8_t)(n >> (8 * i));
    }
}

void flow_handle_black_box(FlowChannel channel, const sbb_Frame *request)
{
    const sbb_ReadBlackBox *r = &request->body.read_black_box;
    if (r->offset > 200 || r->count > 32 || (!r->count && r->offset))
    {
        (void)flow_channel_reply_result(channel, request->request_id, SYS_INVALID_VALUE, 0);
        return;
    }
    BlackBoxInfo info;
    uint16_t count = 0;
    ErrorCode err = diagnostics_read_black_box_page(0, NULL, 0, &count, &info);
    uint16_t offset = (uint16_t)r->offset;
    uint16_t limit;
    if (r->count)
    {
        limit = (uint16_t)r->count;
    }
    else
    {
        limit = 32;
    }
    /* CAN endpoints reserve return-path room for a possible radio gateway. */
    if (channel != CHANNEL_USB && limit > 30)
    {
        limit = 30;
    }
    if (err == ERR_OK && !r->count && info.total > limit)
    {
        offset = (uint16_t)(info.total - limit);
    }
    if (err == ERR_OK)
    {
        err = diagnostics_read_black_box_page(offset, records, limit, &count, &info);
    }
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(channel, request->request_id, err, 0);
        return;
    }
    sbb_Frame *response = flow_reply_acquire();
    response->request_id = request->request_id;
    response->which_body = sbb_Frame_black_box_tag;
    sbb_BlackBox *b = &response->body.black_box;
    b->records.size = count * 16;

    for (unsigned i = 0; i < count; ++i)
    {
        LogRecord *record = &records[i];
        uint8_t *p = b->records.bytes + i * 16;
        put(p, record->time_ms, 4);
        put(p + 4, record->message_id, 2);
        p[6] = record->source;
        p[7] = record->level_boot;
        put(p + 8, (uint32_t)record->arg0, 4);
        put(p + 12, (uint32_t)record->arg1, 4);
    }
    b->reset_reason = info.reason;
    b->boot_count = info.boot_count;
    b->total_records = info.total;
    b->offset = offset;
    b->next_offset = offset + count;
    b->cause = info.cause;
    b->detail = info.detail;
    b->isolation_confirmed = info.isolation_confirmed;
    b->cleanup_error = info.cleanup_error;
    b->generation = info.generation;
    (void)flow_reply_send(channel, PRIORITY_REPLY, 0);
}
