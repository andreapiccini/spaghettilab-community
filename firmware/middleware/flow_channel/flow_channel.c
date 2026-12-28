/** Byte receiver, dispatch, chunk sequencing and link lifecycle. COM-02..05. */
#include <stddef.h>
#include <string.h>
#include <stdatomic.h>
#include "flow_private.h"
#include "radio_flow.h"
#include "message_codec.h"
#include "crc32.h"
#include "decisions.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "hal_rows.h"
#include "isa.h"
#include "system_tables.h"
#ifndef FW_VERSION
#define FW_VERSION "0.0.0"
#endif
static FlowHandler handlers[CODEC_BODY_COUNT];
static const FlowLoaderPolicy *loaderPolicy;
static FlowRequestGuard request_guard;
static TunnelSend tunnel_send;
static TunnelTransmit tunnel_transmit;
/* USB0, virtual CAN1..125;126/127 are Flow radio owners, not CAN node caps. */
static atomic_uint_fast8_t controller;
static LinkHook hooks[4];
static uint8_t hook_count;
static uint8_t discarding;
static atomic_uchar linked;
/* One published owner/link snapshot prevents a CAN endpoint's linked bit from
 * being paired with a different physical owner during a Comm transition. */
static atomic_uint_fast16_t owner_state;

static void publishOwner(void)
{
    atomic_store(&owner_state,
                 ((uint16_t)atomic_load(&linked) << 8) | (uint16_t)atomic_load(&controller));
}

static uint8_t input[CODEC_MAX_PACKET];
static uint16_t input_len;
static uint64_t unique_id;
static uint8_t bootIdentity[16];
static uint8_t bootIdentityKnown;
static uint64_t last_rx;
static uint64_t last_link_publish;
static uint32_t expected[2];
static uint32_t last_usb_hello;
static uint32_t last_radio_hello[2];
static uint8_t uploading[2];
#if defined(SBB_EXPERIMENT_FLOW_FRAMES_PSRAM) && SBB_EXPERIMENT_FLOW_FRAMES_PSRAM
/* DEC-FLOW-FRAMES-PSRAM-20261223: Comm owns request; reply retains its
 * existing lock. Neither object is a DMA/ISR buffer. Startup-only lifetime. */
static void *frames_storage;
#define request (((sbb_Frame *)frames_storage)[0])
#define reply (((sbb_Frame *)frames_storage)[1])
#else
static sbb_Frame request;
static sbb_Frame reply;
#endif
static uint8_t frames_ready;
static HalLock *reply_lock;
static ErrorCode flowReplyUsbError(uint32_t id, ErrorCode code);

/* COM-05: runs only in comm, callbacks outside every transport lock. */
static void set_link(uint8_t value)
{
    if (linked == value)
    {
        return;
    }
    linked = value;
    publishOwner();
    if (!value)
    {
        input_len = discarding = 0;
        memset(uploading, 0, sizeof uploading);
        flow_tx_clear();
        flow_bridge_clear();
    }
    uint32_t state = value;
    (void)internal_bus_publish(TOPIC_FLOW_LINK, LOG_SOURCE_FLOW_CHANNEL, (uint8_t *)&state, 4);
    last_link_publish = hal_time_us();
    uint16_t selectedMessageId;
    if (value)
    {
        selectedMessageId = 0xF006;
    }
    else
    {
        selectedMessageId = 0xF007;
    }
    diagnostics_log(LOG_INFO, LOG_SOURCE_FLOW_CHANNEL, selectedMessageId, 0, 0);

    for (unsigned i = 0; i < hook_count; i++)
    {
        hooks[i](value);
    }
}

static void resetSession(void)
{
    if (linked)
    {
        set_link(0);
    }
    else
    {
        input_len = discarding = 0;
        memset(uploading, 0, sizeof uploading);
        flow_tx_clear();
        flow_bridge_clear();
    }
}

static void selectController(uint8_t node)
{
    if (atomic_load(&controller) != node)
    {
        resetSession();
        atomic_store(&controller, node);
        publishOwner();
    }
}

FlowChannel flow_channel_active_channel(void)
{
    uint8_t owner = (uint8_t)atomic_load(&controller);
    if (owner == 126)
    {
        return CHANNEL_WIFI;
    }
    else
    {
        if (owner == 127)
        {
            return CHANNEL_BLE;
        }
        else
        {
            if (owner)
            {
                return CHANNEL_CAN_TUNNEL;
            }
            else
            {
                return CHANNEL_USB;
            }
        }
    }
}

uint8_t flow_channel_gateway_linked(void)
{
    uint16_t state = (uint16_t)atomic_load(&owner_state);
    uint8_t owner = (uint8_t)state;
    return (state & 256u) && (owner == 0 || owner == 126 || owner == 127);
}

uint8_t flow_channel_tunnel_node(void)
{
    uint8_t owner = (uint8_t)atomic_load(&controller);
    if (owner <= 125)
    {
        return owner;
    }
    else
    {
        return 0;
    }
}

uint64_t flow_local_id(void)
{
    return unique_id;
}

uint8_t flow_channel_boot_identity(uint8_t out[16])
{
    if (!out)
    {
        return 0;
    }
    memset(out, 0, 16);
    if (bootIdentityKnown)
    {
        memcpy(out, bootIdentity, 16);
    }
    return bootIdentityKnown;
}

ErrorCode flow_channel_set_tunnel(TunnelSend send)
{
    if (!send)
    {
        return COM_INVALID_MESSAGE;
    }
    tunnel_send = send;
    return ERR_OK;
}

void flow_channel_set_tunnel_transmit(TunnelTransmit transmit)
{
    tunnel_transmit = transmit;
}

ErrorCode flow_tunnel_transmit(uint8_t node, const uint8_t *raw, uint16_t len, uint64_t ticket,
                               uint32_t epoch)
{
    if (tunnel_transmit)
    {
        return tunnel_transmit(node, raw, len, ticket, epoch);
    }
    else
    {
        return COM_UNKNOWN_BOARD;
    }
}

/* CAN-04 memory budget: Comm log/black-box producers share the same bounded
 * reply scratch as small responses instead of allocating two full Frames. */
sbb_Frame *flow_reply_acquire(void)
{
    hal_lock(reply_lock);
    memset(&reply, 0, sizeof reply);
    return &reply;
}

ErrorCode flow_reply_send(FlowChannel channel, FlowPriority priority, uint32_t epoch)
{
    ErrorCode err;
    if (epoch)
    {
        err = flow_channel_send_session(channel, &reply, priority, epoch, 0);
    }
    else
    {
        err = flow_channel_send(channel, &reply, priority);
    }
    hal_unlock(reply_lock);
    return err;
}

sbb_Frame *flow_channel_frame_acquire(void)
{
    if (frames_ready && reply_lock)
    {
        return flow_reply_acquire();
    }
    else
    {
        return NULL;
    }
}

void flow_channel_frame_release(void)
{
    if (reply_lock)
    {
        hal_unlock(reply_lock);
    }
}

ErrorCode flow_channel_send_acquired(FlowChannel channel, FlowPriority priority, uint32_t epoch,
                                     uint8_t retain)
{
    ErrorCode err;
    if (epoch)
    {
        err = flow_channel_send_session(channel, &reply, priority, epoch, retain);
    }
    else
    {
        if (retain)
        {
            err = COM_INVALID_MESSAGE;
        }
        else
        {
            err = flow_channel_send(channel, &reply, priority);
        }
    }
    hal_unlock(reply_lock);
    return err;
}

ErrorCode flow_channel_reply_rows(FlowChannel channel, uint32_t id, const sbb_RowsState *rows,
                                  uint32_t epoch)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    if (!rows || rows->rows_count > 16 || !id || !epoch)
    {
        return COM_INVALID_MESSAGE;
    }
    sbb_Frame *out = flow_reply_acquire();
    out->request_id = id;
    out->which_body = sbb_Frame_rows_state_tag;
    out->body.rows_state = *rows;
    return flow_reply_send(channel, PRIORITY_REPLY, epoch);
}

/* COM-02: small replies share static Frame storage behind a separate lock.
 * send obtains only the TX lock, so the lock order never reverses. */
ErrorCode flow_channel_reply_result(FlowChannel channel, uint32_t id, ErrorCode code,
                                    uint32_t position)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    (void)hal_lock(reply_lock);
    memset(&reply, 0, sizeof reply);
    reply.request_id = id;
    reply.which_body = sbb_Frame_result_tag;
    reply.body.result.ok = code == ERR_OK;
    reply.body.result.error = code;
    reply.body.result.position = position;
    ErrorCode err = flow_channel_send(channel, &reply, PRIORITY_REPLY);
    (void)hal_unlock(reply_lock);
    return err;
}

/* COM-02. */
ErrorCode flow_reply_error(FlowChannel channel, uint32_t id, ErrorCode code)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    (void)hal_lock(reply_lock);
    memset(&reply, 0, sizeof reply);
    reply.request_id = id;
    reply.which_body = sbb_Frame_error_tag;
    reply.body.error.code = code;
    ErrorCode err = flow_channel_send(channel, &reply, PRIORITY_REPLY);
    (void)hal_unlock(reply_lock);
    return err;
}

/* COM-04. */
void flow_channel_set_loader_policy(const FlowLoaderPolicy *policy)
{
    loaderPolicy = policy;
}

static ErrorCode loaderAck(FlowChannel channel, uint32_t id, uint32_t next)
{
    sbb_Ack receipt = sbb_Ack_init_zero;
    receipt.next_index = next;
    if (loaderPolicy && loaderPolicy->ack)
    {
        loaderPolicy->ack(&receipt);
    }
    sbb_Frame *frame = flow_reply_acquire();
    frame->request_id = id;
    frame->which_body = sbb_Frame_ack_tag;
    frame->body.ack = receipt;
    return flow_reply_send(channel, PRIORITY_REPLY, 0);
}

static void loaderDenied(FlowChannel channel, uint32_t id, ErrorCode error)
{
    sbb_Result receipt = sbb_Result_init_zero;
    receipt.error = error;
    if (loaderPolicy && loaderPolicy->result)
    {
        loaderPolicy->result(&receipt);
    }
    sbb_Frame *frame = flow_reply_acquire();
    frame->request_id = id;
    frame->which_body = sbb_Frame_result_tag;
    frame->body.result = receipt;
    /* Do not replay or overwrite a historical successful receipt. */
    (void)flow_tx_unremembered(channel, frame);
    flow_channel_frame_release();
}

ErrorCode flow_reply_ack(FlowChannel channel, uint32_t id, uint32_t next)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    (void)hal_lock(reply_lock);
    memset(&reply, 0, sizeof reply);
    reply.request_id = id;
    reply.which_body = sbb_Frame_ack_tag;
    reply.body.ack.next_index = next;
    ErrorCode err = flow_channel_send(channel, &reply, PRIORITY_REPLY);
    (void)hal_unlock(reply_lock);
    return err;
}

/* COM-02/05: protocol version 1 (D90). */
static void hello(FlowChannel channel, const sbb_Frame *frame)
{
    if (frame->body.hello.protocol_version != 1)
    {
        set_link(0);
        (void)flow_reply_error(channel, frame->request_id, COM_INVALID_MESSAGE);
        return;
    }
    (void)hal_lock(reply_lock);
    memset(&reply, 0, sizeof reply);
    reply.request_id = frame->request_id;
    reply.which_body = sbb_Frame_info_tag;
    sbb_Info *info = &reply.body.info;
    info->unique_id = unique_id;
    strcpy(info->hardware, FIRMWARE_HARDWARE);
    strncpy(info->firmware_version, FW_VERSION, sizeof info->firmware_version - 1);
    info->isa_major = ISA_MAJOR;
    info->isa_minor = ISA_MINOR;
    info->api_level = ISA_API_LEVEL;
    info->max_package_bytes = D82_PACKAGE_SLOT_BYTES;
    info->max_protothreads = 32;
    info->max_topics = 192;
    info->protocol_version = 1;
    info->program_identity_version = 1;
    if (loaderPolicy)
    {
        info->loader_safety_version = 1;
#if defined(SBB_LOADER_SAFETY_BENCH) && SBB_LOADER_SAFETY_BENCH
        info->loader_safety_test_control = true;
#endif
    }
    if (bootIdentityKnown)
    {
        info->boot_id.size = 16;
        memcpy(info->boot_id.bytes, bootIdentity, 16);
    }
    MatrixPresence matrix;
    ErrorCode capability = hal_matrix_presence(&matrix);
    info->optional_hardware_known = capability == ERR_OK && matrix != MATRIX_UNKNOWN;
    info->matrix_available = capability == ERR_OK && matrix == MATRIX_PRESENT;
    info->buffered_reference_available = info->matrix_available;
    ErrorCode err = flow_channel_send(channel, &reply, PRIORITY_REPLY);
    (void)hal_unlock(reply_lock);
    if (err == ERR_OK)
    {
        if (channel == CHANNEL_USB)
        {
            last_usb_hello = frame->request_id;
        }
        else if (flow_channel_is_radio(channel))
        {
            last_radio_hello[channel - CHANNEL_WIFI] = frame->request_id;
        }
        set_link(1);
    }
}

/* COM-05. */
static void ping(FlowChannel channel, const sbb_Frame *frame)
{
    (void)hal_lock(reply_lock);
    memset(&reply, 0, sizeof reply);
    reply.request_id = frame->request_id;
    reply.which_body = sbb_Frame_pong_tag;
    reply.body.pong.time_us = hal_time_us();
    (void)flow_channel_send(channel, &reply, PRIORITY_REPLY);
    (void)hal_unlock(reply_lock);
}

/* COM-02/04: raw frame fully decoded before any handler sees it. */
static void dispatch(FlowChannel channel, const uint8_t *raw, uint16_t len)
{
    const uint32_t id = request.request_id;
    if (!id || request.security.size)
    {
        (void)flow_reply_error(channel, id, COM_INVALID_MESSAGE);
        return;
    }
    if (!linked && request.which_body != sbb_Frame_hello_tag)
    {
        (void)flow_reply_error(channel, id, COM_INVALID_MESSAGE);
        return;
    }
    if (request.which_body == sbb_Frame_radio_handshake_tag ||
        (request.which_body == sbb_Frame_radio_control_tag &&
         (channel != CHANNEL_USB || (request.target_board && request.target_board != unique_id))))
    {
        (void)flow_reply_error(channel, id, HAL_FORBIDDEN);
        return;
    }
    if (request.which_body == sbb_Frame_radio_control_tag &&
        message_codec_canonical(&request, raw, len) != ERR_OK)
    {
        (void)flow_reply_error(channel, id, COM_INTEGRITY);
        return;
    }
    last_rx = hal_time_us();
    /* FW-03 firmware bytes are staged by the physical USB gateway, not
     * tunneled to the selected destination. The handler retains that UID. */
    uint8_t firmwareStage =
        flow_channel_is_gateway(channel) && (request.which_body == sbb_Frame_firmware_begin_tag ||
                                             request.which_body == sbb_Frame_firmware_chunk_tag ||
                                             request.which_body == sbb_Frame_firmware_end_tag);
    if (request.target_board && request.target_board != unique_id && !firmwareStage)
    {
        if (!flow_channel_is_gateway(channel))
        {
            (void)flow_reply_error(channel, id, COM_UNKNOWN_BOARD);
            return;
        }
        uint64_t board = request.target_board;
        ErrorCode reserved = flow_tx_begin_target(channel, id, board);
        if (reserved == BUS_ALREADY_DECLARED)
        {
            return;
        }
        if (reserved != ERR_OK)
        {
            if (channel == CHANNEL_USB)
            {
                (void)flowReplyUsbError(id, reserved);
            }
            else
            {
                (void)flow_reply_error(channel, id, reserved);
            }
            return;
        }
        ErrorCode err;
        if (tunnel_send)
        {
            err = tunnel_send(board, raw, len);
        }
        else
        {
            err = COM_UNKNOWN_BOARD;
        }
        if (err != ERR_OK)
        {
            (void)flow_channel_tunnel_failed(board, id, flow_channel_epoch(), err);
        }
        return;
    }
    /* Both zero and our UID denote the same local endpoint. */
    if (!firmwareStage)
    {
        request.target_board = 0;
    }
    if (loaderPolicy && loaderPolicy->check &&
        (request.which_body == sbb_Frame_load_begin_tag ||
         request.which_body == sbb_Frame_load_chunk_tag ||
         request.which_body == sbb_Frame_load_end_tag))
    {
        ErrorCode error = loaderPolicy->check(channel, &request);
        if (error != ERR_OK)
        {
            loaderDenied(channel, id, error);
            return;
        }
    }
    ErrorCode reservation = flow_tx_begin(channel, id);
    if (reservation == BUS_ALREADY_DECLARED)
    {
        return;
    }
    if (reservation != ERR_OK)
    {
        (void)flow_reply_error(channel, id, reservation);
        return;
    }
    FlowHandler handler;
    if (request.which_body < CODEC_BODY_COUNT)
    {
        handler = handlers[request.which_body];
    }
    else
    {
        handler = NULL;
    }
    if (!handler)
    {
        (void)flow_reply_error(channel, id, COM_UNKNOWN_MESSAGE);
        return;
    }
    if (request_guard)
    {
        ErrorCode allowed = request_guard(&request);
        if (allowed != ERR_OK)
        {
            (void)flow_channel_reply_result(channel, id, allowed, 0);
            return;
        }
    }
    int stream;
    if (request.which_body == sbb_Frame_load_chunk_tag)
    {
        stream = 0;
    }
    else
    {
        if (request.which_body == sbb_Frame_firmware_chunk_tag)
        {
            stream = 1;
        }
        else
        {
            stream = -1;
        }
    }
    if (stream >= 0)
    {
        uint32_t index;
        uint32_t crc;
        const uint8_t *bytes;
        uint16_t len;
        if (stream == 0)
        {
            index = request.body.load_chunk.index;
            crc = request.body.load_chunk.crc32;
            bytes = request.body.load_chunk.data.bytes;
            len = request.body.load_chunk.data.size;
        }
        else
        {
            index = request.body.firmware_chunk.index;
            crc = request.body.firmware_chunk.crc32;
            bytes = request.body.firmware_chunk.data.bytes;
            len = request.body.firmware_chunk.data.size;
        }
        if (!uploading[stream])
        {
            (void)flow_reply_error(channel, id, PRG_STATE_NOT_ALLOWED);
            return;
        }
        if (index != expected[stream])
        {
            if (stream == 0)
            {
                (void)loaderAck(channel, id, expected[stream]);
            }
            else
            {
                (void)flow_reply_ack(channel, id, expected[stream]);
            }
            return;
        }
        if (!len || crc32_update(0, bytes, len) != crc)
        {
            (void)flow_reply_error(channel, id, COM_INTEGRITY);
            return;
        }
        handler(channel, &request);
        ErrorCode status;
        if (flow_tx_reply_status(channel, id, &status) == ERR_OK && status != ERR_OK)
        {
            return;
        }
        expected[stream]++;
        if (stream == 0)
        {
            (void)loaderAck(channel, id, expected[stream]);
        }
        else
        {
            (void)flow_reply_ack(channel, id, expected[stream]);
        }
        return;
    }
    handler(channel, &request);
    int begin;
    if (request.which_body == sbb_Frame_load_begin_tag)
    {
        begin = 0;
    }
    else
    {
        if (request.which_body == sbb_Frame_firmware_begin_tag)
        {
            begin = 1;
        }
        else
        {
            begin = -1;
        }
    }
    if (begin >= 0)
    {
        ErrorCode status = ERR_OK;
        (void)flow_tx_reply_status(channel, id, &status);
        expected[begin] = 0;
        uploading[begin] = status == ERR_OK;
    }
    if (request.which_body == sbb_Frame_load_end_tag)
    {
        uploading[0] = 0;
    }
    if (request.which_body == sbb_Frame_firmware_end_tag)
    {
        ErrorCode status;
        if (flow_tx_reply_status(channel, id, &status) != ERR_OK || status == ERR_OK)
        {
            uploading[1] = 0;
        }
    }
}

/* COM-02/05: startup, before app handler registrations and context creation. */
ErrorCode flow_channel_init(HalQueue *comm_queue)
{
    loaderPolicy = NULL;
    frames_ready = 0;
#if defined(SBB_EXPERIMENT_FLOW_FRAMES_PSRAM) && SBB_EXPERIMENT_FLOW_FRAMES_PSRAM
    ErrorCode storageError = hal_big_static_alloc(2u * sizeof(sbb_Frame), &frames_storage);
    if (storageError != ERR_OK)
    {
        reply_lock = NULL;
        return storageError;
    }
#endif
    /* Startup-only generation. Failure stays UNKNOWN, never enables a radio. */
    memset(bootIdentity, 0, sizeof bootIdentity);
    bootIdentityKnown = hal_boot_identity(bootIdentity) == ERR_OK;
    uint8_t identityBits = 0;

    for (unsigned index = 0; index < sizeof bootIdentity; index++)
    {
        identityBits |= bootIdentity[index];
    }
    bootIdentityKnown = bootIdentityKnown && identityBits != 0;
    request_guard = NULL;
    tunnel_send = NULL;
    tunnel_transmit = NULL;
    atomic_store(&controller, 0);
    memset(handlers, 0, sizeof handlers);
    memset(hooks, 0, sizeof hooks);
    memset(uploading, 0, sizeof uploading);
    memset(expected, 0, sizeof expected);
    linked = hook_count = discarding = 0;
    publishOwner();
    input_len = 0;
    last_rx = 0;
    last_usb_hello = 0;
    memset(last_radio_hello, 0, sizeof last_radio_hello);
    ErrorCode err = flow_tx_init();
    if (err == ERR_OK)
    {
        err = hal_lock_create(&reply_lock);
    }
    if (err == ERR_OK)
    {
        err = hal_unique_id(&unique_id);
    }
    if (err == ERR_OK)
    {
        err = hal_usb_set_receiver(comm_queue);
    }
    handlers[sbb_Frame_hello_tag] = hello;
    handlers[sbb_Frame_ping_tag] = ping;
    handlers[sbb_Frame_read_black_box_tag] = flow_handle_black_box;
    if (err == ERR_OK)
    {
        err = flow_black_box_init();
    }
    if (err == ERR_OK)
    {
        err = flow_logs_init();
    }
    if (err == ERR_OK)
    {
        err = flow_bridge_init();
    }
    if (err == ERR_OK)
    {
        err = flow_radio_init();
    }
    uint32_t state = 0;
    if (err == ERR_OK)
    {
        err = internal_bus_publish(TOPIC_FLOW_LINK, LOG_SOURCE_FLOW_CHANNEL, (uint8_t *)&state, 4);
    }
    last_link_publish = hal_time_us();
    if (err == ERR_OK)
    {
        frames_ready = 1;
    }
#if defined(SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM) && SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM
    else
    {
        flow_tx_abort_init();
    }
#endif
#if defined(SBB_EXPERIMENT_FLOW_FRAMES_PSRAM) && SBB_EXPERIMENT_FLOW_FRAMES_PSRAM
    if (err != ERR_OK)
    {
        reply_lock = NULL;
        (void)hal_big_static_release(&frames_storage);
    }
#endif
    return err;
}

/* COM-02: handlers are configured at startup in comm ownership. */
ErrorCode flow_channel_register(uint16_t tag, FlowHandler handler)
{
    if (tag < CODEC_FIRST_BODY_TAG || tag > CODEC_LAST_BODY_TAG || !handler || handlers[tag])
    {
        return COM_INVALID_MESSAGE;
    }
    handlers[tag] = handler;
    return ERR_OK;
}

static ErrorCode flowReplyUsbError(uint32_t id, ErrorCode code)
{
    hal_lock(reply_lock);
    memset(&reply, 0, sizeof reply);
    reply.request_id = id;
    reply.which_body = sbb_Frame_error_tag;
    reply.body.error.code = code;
    ErrorCode err = flow_tx_unremembered(CHANNEL_USB, &reply);
    hal_unlock(reply_lock);
    return err;
}

ErrorCode flow_channel_validate_tunnel(uint8_t node, const uint8_t *raw, uint16_t len)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    if (!node || node > 125 || !raw || !len || len > CODEC_MAX_PACKET)
    {
        return COM_INVALID_MESSAGE;
    }
    if (linked &&
        (flow_channel_active_channel() != CHANNEL_CAN_TUNNEL || flow_channel_tunnel_node() != node))
    {
        return HAL_BUSY;
    }
    ErrorCode err = message_codec_decode(raw, len, &request);
    if (err != ERR_OK || !request.request_id || request.security.size ||
        request.which_body == sbb_Frame_radio_control_tag ||
        request.which_body == sbb_Frame_radio_handshake_tag)
    {
        return COM_INVALID_MESSAGE;
    }
    if (request.target_board && request.target_board != unique_id)
    {
        return COM_UNKNOWN_BOARD;
    }
    return ERR_OK;
}

ErrorCode flow_channel_on_tunnel(uint8_t node, const uint8_t *raw, uint16_t len)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    if (!node || node > 125 || len > CODEC_MAX_PACKET || (len && !raw))
    {
        return COM_INVALID_MESSAGE;
    }
    if (linked &&
        (flow_channel_active_channel() != CHANNEL_CAN_TUNNEL || flow_channel_tunnel_node() != node))
    {
        return HAL_BUSY;
    }
    if (!len)
    {
        resetSession();
        atomic_store(&controller, node);
        publishOwner();
        return ERR_OK;
    }
    ErrorCode err = flow_channel_validate_tunnel(node, raw, len);
    if (err != ERR_OK)
    {
        return err;
    }
    selectController(node);
    if (!linked && request.which_body != sbb_Frame_hello_tag)
    {
        set_link(1);
    }
    dispatch(CHANNEL_CAN_TUNNEL, raw, len);
    return ERR_OK;
}

sbb_Frame *flow_receive_scratch(void)
{
    if (frames_ready)
    {
        return &request;
    }
    else
    {
        return NULL;
    }
}

ErrorCode flow_channel_on_radio(FlowChannel channel, const uint8_t *raw, uint16_t len)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    if (!flow_channel_is_radio(channel) || !raw || !len || len > FLOW_RADIO_RAW_MAX)
    {
        return COM_INVALID_MESSAGE;
    }
    if (linked && flow_channel_active_channel() != channel)
    {
        return HAL_BUSY;
    }
    ErrorCode err = message_codec_decode(raw, len, &request);
    if (err != ERR_OK || !request.request_id || request.security.size)
    {
        return COM_INVALID_MESSAGE;
    }
    uint8_t localHello = request.which_body == sbb_Frame_hello_tag &&
                         request.body.hello.protocol_version == 1 &&
                         (!request.target_board || request.target_board == unique_id);
    if (!linked && !localHello)
    {
        return COM_INVALID_MESSAGE;
    }
    if (localHello && (!linked || request.request_id != last_radio_hello[channel - CHANNEL_WIFI]))
    {
        resetSession();
    }
    uint8_t selectedNode;
    if (channel == CHANNEL_WIFI)
    {
        selectedNode = 126;
    }
    else
    {
        selectedNode = 127;
    }
    selectController(selectedNode);
    dispatch(channel, raw, len);
    return ERR_OK;
}

void flow_channel_radio_lost(FlowChannel channel)
{
    if (flow_channel_is_radio(channel))
    {
        last_radio_hello[channel - CHANNEL_WIFI] = 0;
    }
    if (flow_channel_active_channel() == channel)
    {
        resetSession();
        atomic_store(&controller, 0);
        publishOwner();
    }
}

ErrorCode flow_channel_on_tunnel_reply(uint64_t board, const uint8_t *raw, uint16_t len,
                                       uint32_t epoch)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    if (!board || !raw || !len || len > CODEC_MAX_PACKET || !epoch || epoch != flow_channel_epoch())
    {
        return COM_INVALID_MESSAGE;
    }
    ErrorCode err = message_codec_decode(raw, len, &request);
    if (err != ERR_OK || !request.request_id || request.security.size ||
        (request.target_board && request.target_board != board))
    {
        return COM_INVALID_MESSAGE;
    }
    return flow_tx_external_reply(&request, raw, len, board, epoch, 1);
}

ErrorCode flow_channel_tunnel_touch(uint8_t node)
{
    if (!node || !linked || flow_channel_active_channel() != CHANNEL_CAN_TUNNEL ||
        flow_channel_tunnel_node() != node)
    {
        return HAL_BUSY;
    }
    last_rx = hal_time_us();
    return ERR_OK;
}

ErrorCode flow_channel_on_tunnel_notification(uint64_t board, const uint8_t *raw, uint16_t len,
                                              uint32_t epoch, uint64_t *ticket)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    if (!board || !raw || !len || len > CODEC_MAX_PACKET || !epoch ||
        epoch != flow_channel_epoch() || !ticket || !linked ||
        !flow_channel_is_gateway(flow_channel_active_channel()))
    {
        return COM_INVALID_MESSAGE;
    }
    ErrorCode err = message_codec_decode(raw, len, &request);
    if (err != ERR_OK || (request.request_id && request.which_body != sbb_Frame_samples_tag) ||
        request.security.size || request.target_board != board)
    {
        return COM_INVALID_MESSAGE;
    }
    switch (request.which_body)
    {
        case sbb_Frame_fault_tag:
        case sbb_Frame_stopped_at_tag:
        case sbb_Frame_topology_diff_tag:
        case sbb_Frame_values_tag:
        case sbb_Frame_event_tag:
        case sbb_Frame_samples_tag:
        case sbb_Frame_log_tag:
            break;
        case sbb_Frame_result_tag:
            if (!request.body.result.watchpoint)
            {
                return COM_UNKNOWN_MESSAGE;
            }
            break;
        default:
            return COM_UNKNOWN_MESSAGE;
    }
    return flow_tx_notification(&request, raw, len, epoch, ticket);
}

ErrorCode flow_channel_tunnel_failed(uint64_t board, uint32_t id, uint32_t epoch, ErrorCode error)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    if (error == ERR_OK)
    {
        return COM_INVALID_MESSAGE;
    }
    uint8_t raw[CODEC_MAX_PACKET];
    uint16_t len;
    hal_lock(reply_lock);
    memset(&reply, 0, sizeof reply);
    reply.request_id = id;
    reply.which_body = sbb_Frame_error_tag;
    reply.body.error.code = error;
    ErrorCode err = message_codec_encode(&reply, raw, sizeof raw, &len);
    if (err == ERR_OK)
    {
        err = flow_tx_external_reply(&reply, raw, len, board, epoch, 0);
    }
    hal_unlock(reply_lock);
    return err;
}

/* COM-02: an oversize frame is ignored until its delimiter, never parsed as
 * a new packet suffix. Physical disconnect also discards partial input. */
ErrorCode flow_channel_on_usb(const UsbEvent *event)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    if (!event || event->len > sizeof event->data)
    {
        return COM_INVALID_MESSAGE;
    }
    if (event->kind == USB_DISCONNECTED)
    {
        input_len = discarding = 0;
        if (flow_channel_active_channel() == CHANNEL_USB)
        {
            resetSession();
        }
        return ERR_OK;
    }
    if (event->kind == USB_CONNECTED)
    {
        return ERR_OK; /* Hello establishes link. */
    }
    if (event->kind != USB_DATA)
    {
        return COM_INVALID_MESSAGE;
    }

    for (unsigned i = 0; i < event->len; i++)
    {
        uint8_t byte = event->data[i];
        if (!byte)
        {
            if (discarding)
            {
                discarding = 0;
                input_len = 0;
                (void)flow_reply_error(CHANNEL_USB, 0, COM_INVALID_MESSAGE);
            }
            else if (input_len)
            {
                uint8_t raw[CODEC_MAX_PACKET];
                uint16_t len;
                ErrorCode err = message_codec_unframe(input, input_len, raw, sizeof raw, &len);
                if (err == ERR_OK)
                {
                    err = message_codec_decode(raw, len, &request);
                }
                input_len = 0;
                if (err == ERR_OK)
                {
                    uint8_t localHello =
                        request.which_body == sbb_Frame_hello_tag && request.request_id &&
                        !request.security.size && request.body.hello.protocol_version == 1 &&
                        (!request.target_board || request.target_board == unique_id);
                    /* A fresh local Hello starts a logical PC session even if
                     * closing/reopening a serial port did not detach USB. */
                    if (localHello && flow_channel_active_channel() == CHANNEL_USB &&
                        (!linked || request.request_id != last_usb_hello))
                    {
                        resetSession();
                    }
                    if (flow_channel_active_channel() != CHANNEL_USB && linked)
                    {
                        if (localHello)
                        {
                            flow_radio_close_all();
                            selectController(0);
                        }
                        else
                        {
                            ErrorCode selectedCode;
                            if (request.which_body == sbb_Frame_hello_tag)
                            {
                                selectedCode = COM_INVALID_MESSAGE;
                            }
                            else
                            {
                                selectedCode = HAL_BUSY;
                            }
                            (void)flowReplyUsbError(request.request_id, selectedCode);
                            continue;
                        }
                    }
                    else
                    {
                        selectController(0);
                    }
                    dispatch(CHANNEL_USB, raw, len);
                }
                else
                {
                    (void)flow_reply_error(CHANNEL_USB, 0, COM_INVALID_MESSAGE);
                }
            }
        }
        else if (!discarding)
        {
            if (input_len >= CODEC_MAX_PACKET - 1u)
            {
                discarding = 1;
                input_len = 0;
            }
            else
            {
                input[input_len++] = byte;
            }
        }
    }
    return ERR_OK;
}

/* COM-03/05/06: always called, including when no USB item arrived. */
ErrorCode flow_channel_round(void)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    if (linked && hal_time_us() - last_rx >= (uint64_t)D47_FLOW_LINK_LOST_MS * 1000u)
    {
        if (flow_channel_is_radio(flow_channel_active_channel()))
        {
            flow_radio_close(flow_channel_active_channel());
        }
        else
        {
            set_link(0);
        }
    }
    flow_radio_round();
    /* flow_link is declared periodic (1 s); keep its quality fresh even
     * when repeated Ping messages leave the state unchanged. COM-05. */
    if (hal_time_us() - last_link_publish >= 1000000u)
    {
        uint32_t state = linked;
        (void)internal_bus_publish(TOPIC_FLOW_LINK, LOG_SOURCE_FLOW_CHANNEL, (uint8_t *)&state, 4);
        last_link_publish = hal_time_us();
    }
    flow_bridge_round(linked);
    flow_logs_round(linked);
    return flow_tx_flush();
}

/* COM-05. */
ErrorCode flow_channel_on_link(LinkHook hook)
{
    if (!hook || hook_count >= 4)
    {
        return SYS_INVALID_VALUE;
    }
    hooks[hook_count++] = hook;
    return ERR_OK;
}

/* COM-05: comm owner only. */
ErrorCode flow_channel_linked(uint8_t *value)
{
    if (!value)
    {
        return SYS_INVALID_VALUE;
    }
    *value = linked;
    return ERR_OK;
}

void flow_channel_set_request_guard(FlowRequestGuard guard)
{
    request_guard = guard;
}

/* FW-02: reuse the shared reply scratch instead of allocating another Frame. */
ErrorCode flow_channel_boot_notice(ErrorCode error, uint32_t epoch)
{
    if (!frames_ready)
    {
        return HAL_BUSY;
    }
    if (error != ERR_OK && error != FW_BOOT_FAILED)
    {
        return COM_INVALID_MESSAGE;
    }
    FlowChannel channel = flow_channel_active_channel();
    sbb_Frame *out = flow_reply_acquire();
    if (channel == CHANNEL_CAN_TUNNEL)
    {
        out->target_board = flow_local_id();
    }
    if (error)
    {
        out->which_body = sbb_Frame_error_tag;
        out->body.error.code = error;
        strcpy(out->body.error.text, "Previous firmware trial failed");
    }
    else
    {
        out->which_body = sbb_Frame_result_tag;
        out->body.result.ok = 1;
    }
    ErrorCode err = flow_tx_boot_notice(channel, out, epoch);
    hal_unlock(reply_lock);
    return err;
}
