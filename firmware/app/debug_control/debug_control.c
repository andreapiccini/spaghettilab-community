/** Runtime-owned Flow debugging. Backlog: DBG-01..05; D19/D85.
 * Comm only copies commands. VM mutation and frozen variable snapshots happen
 * at Runtime boundaries. Explicit variable pages fit one 600-byte packet. */
#include <stdatomic.h>
#include <string.h>
#include "debug_control.h"
#include "debug_private.h"
#include "interpreter.h"
#include "scheduler.h"
#include "flow_channel.h"
#include "internal_bus.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
#include "runtime_services.h"
#endif
typedef struct
{
    uint32_t id;
    uint32_t epoch;
    uint32_t program;
    uint32_t vm;
    FlowChannel channel;
    uint8_t kind;
    sbb_Breakpoint point;
    sbb_Watchpoint watch;
    sbb_ReadVariables variables;
    uint32_t arg;
} Command;

static uint8_t reconfiguring;

static struct
{
    HalQueue *commands;
    InterpreterVariables *variables;
    atomic_uchar claimed;
    atomic_uchar triggerPending;
    atomic_uint disconnect;
    uint32_t epoch;
    uint32_t program;
    uint32_t vm;
    uint32_t observedDisconnect;
    uint32_t notices;
    uint16_t allocated;
    uint32_t stopSerial;
    uint32_t sequences[MAX_PROTOTHREADS];
    uint32_t positions[MAX_PROTOTHREADS];
    uint8_t reasons[MAX_PROTOTHREADS];
    Command reply;
    ErrorCode result;
    uint32_t position;
    uint8_t replying;
    uint8_t replyVariables;
    uint32_t replyWatch;
    uint32_t replyWatchGeneration;
    uint32_t snapshot;
    uint32_t serial;
    uint32_t snapshotPt;
} debug;

static void link_changed(uint8_t linked)
{
    if (!linked)
    {
        atomic_fetch_add(&debug.disconnect, 1);
        (void)debug_schedule_boundary();
    }
    else
    {
        scheduler_on_event(
            0); /* Entry polls debug before VM turns; no command-slot consumed by Hello. */
    }
}

static void stopped(uint8_t pt, uint32_t pc, uint8_t id)
{
    if (++debug.stopSerial == 0)
    {
        ++debug.stopSerial;
    }
    debug.sequences[pt] = debug.stopSerial;
    debug.positions[pt] = pc;
    debug.notices |= 1u << pt;
    if (id == DEBUG_HOOK_STEP)
    {
        debug.reasons[pt] = 1;
    }
    else
    {
        if (id == DEBUG_HOOK_PAUSE)
        {
            debug.reasons[pt] = 2;
        }
        else
        {
            if (id == DEBUG_HOOK_WATCH)
            {
                debug.reasons[pt] = 3;
            }
            else
            {
                debug.reasons[pt] = 0;
            }
        }
    }
}

static void runtimeBoundary(void)
{
    atomic_store(&debug.triggerPending, 0);
    (void)debug_control_round();
}

ErrorCode debug_schedule_boundary(void)
{
    ErrorCode err = ERR_OK;
    if (!atomic_exchange(&debug.triggerPending, 1))
    {
        const RuntimeCommand trigger = {.kind = CMD_DEBUG};
        err = scheduler_post_command(&trigger);
        if (err != ERR_OK)
        {
            atomic_store(&debug.triggerPending, 0);
        }
    }
    scheduler_on_event(0);
    return err;
}

static void receive(FlowChannel channel, const sbb_Frame *frame)
{
    ErrorCode err = ERR_OK;
    unsigned char empty = 0;
    if ((unsigned)channel >= CHANNEL_COUNT || !frame->request_id)
    {
        err = COM_INVALID_MESSAGE;
    }
    else if (!atomic_compare_exchange_strong(&debug.claimed, &empty, 1))
    {
        err = HAL_BUSY;
    }
    else
    {
        Command command = {.id = frame->request_id,
                           .epoch = flow_channel_epoch(),
                           .program = internal_bus_program_epoch(),
                           .vm = interpreter_program_epoch(),
                           .channel = channel,
                           .kind = (uint8_t)frame->which_body};
        switch (frame->which_body)
        {
            case sbb_Frame_breakpoint_tag:
                command.point = frame->body.breakpoint;
                break;
            case sbb_Frame_watchpoint_tag:
                command.watch = frame->body.watchpoint;
                break;
            case sbb_Frame_remove_breakpoint_tag:
                command.arg = frame->body.remove_breakpoint.id;
                break;
            case sbb_Frame_step_tag:
                command.arg = frame->body.step.protothread;
                break;
            case sbb_Frame_resume_tag:
                command.arg = frame->body.resume.protothread;
                break;
            case sbb_Frame_pause_tag:
                command.arg = frame->body.pause.protothread;
                break;
            case sbb_Frame_read_variables_tag:
                command.variables = frame->body.read_variables;
                break;
            default:
                err = COM_INVALID_MESSAGE;
                break;
        }
        /* Coalesce scheduler triggers; the copied payload stays in our
         * mailbox because RuntimeCommand deliberately contains no pointers.
         * Enqueue the wake before publishing a payload, so a full scheduler
         * queue cannot leave an error-replied command with later side effects.
         * Entry also polls: an early wake before payload copy cannot lose it. */
        if (err == ERR_OK)
        {
            err = debug_schedule_boundary();
        }
        if (err == ERR_OK)
        {
            err = hal_queue_send(debug.commands, &command);
        }
        if (err != ERR_OK)
        {
            atomic_store(&debug.claimed, 0);
        }
        else
        {
            scheduler_on_event(0);
        }
    }
    if (err != ERR_OK)
    {
        (void)flow_channel_reply_result(channel, frame->request_id, err, 0);
    }
}

ErrorCode debug_control_init(void)
{
    reconfiguring = 0;
    memset(&debug, 0, sizeof debug);
    debug.epoch = flow_channel_epoch();
    debug.program = internal_bus_program_epoch();
    debug.vm = interpreter_program_epoch();
    ErrorCode err = hal_queue_create(1, sizeof(Command), &debug.commands);
    if (err == ERR_OK)
    {
        err = hal_big_alloc(sizeof *debug.variables, (void **)&debug.variables);
    }
    if (err == ERR_OK)
    {
        err = interpreter_set_debug_hook(stopped);
    }
    if (err == ERR_OK)
    {
        err = debug_watch_init();
    }
    const uint16_t tags[] = {
        sbb_Frame_breakpoint_tag,
        sbb_Frame_remove_breakpoint_tag,
        sbb_Frame_watchpoint_tag,
        sbb_Frame_step_tag,
        sbb_Frame_resume_tag,
        sbb_Frame_pause_tag,
        sbb_Frame_read_variables_tag,
    };

    for (unsigned i = 0; err == ERR_OK && i < sizeof tags / sizeof *tags; i++)
    {
        err = flow_channel_register(tags[i], receive);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_on_link(link_changed);
    }
    if (err == ERR_OK)
    {
        scheduler_set_debug_handler(runtimeBoundary);
    }
    return err;
}

static ErrorCode variables(const sbb_ReadVariables *request)
{
    if (request->protothread >= MAX_PROTOTHREADS)
    {
        return DBG_INVALID_POSITION;
    }
    if (request->count > 32 || request->offset > VM_GLOBALS ||
        (!request->snapshot && request->offset))
    {
        return SYS_INVALID_VALUE;
    }
    if (!request->snapshot)
    {
        ErrorCode err = interpreter_debug_snapshot((uint8_t)request->protothread, debug.variables);
        if (err != ERR_OK)
        {
            return err;
        }
        if (++debug.serial == 0)
        {
            ++debug.serial;
        }
        debug.snapshot = debug.serial;
        debug.snapshotPt = request->protothread;
    }
    else if (request->snapshot != debug.snapshot || request->protothread != debug.snapshotPt)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    debug.replyVariables = 1;
    return ERR_OK;
}

static ErrorCode execute(const Command *command, uint32_t *position)
{
    debug.replyVariables = 0;
    debug.replyWatch = debug.replyWatchGeneration = 0;
    if (reconfiguring)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (command->program != debug.program || command->vm != debug.vm)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (command->kind == sbb_Frame_watchpoint_tag)
    {
        ErrorCode err = debug_watch_add(&command->watch,
                                        command->epoch,
                                        command->program,
                                        command->vm,
                                        position,
                                        &debug.replyWatchGeneration);
        if (err == ERR_OK)
        {
            debug.replyWatch = *position;
        }
        return err;
    }
    if (command->kind == sbb_Frame_read_variables_tag)
    {
        return variables(&command->variables);
    }
    if (command->kind == sbb_Frame_step_tag || command->kind == sbb_Frame_resume_tag ||
        command->kind == sbb_Frame_pause_tag)
    {
        if (command->arg >= MAX_PROTOTHREADS)
        {
            return DBG_INVALID_POSITION;
        }
        *position = debug.stopSerial; /* fence before a possible immediate Pause hook */
        DebugCommand control;
        if (command->kind == sbb_Frame_step_tag)
        {
            control = DEBUG_STEP;
        }
        else
        {
            if (command->kind == sbb_Frame_resume_tag)
            {
                control = DEBUG_RESUME;
            }
            else
            {
                control = DEBUG_PAUSE;
            }
        }
        ErrorCode err = interpreter_debug_control((uint8_t)command->arg, control);
        if (err == ERR_OK && control != DEBUG_PAUSE)
        {
            debug.notices &= ~(1u << command->arg);
        }
        return err;
    }
    if (command->kind == sbb_Frame_remove_breakpoint_tag)
    {
        if (command->arg >= 16)
        {
            return debug_watch_remove(command->arg);
        }
        if (command->arg >= 16 || !(debug.allocated & (1u << command->arg)))
        {
            return DBG_INVALID_POSITION;
        }
        ErrorCode err = interpreter_remove_breakpoint((uint8_t)command->arg);
        if (err == ERR_OK)
        {
            debug.allocated &= (uint16_t)~(1u << command->arg);
        }
        return err;
    }
    const sbb_Breakpoint *request = &command->point;
    if (request->protothread >= MAX_PROTOTHREADS ||
        interpreter_is_instruction_start((uint8_t)request->protothread, request->position) !=
            ERR_OK)
    {
        return DBG_INVALID_POSITION;
    }
    if (request->count > UINT16_MAX || request->condition.size > 64)
    {
        return DBG_INVALID_CONDITION;
    }
    unsigned id = 0;

    while (id < 16 && (debug.allocated & (1u << id)))
    {
        ++id;
    }
    if (id == 16)
    {
        return DBG_TOO_MANY;
    }
    Breakpoint point = {.id = (uint8_t)id,
                        .protothread = (uint8_t)request->protothread,
                        .pc = request->position,
                        .count_target = (uint16_t)request->count,
                        .condition_len = (uint8_t)request->condition.size,
                        .log_only = request->log_only};
    memcpy(point.condition, request->condition.bytes, request->condition.size);
    ErrorCode err = interpreter_set_breakpoint(&point);
    if (err == ERR_OK)
    {
        debug.allocated |= (uint16_t)(1u << id);
        *position = id;
    }
    return err;
}

static void makeReply(sbb_Frame *tx)
{
    tx->request_id = debug.reply.id;
    if (!debug.replyVariables)
    {
        tx->which_body = sbb_Frame_result_tag;
        tx->body.result.ok = debug.result == ERR_OK;
        tx->body.result.error = debug.result;
        tx->body.result.position = debug.position;
        tx->body.result.watchpoint = debug.replyWatch;
        tx->body.result.watch_generation = debug.replyWatchGeneration;
        return;
    }
    tx->which_body = sbb_Frame_variables_tag;
    sbb_Variables *out = &tx->body.variables;
    const InterpreterVariables *in = debug.variables;
    out->snapshot = debug.snapshot;
    out->protothread = debug.snapshotPt;
    out->position = in->pc;
    out->state = in->state;
    out->error_code = in->error;
    out->error_position = in->error_pc;
    out->debug_flags = in->debug_flags;
    out->stack_count = in->sp;
    memcpy(out->stack, in->stack, in->sp * sizeof *in->stack);
    out->locals_count = VM_LOCALS;
    memcpy(out->locals, in->locals, sizeof in->locals);
    out->total_globals = VM_GLOBALS;
    out->offset = debug.reply.variables.offset;
    unsigned count;
    if (debug.reply.variables.count)
    {
        count = debug.reply.variables.count;
    }
    else
    {
        count = 32;
    }
    if (count > VM_GLOBALS - out->offset)
    {
        count = VM_GLOBALS - out->offset;
    }
    out->globals_count = count;
    memcpy(out->globals, in->globals + out->offset, count * sizeof *in->globals);
    out->next_offset = out->offset + count;
    out->last = out->next_offset == VM_GLOBALS;
}

/* DBG-05: Runtime owns cleanup just as it owns pause/Step. Do not turn real
 * WAITING/terminal states into READY or release an unrelated global pause.
 * Session epochs discard deferred mailbox/reply/stop traffic below; watch
 * generations invalidate already queued pause commands and owned captures. */
static void clearSessionDebug(void)
{
    interpreter_clear_debug();
    debug_watch_clear();
    debug.allocated = 0;
    debug.notices = 0;
    debug.snapshot = 0;
    memset(debug.variables, 0, sizeof *debug.variables);
}

ErrorCode debug_control_round(void)
{
    if (!debug.commands)
    {
        return ERR_OK;
    }
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    scheduler_poll_async_services();
    if (runtime_services_publish_pending())
    {
        return ERR_OK;
    }
#endif
#if (defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A) ||         \
    (defined(SBB_EXPERIMENT_DEBUG_EMPTY_GUARD) && SBB_EXPERIMENT_DEBUG_EMPTY_GUARD)
    if (debug_control_runtime_idle())
    {
        return ERR_OK;
    }
#endif
    uint32_t epoch = flow_channel_epoch();
    uint32_t program = internal_bus_program_epoch();
    uint32_t vm = interpreter_program_epoch();
    uint32_t disconnect = atomic_load(&debug.disconnect);
    if (epoch != debug.epoch || program != debug.program || vm != debug.vm ||
        disconnect != debug.observedDisconnect)
    {
        clearSessionDebug();
        debug.epoch = epoch;
        debug.program = program;
        debug.vm = vm;
        debug.observedDisconnect = disconnect;
        if (debug.replying && (debug.reply.program != program || debug.reply.vm != vm))
        {
            debug.result = PRG_STATE_NOT_ALLOWED;
            debug.replyVariables = 0;
        }
    }
    if (!debug.replying)
    {
        Command command;
        if (hal_queue_receive(debug.commands, &command, 0) == ERR_OK)
        {
            if (command.epoch != epoch)
            {
                atomic_store(&debug.claimed, 0);
            }
            else
            {
                debug.reply = command;
                debug.position = 0;
                debug.result = execute(&command, &debug.position);
                debug.replying = 1;
            }
        }
    }
    if (debug.replying)
    {
        ErrorCode sent = ERR_OK;
        if (debug.reply.epoch == epoch)
        {
            sbb_Frame *tx = flow_channel_frame_acquire();
            if (!tx)
            {
                return ERR_OK;
            }
            makeReply(tx);
            sent = flow_channel_send_acquired(
                debug.reply.channel, PRIORITY_REPLY, debug.reply.epoch, 0);
        }
        if (sent == ERR_OK)
        {
            debug.replying = 0;
            atomic_store(&debug.claimed, 0);
        }
        else
        {
            return ERR_OK;
        }
    }
    debug_watch_round();

    for (unsigned pt = 0; pt < MAX_PROTOTHREADS; pt++)
    {
        if (debug.notices & (1u << pt))
        {
            uint8_t pending_stop;
            uint8_t delivered;
            if (flow_channel_stop_state(
                    (uint8_t)pt, epoch, debug.sequences[pt], &pending_stop, &delivered) != ERR_OK)
            {
                break;
            }
            if (delivered)
            {
                debug.notices &= ~(1u << pt);
                continue;
            }
            if (pending_stop)
            {
                continue;
            }
            sbb_Frame *tx = flow_channel_frame_acquire();
            if (!tx)
            {
                break;
            }
            tx->which_body = sbb_Frame_stopped_at_tag;
            tx->body.stopped_at.protothread = pt;
            tx->body.stopped_at.position = debug.positions[pt];
            tx->body.stopped_at.reason = debug.reasons[pt];
            tx->body.stopped_at.sequence = debug.sequences[pt];
            if (flow_channel_send_acquired(CHANNEL_USB, PRIORITY_STOPPED, epoch, 0) != ERR_OK)
            {
                break;
            }
        }
    }
    return ERR_OK;
}

void debug_control_reconfigure(uint8_t entering)
{
    reconfiguring = entering != 0;
    if (entering && debug.commands)
    {
        clearSessionDebug();
        if (debug.replying)
        {
            debug.result = PRG_STATE_NOT_ALLOWED;
            debug.replyVariables = 0;
        }
    }
}

uint8_t debug_control_runtime_idle(void)
{
    if (!debug.commands || reconfiguring || atomic_load(&debug.claimed) ||
        atomic_load(&debug.triggerPending) || debug.replying || debug.notices || debug.allocated ||
        debug.snapshot)
    {
        return 0;
    }
    return debug.observedDisconnect == atomic_load(&debug.disconnect) &&
           debug.epoch == flow_channel_epoch() && debug.program == internal_bus_program_epoch() &&
           debug.vm == interpreter_program_epoch() && debug_watch_runtime_idle();
}
