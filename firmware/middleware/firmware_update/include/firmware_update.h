/** FW-01: Comm-owned Flow receiver and inactive-slot writer. */
#pragma once
#include <stdint.h>
#include "error_code.h"
#include "health_supervisor.h"
ErrorCode firmware_update_init(void);
ErrorCode firmware_update_round(void);
/** Thread-safe admission flag; all lifecycle calls below belong to Comm. */
uint8_t firmware_update_active(void);
uint8_t firmware_update_waiting_stop(void);
uint8_t firmware_update_releasing(void);
/** ModeManager acknowledges its completed Runtime stop and physical Hi-Z.
 * No flash operation is permitted until this acknowledgement succeeds. */
void firmware_update_stopped(ErrorCode error);
void firmware_update_released(void);

/** FW-02 entry: publish only after every startup step/context was created. */
void firmware_update_startup_ready(void);
/** Comm ModeManager: confirm a healthy completed mode within 30 s of reset.
 * No PC connection is required. HAL_BUSY means startup has not completed. */
ErrorCode firmware_update_confirm(void);

/** Entry wrapper: first completed round of each actual context, once per boot. */
void firmware_update_part_ready(PartId part);

/** FW-03: admit the currently reserved remote destination of the verified plan. */
ErrorCode firmware_update_board(uint64_t board);

/** FW-03/04 startup: standard CAN file server and update receiver, after can_bridge_init. */
ErrorCode firmware_update_can_init(void);
