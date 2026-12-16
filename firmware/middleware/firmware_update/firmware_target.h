/** FW-04 CAN receiver. Comm owns lifecycle/flash; CAN callbacks copy bounded mailboxes. */
#pragma once
#include "firmware_proof.h"
ErrorCode firmware_target_init(void);
ErrorCode firmware_target_can_init(void);
void firmware_target_round(uint8_t healthy);
/** Called only after the Runtime stop/Hi-Z barrier and inactive-slot erase. */
ErrorCode firmware_target_file_round(FirmwareWriter *writer);
void firmware_target_failed(ErrorCode error);
/** Internal parent entry; validates hardware, state and trial before publishing stop. */
ErrorCode firmware_update_begin_from_can(const FirmwareManifest *image);
