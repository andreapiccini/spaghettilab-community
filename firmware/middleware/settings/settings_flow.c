/** SET-01: Comm-owned wire requests, protected apply hooks and factory barrier. */
#include <string.h>
#include "settings.h"
#include "diagnostics.h"
#include "flow_channel.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "error_codes.h"
#include "system_tables.h"
#define HOOKS 4u

static struct
{
    uint16_t key;
    SettingsBegin begin;
    SettingsPoll poll;
} hooks[HOOKS];

static uint32_t hook_generation;
static SettingsPoll factory_begin;
static SettingsPoll factory_poll;
static SettingsFactoryFinish factory_finish;

typedef struct
{
    uint8_t active;
    uint8_t factory;
    uint8_t done;
    uint8_t restarting;
    unsigned hook;
    FlowChannel channel;
    uint32_t id;
    uint32_t epoch;
    ErrorCode result;
    uint64_t deadline;
} SettingsPending;

static SettingsPending pending;

static void synchronize(void)
{
    uint32_t generation = settings_generation();
    if (hook_generation != generation)
    {
        memset(hooks, 0, sizeof hooks);
        factory_begin = factory_poll = NULL;
        factory_finish = NULL;
        hook_generation = generation;
    }
}

ErrorCode settings_register_apply(uint16_t key, SettingsBegin begin, SettingsPoll poll)
{
    synchronize();
    if (!begin || !poll)
    {
        return SYS_INVALID_VALUE;
    }

    for (unsigned i = 0; i < HOOKS; ++i)
    {
        if (!hooks[i].key || hooks[i].key == key)
        {
            hooks[i].key = key;
            hooks[i].begin = begin;
            hooks[i].poll = poll;
            return ERR_OK;
        }
    }
    return SYS_OUT_OF_MEMORY;
}

ErrorCode settings_register_factory(SettingsPoll begin, SettingsPoll poll,
                                    SettingsFactoryFinish finish)
{
    synchronize();
    if (!begin || !poll || !finish)
    {
        return SYS_INVALID_VALUE;
    }
    factory_begin = begin;
    factory_poll = poll;
    factory_finish = finish;
    return ERR_OK;
}

static void read_setting(FlowChannel channel, const sbb_Frame *frame)
{
    ErrorCode err;
    if (frame->body.read_setting.key > 0xffff || frame->body.read_setting.value.size)
    {
        err = SYS_KEY_NOT_ALLOWED;
    }
    else
    {
        err = ERR_OK;
    }
    sbb_Frame *reply = flow_channel_frame_acquire();
    if (!reply)
    {
        return;
    }
    reply->request_id = frame->request_id;
    reply->which_body = sbb_Frame_read_setting_tag;
    reply->body.read_setting.key = frame->body.read_setting.key;
    uint16_t len = 0;
    if (err == ERR_OK)
    {
        err = settings_read((uint16_t)frame->body.read_setting.key,
                            reply->body.read_setting.value.bytes,
                            sizeof reply->body.read_setting.value.bytes,
                            &len);
    }
    if (err != ERR_OK)
    {
        flow_channel_frame_release();
        (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
        return;
    }
    reply->body.read_setting.value.size = len;
    (void)flow_channel_send_acquired(channel, PRIORITY_REPLY, 0, 0);
}

static void write_setting(FlowChannel channel, const sbb_Frame *frame)
{
    const sbb_WriteSetting *request = &frame->body.write_setting;
    ErrorCode err;
    if (request->key > 0xffff)
    {
        err = SYS_KEY_NOT_ALLOWED;
    }
    else
    {
        err = settings_authorize((uint16_t)request->key, OWNER_FLOW);
    }
    if (err == ERR_OK)
    {
        err = settings_validate((uint16_t)request->key, request->value.bytes, request->value.size);
    }
    if (err == ERR_OK && pending.active)
    {
        err = HAL_BUSY;
    }

    for (unsigned i = 0; err == ERR_OK && i < HOOKS; ++i)
    {
        if (hooks[i].key == request->key)
        {
            err = hooks[i].begin(request->value.bytes, request->value.size);
            if (err == ERR_OK)
            {
                pending = (SettingsPending){.active = 1,
                                            .hook = i,
                                            .channel = channel,
                                            .id = frame->request_id,
                                            .epoch = flow_channel_epoch()};
            }
            if (err != ERR_OK)
            {
                (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
            }
            return;
        }
    }
    /* These keys must never bypass their hardware transaction. */
    if (err == ERR_OK &&
        (request->key == SETTING_VPORT_SOURCE || request->key == SETTING_USER_CURRENT_LIMIT_MA))
    {
        err = SYS_KEY_NOT_ALLOWED;
    }
    if (err == ERR_OK)
    {
        err = settings_write(
            (uint16_t)request->key, request->value.bytes, request->value.size, OWNER_FLOW);
    }
    (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
}

/* LOG-03: Settings owns the persistence dependency, avoiding a Flow->Settings
 * cycle. Commit before replacing the live table; no partial per-source apply. */
static void log_levels(FlowChannel channel, const sbb_Frame *frame)
{
    const sbb_SetLogLevels *request = &frame->body.set_log_levels;
    ErrorCode err;
    if (pending.active)
    {
        err = HAL_BUSY;
    }
    else
    {
        err = settings_validate(SETTING_LOG_LEVELS, request->levels.bytes, request->levels.size);
    }
    if (err == ERR_OK)
    {
        err = settings_write(
            SETTING_LOG_LEVELS, request->levels.bytes, request->levels.size, OWNER_FLOW);
    }
    if (err == ERR_OK)
    {
        err = diagnostics_set_levels(request->levels.bytes);
    }
    (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
}

static void factory(FlowChannel channel, const sbb_Frame *frame)
{
    ErrorCode err;
    if (!frame->body.factory_reset.confirm)
    {
        err = SYS_INVALID_VALUE;
    }
    else
    {
        if (pending.active)
        {
            err = HAL_BUSY;
        }
        else
        {
            if (!factory_begin)
            {
                err = SYS_KEY_NOT_ALLOWED;
            }
            else
            {
                err = factory_begin();
            }
        }
    }
    if (err == ERR_OK)
    {
        pending = (SettingsPending){.active = 1,
                                    .factory = 1,
                                    .channel = channel,
                                    .id = frame->request_id,
                                    .epoch = flow_channel_epoch()};
        flow_channel_retire_radio(pending.epoch, pending.id);
    }
    else
    {
        (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
    }
}

ErrorCode settings_flow_init(void)
{
    synchronize();
    memset(&pending, 0, sizeof pending);
    ErrorCode err = flow_channel_register(sbb_Frame_read_setting_tag, read_setting);
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_write_setting_tag, write_setting);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_factory_reset_tag, factory);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_register(sbb_Frame_set_log_levels_tag, log_levels);
    }
    return err;
}

ErrorCode settings_flow_round(void)
{
    if (!pending.active)
    {
        return ERR_OK;
    }
    if (pending.restarting)
    {
        if (flow_channel_is_radio(pending.channel) && flow_channel_epoch() == pending.epoch)
        {
            if (flow_channel_tx_pending(pending.epoch))
            {
                pending.deadline = hal_time_us() + 100000;
                return HAL_BUSY;
            }
            if (hal_time_us() < pending.deadline)
            {
                return HAL_BUSY;
            }
        }
        if (flow_channel_epoch() != pending.epoch || !flow_channel_tx_pending(pending.epoch) ||
            hal_time_us() >= pending.deadline)
        {
            ErrorCode err = hal_restart();
            if (err == ERR_OK)
            {
                pending.active = 0;
            }
            return err;
        }
        return HAL_BUSY;
    }
    if (!pending.done)
    {
        ErrorCode err;
        if (pending.factory)
        {
            err = factory_poll();
        }
        else
        {
            err = hooks[pending.hook].poll();
        }
        if (err == HAL_BUSY)
        {
            return HAL_BUSY;
        }
        if (err == ERR_OK && pending.factory)
        {
            err = settings_factory_reset();
        }
        if (pending.factory)
        {
            factory_finish(err);
        }
        pending.result = err;
        pending.done = 1;
    }
    if (flow_channel_epoch() == pending.epoch &&
        flow_channel_reply_result(pending.channel, pending.id, pending.result, 0) != ERR_OK)
    {
        return HAL_BUSY;
    }
    if (pending.factory)
    {
        flow_channel_retire_radio_finish(pending.epoch, pending.id);
    }
    if (pending.factory && pending.result == ERR_OK)
    {
        pending.restarting = 1;
        pending.deadline = hal_time_us() + 100000;
        return ERR_OK;
    }
    pending.active = 0;
    return pending.result;
}
