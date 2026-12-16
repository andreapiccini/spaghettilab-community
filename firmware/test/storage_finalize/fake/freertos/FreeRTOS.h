#pragma once
#include <stdint.h>
#define pdPASS 1
#define pdTRUE 1
#define portMAX_DELAY UINT32_MAX
typedef int BaseType_t;
typedef unsigned UBaseType_t;
typedef uint32_t TickType_t;
typedef void *TaskHandle_t;
typedef void (*TaskFunction_t)(void *);
