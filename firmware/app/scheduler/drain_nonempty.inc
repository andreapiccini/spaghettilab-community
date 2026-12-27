/* Shared unchanged body; diagnostic-only split preserves FIFO/token rules. */
SchedulerQueuedCommand item;
/* Bound work even if producers continuously enqueue new commands. */
unsigned drained = 0;

for (; drained < 16 && hal_queue_receive(commands, &item, 0) == ERR_OK; drained++)
{
    ErrorCode err;
    if (item.command.kind == CMD_PAUSE_ALL && item.command.pt == 0xff && debug_pause_handler)
    {
        debug_pause_handler(item.command.arg, item.command.value);
        err = ERR_OK;
    }
    else if (item.command.kind == CMD_DEBUG && debug_handler)
    {
        debug_handler();
        err = ERR_OK;
    }
    else if (item.command.kind > CMD_DEBUG)
    {
        if (command_handler)
        {
            err = ERR_OK;
        }
        else
        {
            err = PRG_STATE_NOT_ALLOWED;
        }
        if (command_handler)
        {
            command_handler(&item.command);
        }
    }
    else
    {
        err = execute((SchedulerCommand)item.command.kind);
    }
    if (item.reply != NULL)
    {
        item.reply(item.token, err);
    }
}
#if defined(SBB_EXPERIMENT_SCHEDULER_COMMAND_EMPTY_HINT) &&                                        \
    SBB_EXPERIMENT_SCHEDULER_COMMAND_EMPTY_HINT
/* A full drain may leave concurrently queued work. One conservative
 * extra empty probe is preferable to forgetting a published command. */
if (drained == 16)
{
    atomic_store_explicit(&deadline_commands_pending, 1, memory_order_release);
}
#endif
