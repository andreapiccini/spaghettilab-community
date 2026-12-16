#pragma once
#include "error_code.h"
/* Explicit HAL-08 diagnostic image only. No Flow or USB console may own USB. */
ErrorCode usb_echo_start(void);
/* One bounded round; any error retires the run, without reconnect/replay. */
ErrorCode usb_echo_round(void);
