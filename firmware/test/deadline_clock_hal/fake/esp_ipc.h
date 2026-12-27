#pragma once
#include "driver/gptimer.h"
esp_err_t esp_ipc_call_blocking(unsigned core, void (*call)(void *), void *arg);
