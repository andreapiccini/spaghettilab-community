/* Shared ownership engine; included by each storage backend, not a module
 * dependency. Hooks are private Platform code. No application callback. */
#include <stdatomic.h>

enum
{
    FINAL_IDLE,
    FINAL_RESERVED,
    FINAL_RUNNING,
    FINAL_EXECUTING,
    FINAL_DONE,
    FINAL_SYNC,
    FINAL_POLL
};

static atomic_uint finalize_state;
static uint32_t finalize_sequence;
static atomic_uint finalize_token;

static struct
{
    uint32_t token;
    uint16_t key;
    uint16_t length;
    uint8_t slot;
    uint8_t trial;
    uint8_t record[48];
    ErrorCode result;
} finalize_job;

_Static_assert(sizeof finalize_job <= 96, "approved finalization descriptor budget");
static ErrorCode finalizeEnsureWorker(void);
static void finalizeNotify(void);
static void finalizeProgress(void);
static ErrorCode bootSelect(uint8_t slot, uint8_t trial);

static void finalizeExecute(void)
{
    unsigned expected = FINAL_RUNNING;
    if (!atomic_compare_exchange_strong(&finalize_state, &expected, FINAL_EXECUTING))
    {
        return;
    }
    ErrorCode err = hal_kv_set(finalize_job.key, finalize_job.record, finalize_job.length);
    if (err == ERR_OK)
    {
        err = bootSelect(finalize_job.slot, finalize_job.trial);
    }
    finalize_job.result = err;
    atomic_store_explicit(&finalize_state, FINAL_DONE, memory_order_release);
}

ErrorCode hal_boot_finalize_start(uint8_t slot, uint8_t trial, uint16_t key, const uint8_t *record,
                                  uint16_t length, uint32_t *token)
{
    if (slot > 1 || trial > 1 || !record || !length || length > 48 || !token)
    {
        return HAL_INVALID_PARAM;
    }
    if (key == 0x0070)
    {
        return HAL_NOT_SUPPORTED;
    }
    unsigned expected = FINAL_IDLE;
    if (!atomic_compare_exchange_strong(&finalize_state, &expected, FINAL_RESERVED))
    {
        return HAL_BUSY;
    }
    ErrorCode err = finalizeEnsureWorker();
    if (err != ERR_OK)
    {
        atomic_store(&finalize_state, FINAL_IDLE);
        return err;
    }
    if (!++finalize_sequence)
    {
        ++finalize_sequence;
    }
    finalize_job.token = finalize_sequence;
    finalize_job.key = key;
    finalize_job.length = length;
    finalize_job.slot = slot;
    finalize_job.trial = trial;
    memcpy(finalize_job.record, record, length);
    *token = finalize_job.token;
    atomic_store(&finalize_token, *token);
    atomic_store_explicit(&finalize_state, FINAL_RUNNING, memory_order_release);
    finalizeNotify();
    return ERR_OK;
}

ErrorCode hal_boot_finalize_poll(uint32_t token, ErrorCode *result)
{
    if (!result || !token)
    {
        return HAL_INVALID_PARAM;
    }
    unsigned state = atomic_load_explicit(&finalize_state, memory_order_acquire);
    if (state != FINAL_RUNNING && state != FINAL_EXECUTING && state != FINAL_DONE)
    {
        return HAL_UNKNOWN_ID;
    }
    /* Claim the descriptor before reading its non-atomic fields. A concurrent
     * poll cannot consume it and let a new start overwrite the token/result. */
    if (token != atomic_load(&finalize_token))
    {
        return HAL_UNKNOWN_ID;
    }
    if (state == FINAL_RUNNING)
    {
        finalizeProgress();
        state = atomic_load_explicit(&finalize_state, memory_order_acquire);
    }
    if (state == FINAL_RUNNING || state == FINAL_EXECUTING)
    {
        return HAL_BUSY;
    }
    unsigned expected = FINAL_DONE;
    if (!atomic_compare_exchange_strong(&finalize_state, &expected, FINAL_POLL))
    {
        return HAL_BUSY;
    }
    if (token != finalize_job.token)
    {
        atomic_store(&finalize_state, FINAL_DONE);
        return HAL_UNKNOWN_ID;
    }
    *result = finalize_job.result;
    atomic_store_explicit(&finalize_state, FINAL_IDLE, memory_order_release);
    return ERR_OK;
}

ErrorCode hal_boot_slot(uint8_t slot, uint8_t trial)
{
    unsigned expected = FINAL_IDLE;
    if (!atomic_compare_exchange_strong(&finalize_state, &expected, FINAL_SYNC))
    {
        return HAL_BUSY;
    }
    ErrorCode err = bootSelect(slot, trial);
    atomic_store_explicit(&finalize_state, FINAL_IDLE, memory_order_release);
    return err;
}
