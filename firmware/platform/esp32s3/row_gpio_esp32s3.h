/** Platform-only pin leases. Release only after the hardware owner has stopped.
 * GPIO configuration requests may cancel an ADC lease; no output is restored. */
#pragma once
#include "hal_pin.h"
ErrorCode platform_row_digital_claim(uint16_t rows);
void platform_row_digital_release(uint16_t rows);
/** Claim also holds the GPIO config flag until ready(), including failures. */
ErrorCode platform_row_adc_claim(RowId row);
ErrorCode platform_row_adc_ready(RowId row);
uint8_t platform_row_adc_valid(RowId row);
/** ADC is physically stopped before release; a GPIO error is not ADC busy. */
ErrorCode platform_row_adc_release(RowId row);
