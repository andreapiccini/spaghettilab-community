# Boot verification policy in the simulator

D79 selects the ESP-IDF bootloader with automatic rollback. All four current
SDK configurations enable CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE. The pinned
local SDK5.5.4 esp_ota_ops.c was inspected: set_new_state_otadata returns NEW,
and esp_rewrite_ota_data uses it when esp_ota_set_boot_partition selects an OTA
image. Selecting a previously confirmed other slot also writes NEW. The target
HAL already delegates selection to that SDK and ignores the trial hint; it never
implements trial=0 as confirmation. No target bootloader policy is changed here.

The SIM incorrectly allowed switching to an implicitly confirmed image when
trial=0. It now starts verification when switching images regardless of that
hint. boot_info still describes the currently running image until sim_restart;
the next unconfirmed restart rolls back. hal_boot_confirm remains the explicit
confirmation path. A writer test that needed a confirmed slot1 now selects it,
restarts, and explicitly confirms before testing an update to slot0. It does
not bypass or remove the separate assertion that a trial protects rollback slots.
The header documents the existing target behavior so callers do not treat zero
as a way to bypass D79. No flag, capacity or startup deadline was relaxed.

Two new cooperative cases cover zero-hint switching and reselecting a previously
confirmed other image, checking pending state and rollback without confirmation.
The archived old SIM module linked to these actual tests reproduces both errors;
the ten previous boot cases still pass against that baseline. The native boot
case now starts its independent timer phase with trial=0 and checks pending state
explicitly. It still proves timer expiry without firmware contexts, unchanged
watchdog/rollback checks, and successful concurrent startup confirmation without
USB in its second phase. No injected completion/time fast-forward is used in
that native test; it is still a host scheduler/model, not a physical bootloader.

Nine scoped groups,80cases, pass normal1.96s and ASan/UBSan3.61s: firmware USB,
boot, manifest, plan, master, proof, target, writer plus real SIM-storage bench
integration. The native boot group passes1/1 normal0.68s and ASan/UB0.68s, run
serially after compilation. All four SDK builds pass with unchanged image sizes:
board0x15eb10, bench0x66600, demo0x15d720, usb_echo0x36cc0. No new target state,
queue, task, partition, eFuse operation or memory-capacity change is introduced.
No full simulator/native or multiboard-radio suite rerun is claimed here.

The SIM remains an abstract slot model. These cases prove image switches to a
different slot, not same-slot reselection, the complete OTA metadata journal,
cryptographic validity of a real ESP image, power-loss behavior or physical
rollback. Those limits must not be inferred from passing model tests. Physical
first-boot confirmation/failure/watchdog/rollback remain final board gates.
