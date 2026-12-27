/** ReadRows exposes live row state and a cache of completed measurements.
 * Comm never performs ADC conversions or competes with a sampler. In Recovery
 * and whenever no measurement is fresh (100 ms), volts is NaN.
 * Merely reading status must not change a GPIO mux or interrupt a trace. */
#include <math.h>
#include <string.h>
#include "row_manager.h"
#include "flow_channel.h"
#include "error_codes.h"
_Static_assert(sizeof(sbb_RowsState) <= 512, "row status must remain bounded stack scratch");

static void read_rows(FlowChannel channel, const sbb_Frame *request)
{
    sbb_RowsState snapshot = {.rows_count = 16};

    for (unsigned row = 0; row < 16; row++)
    {
        RowStatus status;
        ErrorCode err = row_manager_row_state((RowId)row, &status);
        if (err != ERR_OK)
        {
            (void)flow_channel_reply_result(channel, request->request_id, err, 0);
            return;
        }
        float value = NAN;
        (void)row_manager_voltage((RowId)row, &value);
        snapshot.rows[row] = (sbb_RowInfo){.row = row,
                                           .mode = status.mode,
                                           .state = status.state,
                                           .net = status.net,
                                           .last_error = status.last_error,
                                           .volts = value};
    }
    (void)flow_channel_reply_rows(channel, request->request_id, &snapshot, flow_channel_epoch());
}

ErrorCode row_manager_flow_init(void)
{
    return flow_channel_register(sbb_Frame_read_rows_tag, read_rows);
}
