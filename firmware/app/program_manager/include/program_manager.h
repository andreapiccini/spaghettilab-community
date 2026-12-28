/** Program reception, verifier and runtime lifecycle. PRG-01..05. */
#pragma once
#include <stdint.h>
#include "error_code.h"
#include "sbb_types.h"
ErrorCode program_manager_init(void);
ErrorCode program_manager_state(PackageState *state);
ErrorCode program_manager_verify(const uint8_t *package, uint32_t size, uint32_t *error_position);
ErrorCode program_manager_boot(void);
/** Comm/Safe exit: verify saved code and attach it in Runtime with scheduler
 * stopped. No instruction/driver init executes until an explicit later Start.
 * Poll after program_manager_round; no saved slot is also a completed request. */
ErrorCode program_manager_boot_stopped(void);
ErrorCode program_manager_boot_stopped_poll(void);
/** comm: finish runtime jobs, commit NVS or erase detached slots. */
ErrorCode program_manager_round(void);
/** runtime: trial timer/fault monitoring and a Status snapshot. */
ErrorCode program_manager_runtime_round(void);

/** Startup fixture only, after registry init and before task creation. */
ErrorCode program_manager_prepare_local(const uint8_t *package, uint32_t size);

/** Comm-owned factory reset barrier: stop/detach/erase packages before KV reset. */
ErrorCode program_manager_factory_begin(void);
ErrorCode program_manager_factory_poll(void);
void program_manager_factory_finish(ErrorCode status);

/** Runtime-produced snapshot; Comm must not inspect VM/scheduler fields. */
typedef struct
{
    PackageState state;
    uint8_t loaded;
    uint8_t executing;
    uint8_t busy;
    uint32_t delete_epoch;
} ProgramExecution;

ErrorCode program_manager_execution(ProgramExecution *snapshot);
typedef ErrorCode (*ProgramStartGuard)(void);
/** Startup binding only; no dependency from program_manager to mode_manager. */
void program_manager_set_start_guard(ProgramStartGuard guard);

/** TOP-02: Comm reserves reception/lifecycle, Runtime stops and installs an
 * immutable configuration, Comm makes its durable decision, Runtime resumes.
 * Callbacks run only in Runtime and must not write flash or start actuators.
 * A failed install still needs finish(0) so rollback restores the old registry.
 * A durable decision must be resolved before finish: an uncertain flash write
 * is not evidence that the old configuration remains committed. */
typedef ErrorCode (*ProgramReconfigureChange)(void *context);
ErrorCode program_manager_reconfigure_reserve(void);
ErrorCode program_manager_reconfigure_begin(ProgramReconfigureChange install,
                                            ProgramReconfigureChange rollback, void *context);
/** HAL_BUSY until Runtime has stopped and attempted installation. */
ErrorCode program_manager_reconfigure_poll(void);
ErrorCode program_manager_reconfigure_finish(uint8_t commit);
/** HAL_BUSY until Runtime finishes; otherwise releases the reservation. */
ErrorCode program_manager_reconfigure_done(void);
/** Release a reservation before begin, for validation/storage preparation failure. */
ErrorCode program_manager_reconfigure_cancel(void);
uint8_t program_manager_reconfiguring(void);
/** FW-01 Comm: reserve a Runtime stop/physical Hi-Z barrier without deleting
 * or rebuilding the attached package. Poll returns success only after every
 * row and peripheral is quiescent. End releases the reservation and leaves
 * the program stopped; it never automatically re-energizes the outputs. */
ErrorCode program_manager_update_begin(void);
ErrorCode program_manager_update_poll(void);
ErrorCode program_manager_update_end(void);
/** Startup binding for outward debugger control (Runtime only: 1=stop, 0=end). */
void program_manager_set_reconfigure_control(void (*control)(uint8_t));

/** TOP-02 startup binding, called in Runtime after topics and drivers exist. */
void program_manager_set_topics_ready(ErrorCode (*ready)(void));

/** TOP-02 Comm: after reserve, check the immutable attached package against
 * candidate logical IDs; never inspect interpreter state from Comm. */
ErrorCode program_manager_reconfigure_validate_devices(const uint16_t *ids, uint8_t count);

/** Runtime only: conservative scheduling hint, no admission or release.
 * False includes initialization/pending work. Producers must publish then wake. */
uint8_t program_manager_runtime_idle(void);

/** Comm-owned read-only mode/update policy, bound by the existing orchestrator. */
void program_manager_set_loader_context_guard(ProgramStartGuard guard);
