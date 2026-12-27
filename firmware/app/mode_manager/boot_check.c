/** SYS-02: no application context exists yet. The HAL worker still owns its
 * jobs. All borrowed storage persists even when a deadline expires. */
#include <string.h>
#include "mode_manager_private.h"
#include "hal_platform_services.h"
#include "hal_bus.h"
#include "hal_rows.h"
#include "hal_pin.h"
#include "hal_analog.h"
#include "hal_system.h"
#include "settings.h"
#include "error_codes.h"
#include "system_tables.h"
#define CHECK_TIMEOUT_US 100000u

static struct
{
    HalQueue *queue;
    uint8_t reg;
    uint8_t rx[2];
    uint8_t abandoned;
    GateState gates;
    uint16_t operation;
} probe;

ErrorCode mode_manager_hardware_init(void)
{
    memset(&probe, 0, sizeof probe);
    ErrorCode err = hal_matrix_presence_set(MATRIX_UNKNOWN);
    if (err != ERR_OK)
    {
        return err;
    }
    return hal_queue_create(1, sizeof(HalCompletion), &probe.queue);
}

static Completion completion(void)
{
    ++probe.operation;
    return (Completion){probe.queue,
                        (uint16_t)(0x8000u | (LOG_SOURCE_MODE_MANAGER << 8) | probe.operation)};
}

static ErrorCode wait(Completion done, uint8_t expected_length)
{
    HalCompletion event;
    ErrorCode err = hal_queue_wait_startup(done.queue, &event, CHECK_TIMEOUT_US);
    if (err != ERR_OK)
    {
        probe.abandoned = 1;
        return err;
    }
    if (event.operation_id != done.operation_id)
    {
        probe.abandoned = 1;
        return HAL_IO;
    }
    if (event.status != ERR_OK)
    {
        return event.status;
    }
    if (event.length != expected_length)
    {
        return HAL_IO;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode mode_manager_hardware_check(uint8_t *failedAddress)
{
    if (!failedAddress || !probe.queue || probe.abandoned)
    {
        return HAL_INVALID_PARAM;
    }
    *failedAddress = 0;
    ErrorCode err = hal_signal_write(SIGNAL_VPORT_EN, 0);
    if (err == ERR_OK)
    {
        err = hal_analog_write(SIGNAL_GEN_PWM, 0);
    }

    for (RowId row = 0; err == ERR_OK && row < 16; ++row)
    {
        err = hal_pin_mode(row, PIN_INPUT);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    const uint8_t addresses[] = {
        0x40,
        0x20,
        0x22,
    };

    for (unsigned i = 0; i < sizeof addresses; ++i)
    {
        *failedAddress = addresses[i];
        Completion done = completion();
        probe.reg = 0;
        memset(probe.rx, 0, sizeof probe.rx);
        err = hal_bus_transfer(BUS_I2C_INTERNAL, addresses[i], &probe.reg, 1, probe.rx, 1, done);
        if (err == ERR_OK)
        {
            err = wait(done, 1);
        }
        if (err != ERR_OK)
        {
            return err;
        }
    }
    /* U77 exclusively controls CH446. User-confirmed assembly rule: either
     * both are fitted or neither. Only an explicit NACK means optional absent;
     * timeout/bus/length/correlation faults retain the normal Recovery path.
     */
    *failedAddress = 0x21;
    Completion optionalDone = completion();
    err = hal_bus_probe(BUS_I2C_INTERNAL, 0x21, optionalDone);
    if (err == ERR_OK)
    {
        err = wait(optionalDone, 0);
    }
    if (err != ERR_OK && err != HAL_NO_ACK)
    {
        return err;
    }
    MatrixPresence selectedPresence;
    if (err == HAL_NO_ACK)
    {
        selectedPresence = MATRIX_ABSENT;
    }
    else
    {
        selectedPresence = MATRIX_PRESENT;
    }
    err = hal_matrix_presence_set(selectedPresence);
    if (err != ERR_OK)
    {
        return err;
    }
    /* INA226 bus voltage is valid without the current calibration register.
     * VPORT is inhibited: zero is allowed; above the largest supported rail
     * (5 V + the existing 5% tolerance) is a startup fault. Apply saved factory
     * voltage gain, without performing a new calibration. */
    *failedAddress = 0x40;
    probe.reg = 2;
    Completion voltageDone = completion();
    err = hal_bus_transfer(BUS_I2C_INTERNAL, 0x40, &probe.reg, 1, probe.rx, 2, voltageDone);
    if (err == ERR_OK)
    {
        err = wait(voltageDone, 2);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t bytes[4];
    uint16_t size;
    float gain;
    err = settings_read(SETTING_CAL_VOLTAGE_GAIN, bytes, sizeof bytes, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    memcpy(&gain, bytes, sizeof gain);
    uint16_t raw = (uint16_t)(((uint16_t)probe.rx[0] << 8) | probe.rx[1]);
    if ((float)raw * 1.25f * gain > 5250.0f)
    {
        return PWR_READING_FAILED;
    }

    /* Clear expander latches/matrix before declaring isolation verified. */
    for (RowId row = 0; row < 16; ++row)
    {
        if (row < 8)
        {
            *failedAddress = 0x20;
        }
        else
        {
            *failedAddress = 0x22;
        }
        Completion done = completion();
        err = hal_row_set_gates(row, GATES_HIZ, done);
        if (err == ERR_OK)
        {
            err = wait(done, 0);
        }
        if (err != ERR_OK)
        {
            return err;
        }
        *failedAddress = 0x21;
        done = completion();
        err = hal_matrix_connect(row, 7, 0, done);
        if (err == ERR_OK)
        {
            err = wait(done, 0);
        }
        if (err != ERR_OK)
        {
            return err;
        }
        if (row < 8)
        {
            *failedAddress = 0x20;
        }
        else
        {
            *failedAddress = 0x22;
        }
        done = completion();
        probe.gates = GATES_VCC;
        err = hal_row_read_gates(row, &probe.gates, done);
        if (err == ERR_OK)
        {
            err = wait(done, 0);
        }
        if (err != ERR_OK)
        {
            return err;
        }
        if (probe.gates != GATES_HIZ)
        {
            return ROW_CHANGE_FAILED;
        }
    }
    *failedAddress = 0;
    return ERR_OK;
}
