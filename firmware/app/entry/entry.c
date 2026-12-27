/**
 * @file entry.c
 * @brief Firmware start-up.
 *
 * Backlog: FND-01 (empty), FND-05 (version line), CTX-01 (contexts),
 *          LOG-01 (log initialised first), BUS-01 (internal bus), VM-01
 *          (big buffer zone).
 * Start-up order: manual 6 "sequenze_7_sistema".
 */
#include "entry.h"
#include "health_supervisor.h"
#include "hal_system.h"
#include "error_codes.h"
#include "hal_pin.h"
#include "hal_analog.h"

#include <stdio.h>

#include "contexts.h"
#include "diagnostics.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "interpreter.h"
#include "scheduler.h"
#include "demo.h"
#include "topology_discovery.h"
#ifdef SBB_DEMO_PACKAGE
#include "demo_package_sbp.h"
#endif

#ifndef FW_VERSION
#define FW_VERSION "0.0.0"
#endif

typedef struct
{
    const uint8_t *package;
    uint32_t size;
    const DeviceDescription *devices;
    uint8_t count;
    uint64_t board;
} LocalFixture;

static ErrorCode prepareFixture(void *argument)
{
    LocalFixture *fixture = argument;
    /* TOP-02: fixture metadata is a default only. A committed topology remains
       authoritative even when booting a compiled-in/local test package. */
    ErrorCode err;
    if (topology_discovery_has_saved())
    {
        err = ERR_OK;
    }
    else
    {
        err = device_registry_build(fixture->devices, fixture->count, fixture->board);
    }
#if defined(SBB_DEMO_PACKAGE) || !defined(ESP_PLATFORM)
    if (err == ERR_OK && fixture->package)
    {
        err = demoPrepare(fixture->package, fixture->size);
        if (err == ERR_OK)
        {
            err = scheduler_start_all();
        }
    }
#endif
    return err;
}

/* Backlog: FND-05, CTX-01. Prints the version, initialises the modules,
 * creates queues, timers and contexts, then returns. */
static void start(const uint8_t *demo, uint32_t demoSize, const DeviceDescription *devices,
                  uint8_t count, uint64_t board)
{
    /* Also arm in the common entry for PC/embedded fixture callers. The
     * platform entry may have armed it already; start never extends it. */
    if (hal_boot_guard_start(30000) != ERR_OK)
    {
        (void)hal_safety_output_inhibit();
        (void)hal_restart();
        return;
    }
    /* Cut MCU-controlled outputs before log/VM allocation can fail. The
     * hardware check repeats and verifies the gate/matrix work later. */
    (void)hal_signal_write(SIGNAL_VPORT_EN, 0);
    (void)hal_analog_write(SIGNAL_GEN_PWM, 0);

    for (RowId row = 0; row < 16; ++row)
    {
        (void)hal_pin_mode(row, PIN_INPUT);
    }
    printf("backbone firmware %s\n", FW_VERSION);
    /* Module _init calls in the order of sequenze_7_sistema, added by the
     * tickets that fill the modules. The log comes first (LOG-01) so every
     * later step can write to it. LOG-02 also archives the previous crash. */
    ErrorCode err = health_supervisor_init();
    if (err == ERR_OK)
    {
        err = diagnostics_boot_init();
    }
    if (err != ERR_OK)
    {
        printf("diagnostics_init failed 0x%04X\n", (unsigned)err);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_init(); /* BUS-01: system topics */
        if (err != ERR_OK)
        {
            printf("internal_bus_init failed 0x%04X\n", (unsigned)err);
        }
    }
    if (err == ERR_OK)
    {
        /* VM-01: big buffers live in external memory (D82). */
        void *big = NULL;
        err = hal_big_alloc(VM_BIG_BUFFER_BYTES, &big);
        if (err == ERR_OK)
        {
            err = interpreter_init();
            (void)interpreter_set_big_zone(big, VM_BIG_BUFFER_BYTES);
        }
        if (err != ERR_OK)
        {
            printf("interpreter start failed 0x%04X\n", (unsigned)err);
        }
    }
    LocalFixture fixture = {demo, demoSize, devices, count, board};
    if (err == ERR_OK)
    {
        ErrorCode (*selectedPrepare)(void *);
        if (demo || count)
        {
            selectedPrepare = prepareFixture;
        }
        else
        {
            selectedPrepare = NULL;
        }
        err = contexts_start(demo == NULL, selectedPrepare, &fixture);
    }
    if (err != ERR_OK)
    {
        printf("contexts_start failed 0x%04X\n", (unsigned)err);
        (void)health_supervisor_force_restart(err, PART_SYSTEM);
    }
}

void firmware_start(void)
{
#ifdef SBB_DEMO_PACKAGE
#ifdef SBB_DEMO_TOPOLOGY
    extern const DeviceDescription sbb_demo_topology[];
    extern const uint8_t sbb_demo_topology_count;
    start(demo_package_sbp, sizeof demo_package_sbp, sbb_demo_topology, sbb_demo_topology_count, 0);
#else
    start(demo_package_sbp, sizeof demo_package_sbp, NULL, 0, 0);
#endif
#else
    start(NULL, 0, NULL, 0, 0);
#endif
}

void firmware_start_package(const uint8_t *package, uint32_t size)
{
    start(package, size, NULL, 0, 0);
}

void firmware_start_fixture(const uint8_t *package, uint32_t size, const DeviceDescription *devices,
                            uint8_t count, uint64_t board)
{
    start(package, size, devices, count, board);
}
