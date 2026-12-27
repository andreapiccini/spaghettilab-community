/* DBG-01: compare the production dispatcher with its identical no-debug loop.
 * Include the unmodified production translation unit solely in this isolated
 * test executable to expose its static run_fast baseline. No firmware API or
 * production conditional is added. Default CTest checks exact work/state;
 * --measure additionally enforces the original <1% host CPU-time comparison.
 * This does not measure ESP timing or a physical MCU resource margin.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "test_support.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "debug_stress_sbp.h"
#include "../../app/interpreter/interpreter.c"
#define INSTRUCTIONS 1000000u
#define SAMPLES 21u
typedef ErrorCode (*Turn)(uint8_t, TurnResult *);
static unsigned hooks;

static void countHook(uint8_t pt, uint32_t pc, uint8_t id)
{
    (void)pt;
    (void)pc;
    (void)id;
    hooks++;
}

static int clockNs(uint64_t *value)
{
    struct timespec t;
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t))
    {
        return 0;
    }
    *value = (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
    return 1;
}

static int run(Turn fn, uint64_t *ns, ProtothreadContext *snapshot)
{
    if (interpreter_reset_context(0) != ERR_OK || vm_debug_active)
    {
        return 0;
    }
    uint64_t before;
    uint64_t after;
    if (!clockNs(&before))
    {
        return 0;
    }
    uint32_t count = 0;

    while (count < INSTRUCTIONS)
    {
        TurnResult result;
        if (fn(0, &result) != ERR_OK || result != TURN_READY)
        {
            return 0;
        }
        if (!contexts[0].instr_count || contexts[0].instr_count > INSTRUCTIONS - count)
        {
            return 0;
        }
        count += contexts[0].instr_count;
    }
    if (!clockNs(&after) || after <= before || hooks || vm_debug_active)
    {
        return 0;
    }
    *ns = after - before;
    *snapshot = contexts[0];
    return count == INSTRUCTIONS;
}

static int cmp(const void *a, const void *b)
{
    double x = *(const double *)a;
    double y = *(const double *)b;
    return (x > y) - (x < y);
}

int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--measure")))
    {
        return 64;
    }
    test_reset_all();
    if (diagnostics_init(0) != ERR_OK || internal_bus_init() != ERR_OK ||
        interpreter_init() != ERR_OK ||
        interpreter_load(debug_stress_sbp, sizeof debug_stress_sbp) != ERR_OK ||
        interpreter_set_debug_hook(countHook) != ERR_OK)
    {
        return 1;
    }
    ProtothreadContext base;
    ProtothreadContext actual;
    uint64_t b;
    uint64_t a;
    if (!run(run_fast, &b, &base) || !run(interpreter_run_turn, &a, &actual) ||
        memcmp(&base, &actual, sizeof base))
    {
        return 2;
    }
    if (argc == 1)
    {
        puts(
            "Exactly 1000000 instructions per path; empty debug/hook inactive; final states identical. Timing not asserted by CTest.");
        return 0;
    }
    double deltas[SAMPLES];
    puts(
        "{\"instructions_per_sample_per_path\":1000000,\"clock\":\"process_cpu_ns\",\"baseline\":\"production run_fast\",\"candidate\":\"production interpreter_run_turn with empty debug\",\"pairs\":[");

    for (unsigned i = 0; i < SAMPLES; i++)
    {
        int ok;
        if (i & 1)
        {
            ok = (run(interpreter_run_turn, &a, &actual) && run(run_fast, &b, &base));
        }
        else
        {
            ok = (run(run_fast, &b, &base) && run(interpreter_run_turn, &a, &actual));
        }
        if (!ok || memcmp(&base, &actual, sizeof base))
        {
            return 3;
        }
        deltas[i] = 100.0 * ((double)a / (double)b - 1.0);
        const char *selectedText;
        if (i)
        {
            selectedText = ",\n";
        }
        else
        {
            selectedText = "";
        }
        printf("%s{\"baseline_ns\":%llu,\"dispatch_ns\":%llu,\"delta_percent\":%.9f}",
               selectedText,
               (unsigned long long)b,
               (unsigned long long)a,
               deltas[i]);
    }
    qsort(deltas, SAMPLES, sizeof deltas[0], cmp);
    double median = deltas[SAMPLES / 2];
    unsigned passed = median > -1.0 && median < 1.0;
    const char *selectedText2;
    if (passed)
    {
        selectedText2 = "true";
    }
    else
    {
        selectedText2 = "false";
    }
    printf(
        "\n],\"median_paired_delta_percent\":%.9f,\"absolute_delta_below_one_percent\":%s,\"physical_esp_timing_proven\":false}\n",
        median,
        selectedText2);
    if (passed)
    {
        return 0;
    }
    else
    {
        return 4;
    }
}
