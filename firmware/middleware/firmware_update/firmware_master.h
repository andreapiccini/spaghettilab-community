/** FW-03: Comm owns immutable staged images and the sequential destination plan.
 * CAN callbacks only copy bounded work or replay one immutable encoded reply. */
#pragma once
#include "firmware_manifest.h"
#include "firmware_writer.h"
ErrorCode firmware_master_init(void);
/** Startup after can_bridge_init, before contexts. */
ErrorCode firmware_master_can_init(void);
ErrorCode firmware_master_start(const FirmwareManifest *image, const FirmwareWriter *verified,
                                const uint64_t *boards, uint8_t count);
ErrorCode firmware_master_round(void);
/** HAL_BUSY until terminal; success local_ready means caller may commit local
 * only now. This component never selects a boot slot or restarts the master. */
ErrorCode firmware_master_result(uint8_t *localReady);
void firmware_master_disconnect(void);
void firmware_master_abort(ErrorCode error);
