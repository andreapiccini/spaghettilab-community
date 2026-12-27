ErrorCode isolated = row_manager_detach_status();
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
ErrorCode lease = runtime_services_registry_close();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
ErrorCode publicationLease = runtime_services_publish_close();
#endif
if (io_access_quiescent() != ERR_OK || device_registry_quiescent() != ERR_OK ||
    meter_quiescent() != ERR_OK || generator_quiescent() != ERR_OK)
{
    isolated = HAL_BUSY;
}
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
if (lease != ERR_OK)
{
    isolated = HAL_BUSY;
}
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
if (publicationLease != ERR_OK)
{
    isolated = HAL_BUSY;
}
#endif
if (isolated != HAL_BUSY)
{
    uint8_t action = pending;
    pending = 0;
    if (isolated != ERR_OK)
    {
        /* Keep both flash slots intact and all VM turns stopped. */
        (void)internal_bus_remove_user_topics();
        (void)interpreter_unload();
        scheduler_program_changed();
        uint8_t old = 255;
        hal_lock(manager.lock);
        if (action == 1 && manager.boot == PROGRAM_BOOT_STOPPED)
        {
            old = manager.active;
            previous_stopped = 1;
        }
        hal_unlock(manager.lock);
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
        (void)runtime_services_registry_open();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        (void)runtime_services_publish_open();
#endif
        uint16_t selectedToken;
        if (action == 1)
        {
            selectedToken = pending_command.arg;
        }
        else
        {
            selectedToken = restore_token;
        }
        emit(PM_FAILED, selectedToken, isolated, 255, old);
    }
    else if (action == 2)
    {
        restoreNow(restore_token, restore_reason, restore_old, restore_kind);
    }
    else
    {
        replay = 1;
        program_runtime_command(&pending_command);
        replay = 0;
    }
}
