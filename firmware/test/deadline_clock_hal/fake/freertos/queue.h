#pragma once
#include "FreeRTOS.h"
typedef void *QueueHandle_t;
BaseType_t xQueueSendFromISR(QueueHandle_t, const void *, BaseType_t *);
