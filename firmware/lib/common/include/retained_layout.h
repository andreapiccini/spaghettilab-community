/** Shared RTC layout. Never cast the byte storage to an aligned structure. */
#pragma once
#define RETAINED_RESET_OFFSET 0u
#define RETAINED_RESET_BYTES 32u
#define RETAINED_BOOT_OFFSET 32u
#define RETAINED_BOOT_BYTES 32u
#define RETAINED_BLACKBOX_OFFSET 64u
#define RETAINED_BLACKBOX_RECORDS 200u
