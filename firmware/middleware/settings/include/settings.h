/** Validated persistent settings. Read snapshots are safe in every context;
 * init/writes/notification retries run only in startup/Comm. SET-01.
 */
#pragma once
#include "error_code.h"
#include "hal_types.h"
#include "sbb_types.h"
#define SETTINGS_FACTORY_OWNER 0x7fu
/** Call before consumer init; bind Flow after flow_channel_init and consumers. */
ErrorCode settings_init(void);
ErrorCode settings_read(uint16_t key, uint8_t *value, uint16_t max, uint16_t *len);
/** Trusted internal callers identify their module; Flow cannot write factory
 * or system-only keys. Protected VPORT/current commits are accepted only from
 * trusted controllers; Flow uses the asynchronous apply hooks instead.
 * Bytes on this interface use little-endian wire order. */
ErrorCode settings_write(uint16_t key, const uint8_t *value, uint16_t len, OwnerId who);
ErrorCode settings_validate(uint16_t key, const uint8_t *value, uint16_t len);
ErrorCode settings_comm_round(void);

/** Startup binding for asynchronous protected settings (begin may only enqueue
 * cross-context work; poll returns HAL_BUSY until physical apply and commit). */
typedef ErrorCode (*SettingsBegin)(const uint8_t *value, uint16_t len);
typedef ErrorCode (*SettingsPoll)(void);
ErrorCode settings_register_apply(uint16_t key, SettingsBegin begin, SettingsPoll poll);
ErrorCode settings_authorize(uint16_t key, OwnerId who);
uint32_t settings_generation(void);
/** Comm only, after runtime detach. Never erases calibration. */
ErrorCode settings_factory_reset(void);
typedef void (*SettingsFactoryFinish)(ErrorCode status);
ErrorCode settings_register_factory(SettingsPoll begin, SettingsPoll poll,
                                    SettingsFactoryFinish finish);
ErrorCode settings_flow_init(void);
ErrorCode settings_flow_round(void);

/** Startup read provenance; ERR_OK also means a missing key used its default. */
ErrorCode settings_read_state(uint16_t key);
