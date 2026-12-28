/** Incoming package reception and verification. Backlog: PRG-01/02. */
#include <string.h>
#include "manager_private.h"
#include "package_view.h"
#include "hal_storage.h"
#include "isa.h"
#include "error_codes.h"

/* PRG-01: only comm changes reception state, short lock for Status readers. */
static void reject(FlowChannel channel, uint32_t id, ErrorCode error, uint32_t at)
{
    (void)hal_lock(manager.lock);
    manager.state = PACKAGE_REJECTED;
    manager.ready = 0;
    programIdentityRejectLocked(error);
    (void)hal_unlock(manager.lock);
    (void)flow_channel_reply_result(channel, id, error, at);
}

/* PRG-01: the inactive partition alone is erased. */
static void load_begin(FlowChannel channel, const sbb_Frame *frame)
{
    const sbb_LoadBegin *b = &frame->body.load_begin;
    (void)hal_lock(manager.lock);
    uint8_t busy = manager.busy;
    PackageState state = manager.state;
    (void)hal_unlock(manager.lock);
    ErrorCode err = ERR_OK;
    if (busy || state == PACKAGE_RECEIVING || state == PACKAGE_VERIFYING)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else if (b->total_size > 131072)
    {
        err = PRG_TOO_LARGE;
    }
    else if (b->total_size < 80)
    {
        err = PRG_VERIFY_FAILED;
    }
    else if (b->isa_major != ISA_MAJOR || b->isa_minor > ISA_MINOR || b->api_level > ISA_API_LEVEL)
    {
        err = PRG_INCOMPATIBLE;
    }
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
        return;
    }
    (void)hal_lock(manager.lock);
    if (manager.active == 255)
    {
        manager.baseState = PACKAGE_EMPTY;
    }
    else
    {
        if (manager.baseState == PACKAGE_STOPPED || state == PACKAGE_STOPPED)
        {
            manager.baseState = PACKAGE_STOPPED;
        }
        else
        {
            manager.baseState = PACKAGE_ACTIVE;
        }
    }
    if (manager.active == 255)
    {
        manager.candidate = 0;
    }
    else
    {
        manager.candidate = manager.active ^ 1u;
    }
    manager.total = b->total_size;
    manager.received = manager.next = manager.ready = 0;
    manager.minor = (uint8_t)b->isa_minor;
    manager.api = (uint16_t)b->api_level;
    memcpy(manager.digest, b->sha256, 32);
    memcpy(manager.name, b->name, 33);
    manager.state = PACKAGE_RECEIVING;
    programIdentityBeginLocked();
    uint8_t slot = manager.candidate;
    (void)hal_unlock(manager.lock);
    err = program_erase_slot((PartitionId)(PARTITION_PKG_0 + slot));
    if (err == ERR_OK)
    {
        sha256_init(&manager.sha);
        hal_lock(manager.lock);
        manager.identity.stagingPhase = sbb_ProgramStagingIdentity_Phase_STAGING_RECEIVING;
        hal_unlock(manager.lock);
    }
    else
    {
        reject(channel, frame->request_id, err, 0);
        return;
    }
    (void)flow_channel_reply_result(channel, frame->request_id, ERR_OK, 0);
}

/* PRG-01: exact chunk lengths prevent gaps and trailing/overlapping data. */
static void load_chunk(FlowChannel channel, const sbb_Frame *frame)
{
    const sbb_LoadChunk *c = &frame->body.load_chunk;
    if (manager.state != PACKAGE_RECEIVING)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, PRG_STATE_NOT_ALLOWED, 0);
        return;
    }
    uint32_t left = manager.total - manager.received;
    uint32_t want;
    if (left > 512)
    {
        want = 512;
    }
    else
    {
        want = left;
    }
    if (!want || c->index != manager.next || (uint64_t)c->index * 512 != manager.received ||
        c->data.size != want)
    {
        hal_lock(manager.lock);
        manager.identity.stagingError = COM_MISSING_CHUNK;
        hal_unlock(manager.lock);
        (void)flow_channel_reply_result(
            channel, frame->request_id, COM_MISSING_CHUNK, manager.received);
        return;
    }
    ErrorCode err = hal_storage_write(
        (PartitionId)(PARTITION_PKG_0 + manager.candidate), manager.received, c->data.bytes, want);
    if (err != ERR_OK)
    {
        hal_lock(manager.lock);
        manager.identity.stagingError = err;
        hal_unlock(manager.lock);
        (void)flow_channel_reply_result(channel, frame->request_id, err, manager.received);
        return;
    }
    sha256_update(&manager.sha, c->data.bytes, want);
    hal_lock(manager.lock);
    manager.received += want;
    manager.next++;
    manager.identity.stagingError = ERR_OK;
    hal_unlock(manager.lock);
    /* Channel supplies Ack only after this synchronous write succeeds. */
}

/* PRG-01/02: digest, metadata and bytecode must all match before Start. */
static void load_end(FlowChannel channel, const sbb_Frame *frame)
{
    if (manager.state != PACKAGE_RECEIVING)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, PRG_STATE_NOT_ALLOWED, 0);
        return;
    }
    hal_lock(manager.lock);
    manager.identity.stagingPhase = sbb_ProgramStagingIdentity_Phase_STAGING_VERIFYING;
    hal_unlock(manager.lock);
    if (manager.received != manager.total)
    {
        reject(channel, frame->request_id, PRG_INTEGRITY, manager.received);
        return;
    }
    uint8_t digest[32];
    sha256_final(&manager.sha, digest);
    if (memcmp(digest, manager.digest, 32))
    {
        reject(channel, frame->request_id, PRG_INTEGRITY, 0);
        return;
    }
    const uint8_t *bytes;
    uint32_t size;
    uint32_t at = 0;
    ErrorCode err =
        hal_storage_map((PartitionId)(PARTITION_PKG_0 + manager.candidate), &bytes, &size);
    (void)hal_lock(manager.lock);
    manager.state = PACKAGE_VERIFYING;
    (void)hal_unlock(manager.lock);
    if (err == ERR_OK &&
        (manager.total > size || bytes[5] != manager.minor || pkgU16(bytes + 6) != manager.api))
    {
        err = PRG_INCOMPATIBLE;
    }
    if (err == ERR_OK)
    {
        err = program_manager_verify(bytes, manager.total, &at);
    }
    if (err == ERR_OK)
    {
        err = programIdentityAttest(manager.candidate, bytes, manager.total, manager.digest);
    }
    if (err != ERR_OK)
    {
        reject(channel, frame->request_id, err, at);
        return;
    }
    (void)hal_lock(manager.lock);
    manager.state = PACKAGE_READY;
    manager.ready = 1;
    manager.identity.stagingPhase = sbb_ProgramStagingIdentity_Phase_STAGING_READY;
    manager.identity.verification = sbb_ProgramStagingIdentity_Verification_VERIFICATION_VERIFIED;
    manager.identity.stagingError = ERR_OK;
    (void)hal_unlock(manager.lock);
    (void)flow_channel_reply_result(channel, frame->request_id, ERR_OK, 0);
}

/* PRG-01: registration after flow_channel_init, before contexts launch. */
ErrorCode program_loader_register(void)
{
    ErrorCode err = flow_channel_register(sbb_Frame_load_begin_tag, load_begin);
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_load_chunk_tag, load_chunk);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_load_end_tag, load_end);
    }
    return err;
}
