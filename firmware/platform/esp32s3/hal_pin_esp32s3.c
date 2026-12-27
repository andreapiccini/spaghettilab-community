/**
 * @file hal_pin_esp32s3.c
 * @brief HAL "pin" on ESP32-S3: rows and signals through the BSP tables.
 *        Backlog: HAL-04.
 */
#include "driver/gpio.h"
#include <stdatomic.h>
#include "soc/io_mux_reg.h"
#include "row_gpio_esp32s3.h"

#include "board.h"
#include "error_codes.h"
#include "hal_pin.h"
#include "hal_system.h"
#include "safety_alert_esp32s3.h"

static const SignalPin *signalPin(SignalId signal)
{
    for (int i = 0; i < BOARD_SIGNAL_COUNT; i++)
    {
        if (board_signals[i].id == signal)
        {
            return &board_signals[i];
        }
    }
    return NULL;
}

/* No SDK call or wait is made while changing metadata. A contending INPUT
 * request records the latest mode and cuts direction without waiting for a
 * failed owner. ADC never restores OUTPUT, peripheral routing or old pulls. */
enum
{
    MODE = 3u,
    CONFIG = 4u,
    ADC = 8u,
    CANCELED = 16u,
    DIGITAL = 32u,
    FAULT = 64u
};

static atomic_uint row_state[BOARD_ROW_COUNT];

static void requestMode(RowId row, PinMode mode)
{
    unsigned old = atomic_load(&row_state[row]);
    unsigned next;

    do
    {
        next = (old & ~MODE) | (unsigned)mode;
        if (old & ADC)
        {
            next |= CANCELED;
        }
    } while (!atomic_compare_exchange_weak(&row_state[row], &old, next));
}

static ErrorCode configureOwned(RowId row)
{
    ErrorCode result = HAL_BUSY;

    for (unsigned attempt = 0; attempt < 2; attempt++)
    {
        unsigned wanted = atomic_load(&row_state[row]) & MODE;
        uint8_t inhibited = 0;
        (void)hal_safety_output_state(&inhibited);
        if (wanted == PIN_OUTPUT && inhibited)
        {
            requestMode(row, PIN_INPUT);
            result = SAF_OVERCURRENT;
            continue;
        }
        gpio_mode_t selectedMode;
        if (wanted == PIN_OUTPUT)
        {
            selectedMode = GPIO_MODE_INPUT_OUTPUT;
        }
        else
        {
            selectedMode = GPIO_MODE_INPUT;
        }
        int pullUpMode = GPIO_PULLUP_DISABLE;
        if (wanted == PIN_INPUT_PULLUP)
        {
            pullUpMode = GPIO_PULLUP_ENABLE;
        }
        gpio_config_t config = {
            .pin_bit_mask = 1ULL << board_rows[row].mcu_pin,
            .mode = selectedMode,
            .pull_up_en = pullUpMode,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        if (gpio_config(&config) != ESP_OK)
        {
            result = HAL_IO;
            break;
        }
        (void)hal_safety_output_state(&inhibited);
        if (wanted == PIN_OUTPUT && inhibited)
        {
            requestMode(row, PIN_INPUT);
            result = SAF_OVERCURRENT;
            continue;
        }
        unsigned old = atomic_load(&row_state[row]);

        while ((old & MODE) == wanted)
        {
            unsigned next = old & ~(CONFIG | FAULT);
            if (atomic_compare_exchange_weak(&row_state[row], &old, next))
            {
                if (result == SAF_OVERCURRENT)
                {
                    return result;
                }
                else
                {
                    return ERR_OK;
                }
            }
        }
    }
    /* Do not claim a stable mode after SDK failure or repeated reconfiguration. */
    requestMode(row, PIN_INPUT);
    (void)gpio_set_direction(board_rows[row].mcu_pin, GPIO_MODE_INPUT);
    atomic_fetch_or(&row_state[row], FAULT);
    atomic_fetch_and(&row_state[row], ~CONFIG);
    return result;
}

ErrorCode hal_pin_mode(RowId row, PinMode mode)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if (mode != PIN_INPUT && mode != PIN_OUTPUT && mode != PIN_INPUT_PULLUP)
    {
        return HAL_INVALID_PARAM;
    }
    uint8_t inhibited = 0;
    (void)hal_safety_output_state(&inhibited);
    if (mode == PIN_OUTPUT && inhibited)
    {
        return SAF_OVERCURRENT;
    }
    unsigned old = atomic_load(&row_state[row]);

    for (;;)
    {
        if (mode == PIN_OUTPUT && (old & (ADC | DIGITAL | CONFIG | FAULT)))
        {
            if (old & FAULT)
            {
                return HAL_IO;
            }
            else
            {
                return HAL_BUSY;
            }
        }
        unsigned next = (old & ~MODE) | (unsigned)mode;
        if (old & ADC)
        {
            next |= CANCELED;
        }
        if (!(old & CONFIG))
        {
            next |= CONFIG;
        }
        if (atomic_compare_exchange_weak(&row_state[row], &old, next))
        {
            if (old & CONFIG)
            {
                if (mode == PIN_INPUT)
                {
                    (void)gpio_set_direction(board_rows[row].mcu_pin, GPIO_MODE_INPUT);
                }
                return HAL_BUSY;
            }
            return configureOwned(row);
        }
    }
}

static ErrorCode accessClaim(RowId row, unsigned *mode)
{
    unsigned old = atomic_load(&row_state[row]);

    for (;;)
    {
        if (old & FAULT)
        {
            return HAL_IO;
        }
        if (old & (ADC | DIGITAL | CONFIG))
        {
            return HAL_BUSY;
        }
        if (atomic_compare_exchange_weak(&row_state[row], &old, old | CONFIG))
        {
            *mode = old & MODE;
            return ERR_OK;
        }
    }
}

static ErrorCode accessRelease(RowId row, unsigned mode)
{
    unsigned old = atomic_load(&row_state[row]);

    while ((old & MODE) == mode)
    {
        if (atomic_compare_exchange_weak(&row_state[row], &old, old & ~CONFIG))
        {
            return ERR_OK;
        }
    }
    ErrorCode configured = configureOwned(row);
    if (configured == ERR_OK)
    {
        return HAL_BUSY;
    }
    else
    {
        return configured;
    }
}

ErrorCode hal_pin_write(RowId row, uint8_t level)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    unsigned mode;
    ErrorCode err = accessClaim(row, &mode);
    if (err != ERR_OK)
    {
        return err;
    }
    if (gpio_set_level(board_rows[row].mcu_pin, (level != 0)) == ESP_OK)
    {
        err = ERR_OK;
    }
    else
    {
        err = HAL_IO;
    }
    ErrorCode released = accessRelease(row, mode);
    if (err == ERR_OK)
    {
        return released;
    }
    else
    {
        return err;
    }
}

ErrorCode hal_pin_read(RowId row, uint8_t *level)
{
    if (row >= BOARD_ROW_COUNT || !level)
    {
        return HAL_UNKNOWN_ID;
    }
    unsigned mode;
    ErrorCode err = accessClaim(row, &mode);
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t value = (uint8_t)gpio_get_level(board_rows[row].mcu_pin);
    err = accessRelease(row, mode);
    if (err == ERR_OK)
    {
        *level = value;
    }
    return err;
}

ErrorCode platform_row_digital_claim(uint16_t rows)
{
    if (!rows)
    {
        return HAL_INVALID_PARAM;
    }
    uint16_t claimed = 0;

    for (unsigned row = 0; row < BOARD_ROW_COUNT; row++)
    {
        if (rows & (1u << row))
        {
            unsigned old = atomic_load(&row_state[row]);

            for (;;)
            {
                if (old & (ADC | DIGITAL | CONFIG | FAULT))
                {
                    platform_row_digital_release(claimed);
                    if (old & FAULT)
                    {
                        return HAL_IO;
                    }
                    else
                    {
                        return HAL_BUSY;
                    }
                }
                if (atomic_compare_exchange_weak(&row_state[row], &old, old | DIGITAL))
                {
                    break;
                }
            }
            claimed |= (uint16_t)(1u << row);
        }
    }
    return ERR_OK;
}

void platform_row_digital_release(uint16_t rows)
{
    for (unsigned row = 0; row < BOARD_ROW_COUNT; row++)
    {
        if (rows & (1u << row))
        {
            atomic_fetch_and(&row_state[row], ~DIGITAL);
        }
    }
}

ErrorCode platform_row_adc_claim(RowId row)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    unsigned old = atomic_load(&row_state[row]);

    for (;;)
    {
        if ((old & (ADC | DIGITAL | CONFIG | FAULT)) || (old & MODE) == PIN_OUTPUT)
        {
            if (old & FAULT)
            {
                return HAL_IO;
            }
            else
            {
                return HAL_BUSY;
            }
        }
        unsigned next = (old & ~CANCELED) | ADC | CONFIG;
        if (atomic_compare_exchange_weak(&row_state[row], &old, next))
        {
            break;
        }
    }
    gpio_io_config_t config;
    esp_err_t read = gpio_get_io_config(board_rows[row].mcu_pin, &config);
    if (read != ESP_OK || config.oe || config.oe_ctrl_by_periph || config.od ||
        config.fun_sel != PIN_FUNC_GPIO)
    {
        atomic_fetch_and(&row_state[row], ~(ADC | CONFIG | CANCELED));
        if (read == ESP_OK)
        {
            return HAL_BUSY;
        }
        else
        {
            return HAL_IO;
        }
    }
    return ERR_OK;
}

ErrorCode platform_row_adc_ready(RowId row)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    unsigned old = atomic_fetch_and(&row_state[row], ~CONFIG);
    if (old & CANCELED)
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}

uint8_t platform_row_adc_valid(RowId row)
{
    return row < BOARD_ROW_COUNT &&
           (atomic_load(&row_state[row]) & (ADC | CANCELED | FAULT)) == ADC;
}

ErrorCode platform_row_adc_release(RowId row)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    unsigned old = atomic_load(&row_state[row]);

    for (;;)
    {
        if (!(old & ADC))
        {
            return HAL_INVALID_PARAM;
        }
        if (old & CONFIG)
        {
            /* Another accepted INPUT writer now owns the GPIO restoration. */
            if (atomic_compare_exchange_weak(&row_state[row], &old, old & ~(ADC | CANCELED)))
            {
                return HAL_BUSY;
            }
        }
        else if (atomic_compare_exchange_weak(&row_state[row], &old, old | CONFIG))
        {
            break;
        }
    }
    uint8_t inhibited = 0;
    (void)hal_safety_output_state(&inhibited);
    if (inhibited && (atomic_load(&row_state[row]) & MODE) != PIN_INPUT)
    {
        requestMode(row, PIN_INPUT);
    }
    ErrorCode err = configureOwned(row);
    old = atomic_fetch_and(&row_state[row], ~(ADC | CANCELED));
    if (err != ERR_OK)
    {
        return err;
    }
    else
    {
        if (old & CANCELED)
        {
            return HAL_BUSY;
        }
        else
        {
            return ERR_OK;
        }
    }
}

/* Backlog: HAL-04. Signals are outputs except CURRENT_ALERT (input); the
 * direction is set on first use. level is the logical level written. */
ErrorCode hal_signal_write(SignalId signal, uint8_t level)
{
    const SignalPin *s = signalPin(signal);
    if (s == NULL || signal == SIGNAL_CURRENT_ALERT)
    {
        return HAL_UNKNOWN_ID;
    }
    gpio_set_direction(s->mcu_pin, GPIO_MODE_INPUT_OUTPUT);
    if (signal == SIGNAL_VPORT_EN)
    {
        return platform_safety_vport_write(s->mcu_pin, level);
    }
    if (gpio_set_level(s->mcu_pin, (level != 0)) == ESP_OK)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

ErrorCode hal_signal_read(SignalId signal, uint8_t *level)
{
    const SignalPin *s = signalPin(signal);
    if (s == NULL || level == NULL)
    {
        return HAL_UNKNOWN_ID;
    }
    *level = (uint8_t)gpio_get_level(s->mcu_pin);
    return ERR_OK;
}
