/** FW-01: asynchronous Flow reception, no dependency on app or scheduler. */
#include <stdatomic.h>
#include <string.h>
#include "firmware_update.h"
#include "firmware_writer.h"
#include "firmware_master.h"
#include "firmware_plan.h"
#include "firmware_target.h"
#include "can_bridge.h"
#include "flow_channel.h"
#include "internal_bus.h"
#include "led_manager.h"
#include "hal_system.h"
#include "hal_platform_services.h"
#include "health_supervisor.h"
#include "diagnostics.h"
#include "decisions.h"
#include "error_codes.h"
#include "system_tables.h"

enum
{
    FW_IDLE,
    FW_STOP,
    FW_ERASE,
    FW_RECEIVE,
    FW_CAN_RECEIVE,
    FW_VERIFY,
    FW_MASTER,
    FW_FINALIZE,
    FW_REBOOT,
    FW_RELEASE
};

static atomic_uint phase;
static atomic_uint startup_ready;
static atomic_uint startup_parts;
static uint8_t boot_notice;
static FirmwareWriter writer;
static FirmwareManifest image;
static FirmwarePlan upload_plan;
static uint64_t local_uid;
static uint64_t upload_target;
static uint32_t epoch;
static uint32_t begin_id;
static uint32_t end_id;
static uint32_t pending_id;
static ErrorCode pending_error;
static FlowChannel channel;
static uint64_t restart_at;
static uint64_t radio_drained_since;
static uint8_t committed;
static uint8_t release_done;
static uint8_t from_can;
static uint32_t finalize_token;
static uint64_t finalize_deadline;
#define FINALIZE_TIMEOUT_US UINT64_C(30000000)

static ErrorCode startFinalization(void)
{
    uint8_t record[FW_PROOF_RECORD_BYTES];
    ErrorCode err = firmware_proof_encode(&writer, record);
    if (err == ERR_OK)
    {
        err = hal_boot_finalize_start(
            writer.slot, 1, FW_PROOF_KEY, record, sizeof record, &finalize_token);
    }
    if (err == ERR_OK)
    {
        atomic_store(&phase, FW_FINALIZE);
    }
    return err;
}

static void replyLater(uint32_t id, ErrorCode error)
{
    pending_id = id;
    pending_error = error;
}

static void abortUpdate(ErrorCode error, uint32_t request_id)
{
    firmware_master_abort(error);
    if (from_can)
    {
        firmware_target_failed(error);
    }
    firmware_writer_cancel(&writer);
    if (request_id)
    {
        replyLater(request_id, error);
    }
    diagnostics_log(LOG_WARNING, LOG_SOURCE_FIRMWARE_UPDATE, error, 0, 0);
    release_done = 0;
    atomic_store(&phase, FW_RELEASE);
}

uint8_t firmware_update_active(void)
{
    return atomic_load(&phase) != FW_IDLE;
}

uint8_t firmware_update_waiting_stop(void)
{
    return atomic_load(&phase) == FW_STOP;
}

uint8_t firmware_update_releasing(void)
{
    return atomic_load(&phase) == FW_RELEASE;
}

void firmware_update_stopped(ErrorCode error)
{
    if (!firmware_update_waiting_stop())
    {
        return;
    }
    if (error != ERR_OK)
    {
        abortUpdate(error, begin_id);
        return;
    }
    atomic_store(&phase, FW_ERASE);
}

void firmware_update_released(void)
{
    if (firmware_update_releasing())
    {
        release_done = 1;
    }
}

static uint64_t destination(uint64_t board)
{
    if (!board || board == local_uid)
    {
        return local_uid;
    }
    else
    {
        return board;
    }
}

static ErrorCode preparePlan(FlowChannel source, const sbb_Frame *request, FirmwarePlan *plan)
{
    const sbb_FirmwareBegin *b = &request->body.firmware_begin;
    uint64_t target = destination(request->target_board);
    if (b->boards_count > FW_PLAN_TARGETS)
    {
        return SYS_INVALID_VALUE;
    }
    if (!flow_channel_is_gateway(source) && (b->boards_count || target != local_uid))
    {
        return COM_UNKNOWN_BOARD;
    }
    if (b->boards_count && target != local_uid)
    {
        return COM_INVALID_MESSAGE;
    }
    const uint64_t *selectedBoards;
    if (b->boards_count)
    {
        selectedBoards = b->boards;
    }
    else
    {
        selectedBoards = &target;
    }
    uint8_t selectedCount;
    if (b->boards_count)
    {
        selectedCount = (uint8_t)(b->boards_count);
    }
    else
    {
        selectedCount = (uint8_t)(1);
    }
    ErrorCode err = firmware_plan_init(plan, local_uid, selectedBoards, selectedCount);
    if (err != ERR_OK)
    {
        return err;
    }

    for (unsigned i = 0; i < plan->count; i++)
    {
        if (plan->boards[i] != local_uid)
        {
            CanManagementPeer peer;
            if (can_bridge_management_peer(plan->boards[i], &peer) != ERR_OK)
            {
                return COM_UNKNOWN_BOARD;
            }
        }
    }
    return ERR_OK;
}

static void begin(FlowChannel source, const sbb_Frame *request)
{
    const sbb_FirmwareBegin *b = &request->body.firmware_begin;
    ErrorCode err = ERR_OK;
    FirmwarePlan plan;
    if (firmware_update_active())
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else if (strcmp(b->hardware, FIRMWARE_HARDWARE))
    {
        err = FW_HARDWARE_MISMATCH;
    }
    else
    {
        err = preparePlan(source, request, &plan);
        if (err == ERR_OK)
        {
            err = firmware_writer_prepare(&writer, b->total_size, b->sha256);
        }
    }
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(source, request->request_id, err, 0);
        return;
    }
    from_can = 0;
    upload_plan = plan;
    upload_target = destination(request->target_board);
    memset(&image, 0, sizeof image);
    image.size = b->total_size;
    memcpy(image.sha256, b->sha256, 32);
    strcpy(image.hardware, b->hardware);
    strcpy(image.version, b->version);
    epoch = flow_channel_epoch();
    channel = source;
    begin_id = request->request_id;
    end_id = pending_id = 0;
    committed = release_done = 0;
    finalize_token = 0;
    finalize_deadline = 0;
    restart_at = radio_drained_since = 0;
    atomic_store(&phase, FW_STOP);
    uint32_t value = 1;
    err = internal_bus_publish(
        TOPIC_FIRMWARE_UPDATE_REQUEST, LOG_SOURCE_FIRMWARE_UPDATE, (const uint8_t *)&value, 4);
    if (err != ERR_OK)
    {
        abortUpdate(err, begin_id);
    }
}

ErrorCode firmware_update_begin_from_can(const FirmwareManifest *candidate)
{
    if (!candidate)
    {
        return HAL_INVALID_PARAM;
    }
    if (firmware_update_active())
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (strcmp(candidate->hardware, FIRMWARE_HARDWARE))
    {
        return FW_HARDWARE_MISMATCH;
    }
    ErrorCode err = firmware_writer_prepare(&writer, candidate->size, candidate->sha256);
    if (err != ERR_OK)
    {
        return err;
    }
    image = *candidate;
    from_can = 1;
    epoch = flow_channel_epoch();
    begin_id = end_id = pending_id = 0;
    committed = release_done = 0;
    finalize_token = 0;
    finalize_deadline = 0;
    restart_at = radio_drained_since = 0;
    atomic_store(&phase, FW_STOP);
    uint32_t value = 1;
    err = internal_bus_publish(
        TOPIC_FIRMWARE_UPDATE_REQUEST, LOG_SOURCE_FIRMWARE_UPDATE, (const uint8_t *)&value, 4);
    if (err != ERR_OK)
    {
        abortUpdate(err, 0);
    }
    return err;
}

/* Bind every chunk to the current uploader, session and destination. The
 * writer validates storage progress; receiving bytes alone never selects boot. */
static void chunk(FlowChannel source, const sbb_Frame *request)
{
    ErrorCode err;
    if (atomic_load(&phase) != FW_RECEIVE || source != channel || epoch != flow_channel_epoch() ||
        destination(request->target_board) != upload_target)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else
    {
        const sbb_FirmwareChunk *c = &request->body.firmware_chunk;
        err = firmware_writer_chunk(&writer, c->index, c->data.bytes, c->data.size);
        if (err == ERR_OK)
        {
            err = led_manager_show_mode(BOARD_MODE_UPDATING,
                                        (uint8_t)((uint64_t)writer.received * 100u / writer.size));
        }
        if (err != ERR_OK)
        {
            abortUpdate(err, 0);
        }
    }
    /* Success is acknowledged by COM-04; an error Result stops its index. */
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(source, request->request_id, err, 0);
    }
}

static void end(FlowChannel source, const sbb_Frame *request)
{
    if (atomic_load(&phase) != FW_RECEIVE || source != channel || epoch != flow_channel_epoch() ||
        destination(request->target_board) != upload_target)
    {
        (void)flow_channel_reply_result(source, request->request_id, PRG_STATE_NOT_ALLOWED, 0);
        return;
    }
    end_id = request->request_id;
    finalize_deadline = hal_time_us() + FINALIZE_TIMEOUT_US;
    atomic_store(&phase, FW_VERIFY);
}

void firmware_update_startup_ready(void)
{
    atomic_store(&startup_ready, 1);
}

void firmware_update_part_ready(PartId part)
{
    if ((unsigned)part < PART_COUNT)
    {
        atomic_fetch_or(&startup_parts, 1u << part);
    }
}

ErrorCode firmware_update_confirm(void)
{
    if (!atomic_load(&startup_ready))
    {
        return HAL_BUSY;
    }
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    ErrorCode err = hal_boot_info(&slot, &trial, &failed);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!trial)
    {
        return ERR_OK;
    }
    if (hal_time_us() > 30000000u || health_supervisor_is_stopping())
    {
        return FW_BOOT_FAILED;
    }
    if (atomic_load(&startup_parts) != ((1u << PART_COUNT) - 1u) || !health_supervisor_started())
    {
        return HAL_BUSY;
    }
    err = hal_boot_confirm();
    if (err != ERR_OK)
    {
        diagnostics_log(LOG_ERROR, LOG_SOURCE_FIRMWARE_UPDATE, FW_BOOT_FAILED, err, 0);
        return FW_BOOT_FAILED;
    }
    boot_notice = 1;
    err = hal_boot_guard_finish();
    if (err != ERR_OK)
    {
        diagnostics_log(LOG_WARNING, LOG_SOURCE_FIRMWARE_UPDATE, err, 0, 0);
    }
    return ERR_OK;
}

static void bootNoticeRound(void)
{
    if (!boot_notice)
    {
        return;
    }
    uint32_t session = flow_channel_epoch();
    uint8_t pendingNotice = 0;
    uint8_t deliveredNotice = 0;
    uint8_t linked = 0;
    if (flow_channel_boot_notice_state(session, &pendingNotice, &deliveredNotice) != ERR_OK)
    {
        return;
    }
    if (deliveredNotice)
    {
        boot_notice = 0;
        return;
    }
    if (flow_channel_linked(&linked) != ERR_OK || !linked || pendingNotice)
    {
        return;
    }
    ErrorCode selectedError;
    if (boot_notice == 2)
    {
        selectedError = FW_BOOT_FAILED;
    }
    else
    {
        selectedError = ERR_OK;
    }
    (void)flow_channel_boot_notice(selectedError, session);
}

ErrorCode firmware_update_init(void)
{
    atomic_store(&startup_ready, 0);
    atomic_store(&startup_parts, 0);
    boot_notice = 0;
    atomic_store(&phase, FW_IDLE);
    firmware_writer_cancel(&writer);
    finalize_token = 0;
    finalize_deadline = 0;
    epoch = begin_id = end_id = pending_id = 0;
    committed = release_done = from_can = 0;
    restart_at = radio_drained_since = 0;
    memset(&image, 0, sizeof image);
    memset(&upload_plan, 0, sizeof upload_plan);
    upload_target = 0;
    uint8_t slot;
    uint8_t trial;
    uint8_t failed;
    ErrorCode err = hal_boot_info(&slot, &trial, &failed);
    if (err == ERR_OK && failed)
    {
        boot_notice = 2;
    }
    if (err == ERR_OK)
    {
        err = hal_unique_id(&local_uid);
    }
    if (err == ERR_OK)
    {
        err = firmware_master_init();
    }
    if (err == ERR_OK)
    {
        err = firmware_target_init();
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_firmware_begin_tag, begin);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_firmware_chunk_tag, chunk);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_firmware_end_tag, end);
    }
    return err;
}

ErrorCode firmware_update_can_init(void)
{
    ErrorCode err = firmware_master_can_init();
    if (err == ERR_OK)
    {
        err = firmware_target_can_init();
    }
    return err;
}

ErrorCode firmware_update_round(void)
{
    bootNoticeRound();
    uint8_t healthy = atomic_load(&startup_ready) &&
                      atomic_load(&startup_parts) == ((1u << PART_COUNT) - 1u) &&
                      health_supervisor_started() && !health_supervisor_is_stopping();
    firmware_target_round(healthy);
    unsigned current = atomic_load(&phase);
    if (current == FW_IDLE)
    {
        return ERR_OK;
    }
    uint8_t linked = 0;
    ErrorCode err = flow_channel_linked(&linked);
    /* An admitted SDK job cannot be cancelled. Preserve its lease until a
     * terminal poll or controlled safety restart; never run generic abort. */
    if (current == FW_FINALIZE && health_supervisor_is_stopping())
    {
        return health_supervisor_force_restart(SYS_WATCHDOG, PART_COMM);
    }
    if (finalize_deadline && hal_time_us() >= finalize_deadline &&
        (current == FW_VERIFY || current == FW_MASTER || current == FW_FINALIZE))
    {
        if (current == FW_FINALIZE)
        {
            return health_supervisor_force_restart(HAL_TIMEOUT, PART_COMM);
        }
        abortUpdate(HAL_TIMEOUT, end_id);
        current = FW_RELEASE;
    }
    if (!committed && health_supervisor_is_stopping() && current != FW_RELEASE)
    {
        uint32_t selectedRequestId;
        if ((current == FW_VERIFY || current == FW_MASTER))
        {
            selectedRequestId = end_id;
        }
        else
        {
            if (current == FW_STOP || current == FW_ERASE)
            {
                selectedRequestId = begin_id;
            }
            else
            {
                selectedRequestId = 0;
            }
        }
        abortUpdate(SYS_WATCHDOG, selectedRequestId);
        current = FW_RELEASE;
    }
    if (!from_can && !committed && current != FW_FINALIZE &&
        (err != ERR_OK || !linked || epoch != flow_channel_epoch()))
    {
        pending_id = 0;
        if (current == FW_MASTER)
        {
            firmware_master_disconnect();
        }
        else
        {
            if (current != FW_RELEASE)
            {
                abortUpdate(FW_TRANSFER_INTERRUPTED, 0);
            }
            current = FW_RELEASE;
        }
    }
    if (current == FW_ERASE)
    {
        err = firmware_writer_erase(&writer);
        if (err == ERR_OK)
        {
            uint32_t selectedState;
            if (from_can)
            {
                selectedState = FW_CAN_RECEIVE;
            }
            else
            {
                selectedState = FW_RECEIVE;
            }
            atomic_store(&phase, selectedState);
            if (!from_can)
            {
                replyLater(begin_id, ERR_OK);
            }
        }
        else if (err != HAL_BUSY)
        {
            abortUpdate(err, begin_id);
        }
    }
    else if (current == FW_CAN_RECEIVE)
    {
        err = firmware_target_file_round(&writer);
        if (err == ERR_OK)
        {
            finalize_deadline = hal_time_us() + FINALIZE_TIMEOUT_US;
            atomic_store(&phase, FW_VERIFY);
        }
        else if (err != HAL_BUSY)
        {
            abortUpdate(err, 0);
        }
        if (err == ERR_OK || err == HAL_BUSY)
        {
            (void)led_manager_show_mode(BOARD_MODE_UPDATING,
                                        (uint8_t)((uint64_t)writer.received * 100u / writer.size));
        }
    }
    else if (current == FW_VERIFY)
    {
        err = firmware_writer_end(&writer);
        if (err == ERR_OK)
        {
            if (from_can)
            {
                err = startFinalization();
            }
            else
            {
                err = firmware_master_start(&image, &writer, upload_plan.boards, upload_plan.count);
                if (err == ERR_OK)
                {
                    atomic_store(&phase, FW_MASTER);
                    /* Remote transfer retains its existing 15min budget. A
                     * later local finalization receives its own 30s window. */
                    if (upload_plan.count > 1 || upload_plan.boards[0] != local_uid)
                    {
                        finalize_deadline = 0;
                    }
                }
            }
        }
        if (err != ERR_OK && err != HAL_BUSY)
        {
            abortUpdate(err, end_id);
        }
    }
    else if (current == FW_MASTER)
    {
        (void)firmware_master_round();
        uint8_t localReady = 0;
        err = firmware_master_result(&localReady);
        if (err == ERR_OK && localReady)
        {
            if (!finalize_deadline)
            {
                finalize_deadline = hal_time_us() + FINALIZE_TIMEOUT_US;
            }
            err = startFinalization();
        }
        else if (err == ERR_OK)
        {
            firmware_writer_cancel(&writer);
            replyLater(end_id, ERR_OK);
            release_done = 0;
            atomic_store(&phase, FW_RELEASE);
        }
        if (err != ERR_OK && err != HAL_BUSY)
        {
            abortUpdate(err, end_id);
        }
    }
    if (atomic_load(&phase) == FW_FINALIZE)
    {
        ErrorCode result = ERR_OK;
        err = hal_boot_finalize_poll(finalize_token, &result);
        if (err == ERR_OK)
        {
            finalize_token = 0;
            if (result != ERR_OK)
            {
                abortUpdate(result, end_id);
            }
            else
            {
                committed = 1;
                atomic_store(&phase, FW_REBOOT);
                if (from_can || epoch != flow_channel_epoch())
                {
                    restart_at = hal_time_us() + 100000;
                }
                else
                {
                    if (flow_channel_is_radio(channel))
                    {
                        flow_channel_retire_radio(epoch, end_id);
                    }
                    replyLater(end_id, ERR_OK);
                }
            }
        }
        else if (err != HAL_BUSY)
        {
            /* Lost ownership is indeterminate: do not free the update lease. */
            return health_supervisor_force_restart(err, PART_COMM);
        }
    }
    if (pending_id)
    {
        if (epoch != flow_channel_epoch())
        {
            pending_id = 0;
        }
        else
        {
            err = flow_channel_reply_result(channel, pending_id, pending_error, 0);
            if (err == ERR_OK)
            {
                pending_id = 0;
                if (committed && flow_channel_is_radio(channel))
                {
                    flow_channel_retire_radio_finish(epoch, end_id);
                }
                if (committed && !restart_at)
                {
                    restart_at = hal_time_us() + 100000;
                }
            }
        }
    }
    if (atomic_load(&phase) == FW_RELEASE && release_done && !pending_id)
    {
        atomic_store(&phase, FW_IDLE);
    }
    /* Admission is irrevocable; committed means SDK selection succeeded.
     * Disconnect cannot cancel an admitted job. Keep the existing reply delay. */
    if (atomic_load(&phase) == FW_REBOOT)
    {
        if (committed && !restart_at && epoch != flow_channel_epoch())
        {
            restart_at = hal_time_us() + 100000;
        }
        if (!from_can && flow_channel_is_radio(channel) && epoch == flow_channel_epoch())
        {
            if (flow_channel_tx_pending(epoch))
            {
                radio_drained_since = 0;
                return ERR_OK;
            }
            if (!radio_drained_since)
            {
                radio_drained_since = hal_time_us();
            }
            if (hal_time_us() - radio_drained_since < 100000)
            {
                return ERR_OK;
            }
        }
        if (restart_at && hal_time_us() >= restart_at &&
            (from_can || !flow_channel_tx_pending(epoch)))
        {
            return hal_restart();
        }
    }
    return ERR_OK;
}
