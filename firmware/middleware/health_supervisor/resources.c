/** HLT-02: one-second heap/load samples, independent of liveness faults. */
#include <string.h>
#include "resources_private.h"
#include "hal_system.h"
#include "hal_comm.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "decisions.h"
#include "error_codes.h"
static uint32_t capacity[2];
static uint64_t checked_at;
static uint8_t announced[2];
static uint8_t logged[2];
static ErrorCode last_sample_error;
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
static struct
{
    uint64_t last;
    uint32_t sequence;
} cpuProfile;

static void cpuProfileReport(uint64_t now)
{
    uint64_t span = now - cpuProfile.last;
    if (span < 2000000u)
    {
        return;
    }
    cpuProfile.last = now;
    cpuProfile.sequence = (cpuProfile.sequence + 1u) & 0x0fffffffu;
    HalCpuProfileSnapshot snapshot;
    ErrorCode err = hal_cpu_profile_read(&snapshot);
    if (err == ERR_OK && (snapshot.elapsed_us > INT32_MAX || snapshot.idle_us[0] > INT32_MAX ||
                          snapshot.idle_us[1] > INT32_MAX))
    {
        err = HAL_IO;
    }
    int32_t selectedArg1;
    if (err == ERR_OK)
    {
        selectedArg1 = (int32_t)snapshot.elapsed_us;
    }
    else
    {
        if (span <= INT32_MAX)
        {
            selectedArg1 = (int32_t)span;
        }
        else
        {
            selectedArg1 = 0;
        }
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_HEALTH_SUPERVISOR,
                    LOG_MSG_CPU_PROFILE_WINDOW,
                    (int32_t)(cpuProfile.sequence * 4u + 2u),
                    selectedArg1);
    if (err != ERR_OK)
    {
        diagnostics_log(LOG_INFO, LOG_SOURCE_HEALTH_SUPERVISOR, LOG_MSG_CPU_PROFILE_ERROR, err, 0);
    }
    else
    {
        diagnostics_log(LOG_INFO,
                        LOG_SOURCE_HEALTH_SUPERVISOR,
                        LOG_MSG_CPU_PROFILE_IDLE,
                        (int32_t)snapshot.idle_us[0],
                        (int32_t)snapshot.idle_us[1]);
    }
#if !defined(SBB_DIAG_CPU_SKIP_TASKS) || !SBB_DIAG_CPU_SKIP_TASKS
    HalCpuTasksSnapshot tasks;
    ErrorCode taskErr = hal_cpu_tasks_profile_read(&tasks);
    if (taskErr == ERR_OK && tasks.elapsed_us > INT32_MAX)
    {
        taskErr = HAL_IO;
    }
    int32_t selectedArg12;
    if (taskErr == ERR_OK)
    {
        selectedArg12 = (int32_t)tasks.elapsed_us;
    }
    else
    {
        if (span <= INT32_MAX)
        {
            selectedArg12 = (int32_t)span;
        }
        else
        {
            selectedArg12 = 0;
        }
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_HEALTH_SUPERVISOR,
                    LOG_MSG_CPU_PROFILE_WINDOW,
                    (int32_t)(cpuProfile.sequence * 4u + 3u),
                    selectedArg12);
    if (taskErr != ERR_OK)
    {
        diagnostics_log(
            LOG_INFO, LOG_SOURCE_HEALTH_SUPERVISOR, LOG_MSG_CPU_PROFILE_ERROR, taskErr, 1);
    }
    else
    {
        for (unsigned id = 0; id < HAL_CPU_TASK_COUNT; ++id)
        {
            const HalCpuTaskSample *t = &tasks.tasks[id];
            if (t->cpu_us > INT32_MAX)
            {
                diagnostics_log(LOG_INFO,
                                LOG_SOURCE_HEALTH_SUPERVISOR,
                                LOG_MSG_CPU_PROFILE_OVERFLOW,
                                HAL_IO,
                                (int32_t)id);
                break;
            }
            uint32_t meta = id | ((uint32_t)t->state << 8) | ((uint32_t)(t->core + 1) << 16);
            diagnostics_log(LOG_INFO,
                            LOG_SOURCE_HEALTH_SUPERVISOR,
                            LOG_MSG_CPU_PROFILE_TASK,
                            (int32_t)meta,
                            (int32_t)t->cpu_us);
        }
    }
#endif
}
#endif

#if defined(SBB_DIAG_CAN_PROFILE) && SBB_DIAG_CAN_PROFILE
_Static_assert(sizeof(HalCanDiagnostic) <= 64, "CAN diagnostic stack snapshot budget");

static void canProfileReport(void)
{
    HalCanDiagnostic s;
    ErrorCode err = hal_can_diagnostic_read(&s);
    if (err != ERR_OK)
    {
        diagnostics_log(
            LOG_INFO, LOG_SOURCE_HEALTH_SUPERVISOR, LOG_MSG_CAN_PROFILE_STATUS, -1, err);
        return;
    }
    uint32_t errors = (uint32_t)s.tx_errors | ((uint32_t)s.rx_errors << 16);
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_HEALTH_SUPERVISOR,
                    LOG_MSG_CAN_PROFILE_STATUS,
                    s.state,
                    (int32_t)errors);
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_HEALTH_SUPERVISOR,
                    LOG_MSG_CAN_PROFILE_BUS,
                    (int32_t)s.bus_errors,
                    (int32_t)s.error_flags);
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_HEALTH_SUPERVISOR,
                    LOG_MSG_CAN_PROFILE_TX,
                    (int32_t)s.tx_ok,
                    (int32_t)s.tx_failed);
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_HEALTH_SUPERVISOR,
                    LOG_MSG_CAN_PROFILE_RX,
                    (int32_t)s.rx_valid,
                    (int32_t)s.rx_dropped);
}
#endif

static float used(uint32_t available, uint32_t total)
{
    if (!total || available >= total)
    {
        return 0;
    }
    return (float)((uint64_t)(total - available) * 100u) / (float)total;
}

ErrorCode health_resources_init(void)
{
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    cpuProfile.last = hal_time_us();
    cpuProfile.sequence = 0;
#endif
    checked_at = hal_time_us();
    memset(announced, 0, sizeof announced);
    memset(logged, 0, sizeof logged);
    last_sample_error = ERR_OK;
    ErrorCode err = hal_memory_total(&capacity[0], &capacity[1]);
    if (err == ERR_OK && !capacity[0])
    {
        err = HAL_IO;
    }
    if (err == ERR_OK)
    {
        uint8_t initial;
        err = hal_cpu_load(&initial);
    }
    return err;
}

static uint8_t tier(float percent)
{
    if (percent > D59_HEALTH_ERROR_PCT)
    {
        return 2;
    }
    else
    {
        if (percent > D59_HEALTH_WARNING_PCT)
        {
            return 1;
        }
        else
        {
            return 0;
        }
    }
}

static ErrorCode report(unsigned resource, float percent, unsigned pool)
{
    uint8_t level = tier(percent);
    uint16_t code;
    if (resource)
    {
        code = LOG_MSG_CPU_PRESSURE;
    }
    else
    {
        if (level == 2)
        {
            code = SYS_OUT_OF_MEMORY;
        }
        else
        {
            code = LOG_MSG_MEMORY_PRESSURE;
        }
    }
    int32_t value = (int32_t)percent;
    if (percent > (float)value)
    {
        ++value;
    }
    if (level != logged[resource])
    {
        LogLevel selectedLevel;
        if (level == 2)
        {
            selectedLevel = LOG_ERROR;
        }
        else
        {
            if (level == 1)
            {
                selectedLevel = LOG_WARNING;
            }
            else
            {
                selectedLevel = LOG_INFO;
            }
        }
        diagnostics_log(selectedLevel, LOG_SOURCE_HEALTH_SUPERVISOR, code, value, (int32_t)pool);
        logged[resource] = level;
    }
    if (level == announced[resource])
    {
        return ERR_OK;
    }
    /* Published contract: little-endian code u16, percentage i32; exactly 6 B.
     * Recovery uses the pressure-message id and a value <=80. */
    uint8_t event[6] = {
        (uint8_t)code,
        (uint8_t)(code >> 8),
    };

    for (unsigned i = 0; i < 4; ++i)
    {
        event[2 + i] = (uint8_t)((uint32_t)value >> (8 * i));
    }
    ErrorCode err = internal_bus_publish(
        TOPIC_HEALTH_WARNING, LOG_SOURCE_HEALTH_SUPERVISOR, event, sizeof event);
    if (err == ERR_OK)
    {
        announced[resource] = level;
    }
    return err;
}

ErrorCode health_resources_round(void)
{
    uint64_t now = hal_time_us();
    if (now - checked_at < 1000000)
    {
        return ERR_OK;
    }
    checked_at = now;
    uint32_t available[2];
    uint8_t cpu;
    ErrorCode err = hal_memory_free(&available[0], &available[1]);
    if (err == ERR_OK)
    {
        err = hal_cpu_load(&cpu);
    }
    if (err != ERR_OK)
    {
        if (err != last_sample_error)
        {
            diagnostics_log(LOG_WARNING, LOG_SOURCE_HEALTH_SUPERVISOR, err, 0, 0);
        }
        last_sample_error = err;
        return err;
    }
    last_sample_error = ERR_OK;
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    cpuProfileReport(now);
#endif
#if defined(SBB_DIAG_CAN_PROFILE) && SBB_DIAG_CAN_PROFILE
    canProfileReport();
#endif
    float a = used(available[0], capacity[0]);
    float b = used(available[1], capacity[1]);
    unsigned pool = b > a;
    float memory;
    if (pool)
    {
        memory = b;
    }
    else
    {
        memory = a;
    }
    float load;
    if (cpu > 100)
    {
        load = 100;
    }
    else
    {
        load = (float)cpu;
    }
    /* The worst heap controls the memory signal; spare PSRAM cannot conceal
     * exhausted internal memory needed by DMA, task stacks and the SDK. */
    ErrorCode result = internal_bus_publish(
        TOPIC_MEMORY_USED, LOG_SOURCE_HEALTH_SUPERVISOR, (const uint8_t *)&memory, sizeof memory);
    err = internal_bus_publish(
        TOPIC_CPU_LOAD, LOG_SOURCE_HEALTH_SUPERVISOR, (const uint8_t *)&load, sizeof load);
    if (result == ERR_OK)
    {
        result = err;
    }
    err = report(0, memory, pool);
    if (result == ERR_OK)
    {
        result = err;
    }
    err = report(1, load, 0);
    if (result == ERR_OK)
    {
        result = err;
    }
    if (memory > D59_HEALTH_ERROR_PCT)
    {
        return SYS_OUT_OF_MEMORY;
    }
    else
    {
        return result;
    }
}
