/** FLOW-REC-01: bounded read-only view, verified slots and Runtime publication. */
#include <limits.h>
#include <string.h>
#include "manager_private.h"
#include "topology_discovery.h"
#include "interpreter.h"
#include "error_codes.h"

#define ID_AVAIL(name) sbb_IdentityAvailability_IDENTITY_##name
#define ID_PHASE(name) sbb_ProgramIdentity_Transition_TRANSITION_##name
#define ID_VM(name) sbb_ProgramIdentity_VmState_VM_##name
#define ID_STAGE(name) sbb_ProgramStagingIdentity_Phase_STAGING_##name
#define ID_VERIFY(name) sbb_ProgramStagingIdentity_Verification_VERIFICATION_##name

_Static_assert(sizeof(ProgramIdentityState) <= 128u, "Identity state share of 256B MCU cap");
_Static_assert(sizeof(sbb_ProgramIdentity) <= sizeof(sbb_Topology), "No Frame union growth");
_Static_assert(_Alignof(sbb_ProgramIdentity) <= _Alignof(sbb_Topology),
               "No Frame alignment growth");

static void advanceGenerationLocked(void)
{
    if (manager.identity.flags & PROGRAM_ID_GENERATION_VALID)
    {
        if (manager.identity.generation == UINT64_MAX)
        {
            manager.identity.flags &= (uint8_t)~PROGRAM_ID_GENERATION_VALID;
        }
        else
        {
            manager.identity.generation++;
        }
    }
}

void programIdentityBeginLocked(void)
{
    ProgramIdentityState *identity = &manager.identity;
    if (identity->flags & PROGRAM_ID_ATTEMPT_VALID)
    {
        if (identity->attempt == UINT64_MAX)
        {
            identity->flags &= (uint8_t)~PROGRAM_ID_ATTEMPT_VALID;
        }
        else
        {
            identity->attempt++;
        }
    }
    identity->flags |= PROGRAM_ID_STAGING_KNOWN;
    identity->stagingPhase = ID_STAGE(ERASING);
    identity->verification = ID_VERIFY(PENDING);
    identity->stagingError = ERR_OK;
}

void programIdentityRejectLocked(ErrorCode error)
{
    if (manager.identity.stagingPhase == ID_STAGE(VERIFYING))
    {
        manager.identity.verification = ID_VERIFY(FAILED);
    }
    manager.identity.stagingPhase = ID_STAGE(REJECTED);
    manager.identity.stagingError = error;
}

void programIdentityInterruptLocked(void)
{
    uint8_t phase = manager.identity.stagingPhase;
    if (phase == ID_STAGE(ERASING) || phase == ID_STAGE(RECEIVING) ||
        phase == ID_STAGE(VERIFYING) || phase == ID_STAGE(READY))
    {
        manager.identity.stagingPhase = ID_STAGE(INTERRUPTED);
    }
}

void programIdentityInvalidate(uint8_t slot)
{
    if (slot < 2 && manager.lock)
    {
        hal_lock(manager.lock);
        manager.identity.verifiedSlots &= (uint8_t)~(1u << slot);
        hal_unlock(manager.lock);
    }
}

ErrorCode programIdentityAttest(uint8_t slot, const uint8_t *bytes, uint32_t size,
                                const uint8_t *expected)
{
    if (slot >= 2 || !bytes || !size)
    {
        return SYS_INVALID_VALUE;
    }
    Sha256 sha;
    uint8_t digest[32];
    sha256_init(&sha);
    sha256_update(&sha, bytes, size);
    sha256_final(&sha, digest);
    if (expected && memcmp(digest, expected, sizeof digest))
    {
        return PRG_INTEGRITY;
    }
    hal_lock(manager.lock);
    memcpy(manager.identity.slots[slot].digest, digest, sizeof digest);
    manager.identity.slots[slot].size = size;
    manager.identity.verifiedSlots |= (uint8_t)(1u << slot);
    hal_unlock(manager.lock);
    return ERR_OK;
}

void programIdentityMutating(uint8_t transition)
{
    hal_lock(manager.lock);
    manager.identity.flags |= PROGRAM_ID_MUTATING;
    manager.identity.flags &= (uint8_t)~PROGRAM_ID_VM_KNOWN;
    if (transition)
    {
        manager.identity.transition = transition;
    }
    else if (manager.identity.transition == ID_PHASE(STABLE) ||
             manager.identity.transition == ID_PHASE(TRIAL))
    {
        manager.identity.transition = ID_PHASE(STARTING);
    }
    hal_unlock(manager.lock);
}

void programIdentityBindingLocked(uint8_t associated)
{
    uint8_t previous = (manager.identity.flags & PROGRAM_ID_ASSOCIATED) != 0;
    if (previous != associated)
    {
        advanceGenerationLocked();
    }
    manager.identity.bindingSlot = UINT8_MAX;
    if (associated)
    {
        manager.identity.flags |= PROGRAM_ID_ASSOCIATED;
    }
    else
    {
        manager.identity.flags &= (uint8_t)~PROGRAM_ID_ASSOCIATED;
    }
}

void programIdentityComplete(uint8_t slot, uint8_t transition)
{
    uint8_t count = 0;
    (void)interpreter_count(&count);
    uint8_t executing = count != 0 && scheduler_execution_enabled();
    hal_lock(manager.lock);
    if (slot == 254u)
    {
        slot = manager.active;
    }
    manager.identity.bindingSlot = slot;
    manager.identity.transition = transition;
    manager.identity.flags &= (uint8_t)~PROGRAM_ID_MUTATING;
    manager.identity.flags |= PROGRAM_ID_VM_KNOWN;
    manager.loaded = count != 0;
    manager.executing = executing;
    if (transition == ID_PHASE(TRIAL) && (manager.identity.flags & PROGRAM_ID_STAGING_KNOWN))
    {
        manager.identity.stagingPhase = ID_STAGE(TRIAL);
    }
    hal_unlock(manager.lock);
}

void programIdentityStatusLocked(void)
{
    if (!(manager.identity.flags & PROGRAM_ID_MUTATING))
    {
        manager.identity.flags |= PROGRAM_ID_VM_KNOWN;
        /* Unmanaged startup fixtures cannot acquire an invented slot/digest. */
        if (!manager.attached &&
            (((manager.identity.flags & PROGRAM_ID_ASSOCIATED) != 0) != manager.loaded))
        {
            programIdentityBindingLocked(manager.loaded);
        }
    }
}

void programIdentityFinalizeLocked(uint8_t event, ErrorCode error)
{
    if (event == PM_TRIAL_OK)
    {
        if (error == ERR_OK)
        {
            manager.identity.transition = ID_PHASE(STABLE);
            manager.identity.stagingPhase = ID_STAGE(PROMOTED);
        }
        else
        {
            manager.identity.transition = ID_PHASE(UNKNOWN);
            manager.identity.stagingError = error;
        }
    }
    else if (event == PM_FAILED || event == PM_RESTORED)
    {
        if (!(manager.identity.flags & PROGRAM_ID_MUTATING))
        {
            manager.identity.transition = ID_PHASE(STABLE);
        }
        if (manager.identity.stagingPhase == ID_STAGE(TRIAL))
        {
            manager.identity.stagingPhase = ID_STAGE(TRIAL_FAILED);
            manager.identity.stagingError = error;
        }
    }
    else if (event == PM_DETACHED)
    {
        manager.identity.transition = ID_PHASE(STABLE);
        manager.identity.stagingPhase = ID_STAGE(NONE);
        manager.identity.flags |= PROGRAM_ID_STAGING_KNOWN;
    }
    else if (!(manager.identity.flags & PROGRAM_ID_MUTATING))
    {
        manager.identity.transition = ID_PHASE(STABLE);
    }
}

void programIdentityStagingLocked(sbb_ProgramStagingIdentity *out)
{
    memset(out, 0, sizeof *out);
    const ProgramIdentityState *identity = &manager.identity;
    if (identity->flags & PROGRAM_ID_STAGING_KNOWN)
    {
        if (identity->stagingPhase == ID_STAGE(NONE))
        {
            out->availability = ID_AVAIL(ABSENT);
        }
        else if (identity->flags & PROGRAM_ID_ATTEMPT_VALID)
        {
            out->availability = ID_AVAIL(KNOWN);
            out->attempt = identity->attempt;
            out->expected_sha256.size = 32;
            memcpy(out->expected_sha256.bytes, manager.digest, 32);
            out->total_size = manager.total;
            out->received_prefix = manager.received;
            out->phase = identity->stagingPhase;
            out->verification = identity->verification;
            out->error = identity->stagingError;
        }
    }
}

static void snapshotIdentity(sbb_ProgramIdentity *out)
{
    memset(out, 0, sizeof *out);
    out->identity_version = 1;
    out->has_active = true;
    out->has_staging = true;
    out->has_configuration = true;
    hal_lock(manager.lock);
    const ProgramIdentityState *identity = &manager.identity;
    out->program_generation = identity->generation;
    if (identity->flags & PROGRAM_ID_GENERATION_VALID)
    {
        out->generation_availability = ID_AVAIL(KNOWN);
    }
    out->transition = identity->transition;
    /* A queued command has not changed the binding, but is not stable. */
    if (manager.busy && out->transition == ID_PHASE(STABLE))
    {
        if (manager.jobKind == CMD_STOP)
        {
            out->transition = ID_PHASE(STOPPING);
        }
        else if (manager.jobKind == CMD_DELETE)
        {
            out->transition = ID_PHASE(DELETING);
        }
        else
        {
            out->transition = ID_PHASE(STARTING);
        }
    }
    uint8_t mutating = (identity->flags & PROGRAM_ID_MUTATING) != 0;
    uint8_t associated =
        (identity->flags & PROGRAM_ID_ASSOCIATED) || manager.attached || manager.loaded;
    if (!mutating && out->transition != ID_PHASE(BOOT_RESTORE))
    {
        if (!associated)
        {
            out->active.availability = ID_AVAIL(ABSENT);
        }
        else if (identity->bindingSlot < 2 &&
                 (identity->verifiedSlots & (1u << identity->bindingSlot)) &&
                 identity->slots[identity->bindingSlot].size == manager.attached_size)
        {
            const ProgramIdentitySlot *slot = &identity->slots[identity->bindingSlot];
            out->active.availability = ID_AVAIL(KNOWN);
            out->active.size = slot->size;
            out->active.sha256.size = 32;
            memcpy(out->active.sha256.bytes, slot->digest, 32);
        }
        if (identity->flags & PROGRAM_ID_VM_KNOWN)
        {
            if (!associated)
            {
                out->vm_state = ID_VM(ABSENT);
            }
            else if (manager.executing)
            {
                out->vm_state = ID_VM(EXECUTION_ENABLED);
            }
            else
            {
                out->vm_state = ID_VM(LOADED_STOPPED);
            }
        }
    }
    programIdentityStagingLocked(&out->staging);
    hal_unlock(manager.lock);
}

static void readIdentity(FlowChannel channel, const sbb_Frame *frame)
{
    const sbb_ReadProgramIdentity *query = &frame->body.read_program_identity;
    if (!query->request_nonce ||
        (query->expected_boot_id.size != 0 && query->expected_boot_id.size != 16))
    {
        (void)flow_channel_reply_result(channel, frame->request_id, COM_INVALID_MESSAGE, 0);
        return;
    }
    TopologyAppliedReference before = {0};
    TopologyAppliedReference after = {0};
    sbb_ProgramIdentity snapshot;
    (void)topology_discovery_applied_reference(&before);
    snapshotIdentity(&snapshot);
    (void)topology_discovery_applied_reference(&after);
    snapshot.backbone_uid = flow_local_id();
    snapshot.request_nonce = query->request_nonce;
    if (flow_channel_boot_identity(snapshot.boot_id.bytes))
    {
        snapshot.boot_id.size = 16;
        snapshot.boot_availability = ID_AVAIL(KNOWN);
        snapshot.boot_mismatch = query->expected_boot_id.size != 16 ||
                                 memcmp(query->expected_boot_id.bytes, snapshot.boot_id.bytes, 16);
    }
    else
    {
        snapshot.boot_availability = ID_AVAIL(UNKNOWN);
        snapshot.boot_mismatch = query->expected_boot_id.size != 0;
    }
    if (before.version != after.version || before.revision != after.revision ||
        before.valid != after.valid || before.known != after.known || before.transitioning ||
        after.transitioning)
    {
        snapshot.configuration.transitioning = true;
    }
    else if (after.known)
    {
        if (after.valid)
        {
            snapshot.configuration.availability = ID_AVAIL(KNOWN);
            snapshot.configuration.version = after.version;
            snapshot.configuration.revision = after.revision;
        }
        else
        {
            snapshot.configuration.availability = ID_AVAIL(ABSENT);
        }
    }
    sbb_Frame *reply = flow_channel_frame_acquire();
    reply->request_id = frame->request_id;
    reply->which_body = sbb_Frame_program_identity_tag;
    reply->body.program_identity = snapshot;
    (void)flow_channel_send_acquired(channel, PRIORITY_REPLY, 0, 0);
}

ErrorCode programIdentityRegister(void)
{
    return flow_channel_register(sbb_Frame_read_program_identity_tag, readIdentity);
}
