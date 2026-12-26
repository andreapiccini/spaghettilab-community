#ifndef SBB_PLATFORM_DEADLINE_NOTIFY_ESP32S3_H
#define SBB_PLATFORM_DEADLINE_NOTIFY_ESP32S3_H
#include <stdint.h>
/* GPTimer IRQ core1 only; completion/IO notifications retain the public HAL. */
uint8_t platform_runtime_timer_signal(void);
#endif
