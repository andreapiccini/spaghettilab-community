/** FLOW-REC-01-SAF: immutable permit binding and side-effect-free readback. */
#include <limits.h>
#include <string.h>
#include "manager_private.h"
#include "safety_supervisor.h"
#include "topology_discovery.h"
#include "can_bridge.h"
#include "health_supervisor.h"
#include "row_manager.h"
#include "error_codes.h"

#define WRITE_DECISION(name) sbb_LoaderWriteDecision_LOADER_WRITE_##name
#define WRITE_REASON(name) sbb_LoaderWriteReason_LOADER_REASON_##name
#define ID_AVAIL(name) sbb_IdentityAvailability_IDENTITY_##name

_Static_assert(sizeof(sbb_LoaderSafetyStatus) <= sizeof(sbb_Topology), "No Frame union growth");
_Static_assert(_Alignof(sbb_LoaderSafetyStatus) <= _Alignof(sbb_Topology),
               "No Frame alignment growth");
_Static_assert((unsigned)SAFETY_LOADER_REASON_EPOCH_EXHAUSTED ==
                   (unsigned)WRITE_REASON(EPOCH_EXHAUSTED),
               "Safety reason mapping");

static void writeEpoch(uint8_t *bytes, uint64_t value)
{
    for (unsigned index = 0; index < 8; ++index)
    {
        bytes[index] = (uint8_t)(value >> (index * 8));
    }
}

static void denyPermit(ProgramLoaderPermit *permit, uint8_t decision, uint8_t reason)
{
    permit->decision = decision;
    permit->reason = reason;
}

void programLoaderPermit(FlowChannel channel, ProgramLoaderPermit *permit,
                         sbb_LoaderSafetyStatus *detail)
{
    memset(permit, 0, sizeof *permit);
    permit->channel = (uint8_t)channel;
    permit->flowEpoch = flow_channel_epoch();
    uint8_t bootKnown = flow_channel_boot_identity(permit->id);
    TopologyAppliedReference reference = {0};
    ErrorCode configuration = topology_discovery_applied_reference(&reference);
    ProgramStartGuard contextGuard;
    hal_lock(manager.lock);
    contextGuard = manager.loaderContextGuard;
    hal_unlock(manager.lock);
    ErrorCode context = HAL_NOT_SUPPORTED;
    if (contextGuard)
    {
        context = contextGuard();
    }
    SafetyLoaderSnapshot safety;
    ErrorCode error = safety_supervisor_loader_snapshot(&safety);
    permit->epoch = safety.epoch;
    permit->inFlight = safety.inFlight;
    permit->decision = (uint8_t)safety.decision;
    permit->reason = (uint8_t)safety.reason;
    if (error != ERR_OK)
    {
        denyPermit(permit, WRITE_DECISION(UNKNOWN), WRITE_REASON(INITIALIZING));
    }
    if (bootKnown && permit->epoch && permit->flowEpoch)
    {
        writeEpoch(permit->id + 16, permit->epoch);
        uint32_t epoch = permit->flowEpoch;

        for (unsigned index = 0; index < 4; ++index)
        {
            permit->id[24 + index] = (uint8_t)(epoch >> (index * 8));
        }
        permit->known = 1;
    }
    else
    {
        denyPermit(permit, WRITE_DECISION(UNKNOWN), WRITE_REASON(BOOT));
    }
    uint8_t linked = 0;
    FlowChannel controller = flow_channel_active_channel();
    uint8_t controllerNode = flow_channel_tunnel_node();
    uint64_t controllerUid = flow_local_id();
    uint8_t controllerKnown = flow_channel_linked(&linked) == ERR_OK && linked;
    if (controller == CHANNEL_CAN_TUNNEL)
    {
        CanManagementPeer peer;
        controllerKnown =
            controllerKnown && can_bridge_management_source(controllerNode, &peer) == ERR_OK;
        if (controllerKnown)
        {
            controllerUid = peer.unique_id;
        }
    }
    if (!controllerKnown || controller != channel)
    {
        denyPermit(permit, WRITE_DECISION(DENIED), WRITE_REASON(CONTROLLER));
    }
    else if (context != ERR_OK)
    {
        if (context == HAL_NOT_SUPPORTED || context == HAL_INVALID_PARAM)
        {
            denyPermit(permit, WRITE_DECISION(UNKNOWN), WRITE_REASON(INITIALIZING));
        }
        else
        {
            denyPermit(permit, WRITE_DECISION(DENIED), WRITE_REASON(MODE));
        }
    }
    else if (configuration != ERR_OK || !reference.known || reference.transitioning)
    {
        denyPermit(permit, WRITE_DECISION(UNKNOWN), WRITE_REASON(CONFIGURATION));
    }
    if (flow_channel_epoch() != permit->flowEpoch)
    {
        permit->known = 0;
        denyPermit(permit, WRITE_DECISION(UNKNOWN), WRITE_REASON(CONTROLLER));
    }
    if (detail)
    {
        detail->safety_version = 1;
        detail->backbone_uid = flow_local_id();
        detail->decision = (sbb_LoaderWriteDecision)permit->decision;
        detail->reason = (sbb_LoaderWriteReason)permit->reason;
        detail->operation_in_flight = permit->inFlight;
        detail->controller_transport = controller;
        detail->controller_epoch = permit->flowEpoch;
        detail->controller_node = controllerNode;
        if (controllerKnown)
        {
            detail->controller_uid = controllerUid;
            detail->controller_availability = ID_AVAIL(KNOWN);
        }
        if (bootKnown)
        {
            detail->boot_availability = ID_AVAIL(KNOWN);
            detail->boot_id.size = 16;
            memcpy(detail->boot_id.bytes, permit->id, 16);
        }
        detail->has_configuration = true;
        detail->configuration.transitioning = reference.transitioning;
        if (configuration == ERR_OK && reference.known)
        {
            detail->configuration.availability = ID_AVAIL(ABSENT);
            if (reference.valid)
            {
                detail->configuration.availability = ID_AVAIL(KNOWN);
                detail->configuration.version = reference.version;
                detail->configuration.revision = reference.revision;
            }
        }
        if (permit->known)
        {
            detail->permit_availability = ID_AVAIL(KNOWN);
            detail->safety_permit_id.size = PROGRAM_LOADER_PERMIT_BYTES;
            memcpy(detail->safety_permit_id.bytes, permit->id, PROGRAM_LOADER_PERMIT_BYTES);
        }
    }
}

static uint8_t attemptMatchesLocked(const ProgramLoaderPermit *permit)
{
    return permit->known && permit->decision == WRITE_DECISION(ALLOWED) && manager.loader.known &&
           !manager.loader.blocked && manager.loader.channel == permit->channel &&
           manager.loader.flowEpoch == permit->flowEpoch &&
           (manager.identity.flags & PROGRAM_ID_ATTEMPT_VALID) &&
           !memcmp(manager.loader.permit, permit->id, PROGRAM_LOADER_PERMIT_BYTES);
}

void programLoaderInterrupt(ErrorCode error)
{
    hal_lock(manager.lock);
    uint8_t phase = manager.identity.stagingPhase;
    if (phase == sbb_ProgramStagingIdentity_Phase_STAGING_ERASING ||
        phase == sbb_ProgramStagingIdentity_Phase_STAGING_RECEIVING ||
        phase == sbb_ProgramStagingIdentity_Phase_STAGING_VERIFYING)
    {
        manager.loader.blocked = 1;
        manager.ready = 0;
        manager.state = PACKAGE_REJECTED;
        programIdentityInterruptLocked();
        manager.identity.stagingError = error;
    }
    hal_unlock(manager.lock);
}

ErrorCode programLoaderCheck(FlowChannel channel, const sbb_Frame *request)
{
    ProgramLoaderPermit permit;
    programLoaderPermit(channel, &permit, NULL);
    if (!permit.known || permit.decision != WRITE_DECISION(ALLOWED))
    {
        if (request->which_body != sbb_Frame_load_begin_tag)
        {
            programLoaderInterrupt(HAL_FORBIDDEN);
        }
        return HAL_FORBIDDEN;
    }
    ErrorCode error = ERR_OK;
    hal_lock(manager.lock);
    if (request->which_body == sbb_Frame_load_begin_tag)
    {
        const sbb_LoadBegin *begin = &request->body.load_begin;
        if ((begin->safety_permit_id.size != 0 &&
             begin->safety_permit_id.size != PROGRAM_LOADER_PERMIT_BYTES) ||
            (begin->safety_permit_id.size &&
             memcmp(begin->safety_permit_id.bytes, permit.id, PROGRAM_LOADER_PERMIT_BYTES)) ||
            !(manager.identity.flags & PROGRAM_ID_ATTEMPT_VALID) ||
            manager.identity.attempt == UINT64_MAX ||
            (manager.loader.known && manager.loader.beginRequest == request->request_id &&
             !attemptMatchesLocked(&permit)))
        {
            error = HAL_FORBIDDEN;
        }
    }
    else if (!attemptMatchesLocked(&permit))
    {
        error = HAL_FORBIDDEN;
    }
    else
    {
        uint64_t attempt = 0;
        if (request->which_body == sbb_Frame_load_chunk_tag)
        {
            attempt = request->body.load_chunk.load_attempt;
        }
        else
        {
            const sbb_LoadEnd *end = &request->body.load_end;
            attempt = end->load_attempt;
            if ((manager.loader.strict &&
                 end->safety_permit_id.size != PROGRAM_LOADER_PERMIT_BYTES) ||
                (end->safety_permit_id.size &&
                 (end->safety_permit_id.size != PROGRAM_LOADER_PERMIT_BYTES ||
                  memcmp(end->safety_permit_id.bytes, permit.id, PROGRAM_LOADER_PERMIT_BYTES))))
            {
                error = HAL_FORBIDDEN;
            }
        }
        if ((manager.loader.strict && !attempt) || (attempt && attempt != manager.identity.attempt))
        {
            error = HAL_FORBIDDEN;
        }
    }
    hal_unlock(manager.lock);
    return error;
}

void programLoaderFillResult(sbb_Result *receipt)
{
    hal_lock(manager.lock);
    if (manager.loader.known && (manager.identity.flags & PROGRAM_ID_ATTEMPT_VALID))
    {
        receipt->load_attempt = manager.identity.attempt;
        receipt->safety_permit_id.size = PROGRAM_LOADER_PERMIT_BYTES;
        memcpy(receipt->safety_permit_id.bytes, manager.loader.permit, PROGRAM_LOADER_PERMIT_BYTES);
        receipt->confirmed_prefix = manager.received;
    }
    hal_unlock(manager.lock);
}

static void loaderFillAck(sbb_Ack *receipt)
{
    hal_lock(manager.lock);
    if (manager.loader.known && (manager.identity.flags & PROGRAM_ID_ATTEMPT_VALID))
    {
        receipt->load_attempt = manager.identity.attempt;
        receipt->safety_permit_id.size = PROGRAM_LOADER_PERMIT_BYTES;
        memcpy(receipt->safety_permit_id.bytes, manager.loader.permit, PROGRAM_LOADER_PERMIT_BYTES);
        receipt->confirmed_prefix = manager.received;
    }
    hal_unlock(manager.lock);
}

void programLoaderReply(FlowChannel channel, uint32_t id, ErrorCode error, uint32_t position)
{
    sbb_Result receipt = sbb_Result_init_zero;
    receipt.ok = error == ERR_OK;
    receipt.error = error;
    receipt.position = position;
    programLoaderFillResult(&receipt);
    sbb_Frame *reply = flow_channel_frame_acquire();
    reply->request_id = id;
    reply->which_body = sbb_Frame_result_tag;
    reply->body.result = receipt;
    (void)flow_channel_send_acquired(channel, PRIORITY_REPLY, 0, 0);
}

ErrorCode programLoaderFenceBegin(void *context)
{
    const ProgramLoaderPermit *admitted = context;
    ProgramLoaderPermit current;
    programLoaderPermit((FlowChannel)admitted->channel, &current, NULL);
    if (!current.known || current.decision != WRITE_DECISION(ALLOWED) ||
        memcmp(current.id, admitted->id, PROGRAM_LOADER_PERMIT_BYTES))
    {
        return HAL_FORBIDDEN;
    }
    return safety_supervisor_loader_admit(admitted->epoch);
}

void programLoaderFenceEnd(void *context, ErrorCode result)
{
    const ProgramLoaderPermit *admitted = context;
    (void)result;
    safety_supervisor_loader_complete(admitted->epoch);
}

static void readLoaderSafety(FlowChannel channel, const sbb_Frame *frame)
{
    const sbb_ReadLoaderSafety *query = &frame->body.read_loader_safety;
    if (!query->request_nonce ||
        (query->expected_boot_id.size != 0 && query->expected_boot_id.size != 16))
    {
        (void)flow_channel_reply_result(channel, frame->request_id, COM_INVALID_MESSAGE, 0);
        return;
    }
    sbb_LoaderSafetyStatus snapshot = sbb_LoaderSafetyStatus_init_zero;
    ProgramLoaderPermit permit;
    programLoaderPermit(channel, &permit, &snapshot);
    snapshot.request_nonce = query->request_nonce;
    snapshot.boot_mismatch = query->expected_boot_id.size != 16 || snapshot.boot_id.size != 16 ||
                             memcmp(query->expected_boot_id.bytes, snapshot.boot_id.bytes, 16);
    if (snapshot.boot_mismatch)
    {
        snapshot.decision = WRITE_DECISION(UNKNOWN);
        snapshot.reason = WRITE_REASON(BOOT);
    }
    snapshot.has_staging = true;
    hal_lock(manager.lock);
    programIdentityStagingLocked(&snapshot.staging);
    if (manager.loader.known)
    {
        snapshot.admitted_permit_id.size = PROGRAM_LOADER_PERMIT_BYTES;
        memcpy(
            snapshot.admitted_permit_id.bytes, manager.loader.permit, PROGRAM_LOADER_PERMIT_BYTES);
        snapshot.admitted_controller_epoch = manager.loader.flowEpoch;
        snapshot.attempt_decision = WRITE_DECISION(DENIED);
        snapshot.attempt_reason = WRITE_REASON(STALE_PERMIT);
        if (attemptMatchesLocked(&permit))
        {
            snapshot.attempt_decision = WRITE_DECISION(ALLOWED);
            snapshot.attempt_reason = WRITE_REASON(READY);
        }
    }
    hal_unlock(manager.lock);
    if (snapshot.boot_mismatch)
    {
        snapshot.attempt_decision = WRITE_DECISION(UNKNOWN);
        snapshot.attempt_reason = WRITE_REASON(BOOT);
    }
    SafetyLoaderSnapshot after;
    if (safety_supervisor_loader_snapshot(&after) != ERR_OK || after.epoch != permit.epoch)
    {
        snapshot.decision = WRITE_DECISION(UNKNOWN);
        snapshot.reason = WRITE_REASON(STALE_PERMIT);
        snapshot.permit_availability = ID_AVAIL(UNKNOWN);
        snapshot.safety_permit_id.size = 0;
        snapshot.attempt_decision = WRITE_DECISION(UNKNOWN);
        snapshot.attempt_reason = WRITE_REASON(STALE_PERMIT);
    }
    sbb_Frame *reply = flow_channel_frame_acquire();
    reply->request_id = frame->request_id;
    reply->which_body = sbb_Frame_loader_safety_status_tag;
    reply->body.loader_safety_status = snapshot;
    (void)flow_channel_send_acquired(channel, PRIORITY_REPLY, 0, 0);
}

#if defined(SBB_LOADER_SAFETY_BENCH) && SBB_LOADER_SAFETY_BENCH
static void controlLoaderSafety(FlowChannel channel, const sbb_Frame *frame)
{
    const sbb_LoaderSafetyControl *control = &frame->body.loader_safety_control;
    uint8_t boot[16];
    ProgramExecution execution;
    ErrorCode error = HAL_FORBIDDEN;
    if (channel == CHANNEL_USB && flow_channel_active_channel() == CHANNEL_USB &&
        control->confirm && control->expected_boot_id.size == 16 &&
        flow_channel_boot_identity(boot) && !memcmp(control->expected_boot_id.bytes, boot, 16) &&
        program_manager_execution(&execution) == ERR_OK && !execution.executing &&
        !execution.busy && row_manager_detach_status() == ERR_OK)
    {
        if (control->action == sbb_LoaderSafetyControl_Action_ACTION_REVOKE)
        {
            error = safety_supervisor_loader_interlock(1);
        }
        else if (control->action == sbb_LoaderSafetyControl_Action_ACTION_REARM)
        {
            error = safety_supervisor_loader_interlock(0);
        }
    }
    programLoaderReply(channel, frame->request_id, error, 0);
}
#endif

ErrorCode programLoaderSafetyRegister(void)
{
    static const FlowLoaderPolicy policy = {
        programLoaderCheck,
        loaderFillAck,
        programLoaderFillResult,
    };
    ErrorCode error = flow_channel_register(sbb_Frame_read_loader_safety_tag, readLoaderSafety);
#if defined(SBB_LOADER_SAFETY_BENCH) && SBB_LOADER_SAFETY_BENCH
    if (error == ERR_OK)
    {
        error = flow_channel_register(sbb_Frame_loader_safety_control_tag, controlLoaderSafety);
    }
#endif
    if (error == ERR_OK)
    {
        flow_channel_set_loader_policy(&policy);
    }
    return error;
}
