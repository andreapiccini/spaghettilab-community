# Physical followup24December2026

See ../../SINGLE_BOARD_FOLLOWUP_2026-12-24.md and manifest.json. Firmware binary4b09 corresponds to source6fcab42 with the CMake profile/config frozen in the preceding digital-PSRAM campaign. This campaign changes no firmware.

Each folder contains the actual executed script and result, including failed attempts. `ota-negative` expected0x0e01 but received0x0f08; retain this failure. `ota-recovery` separately verifies release, not a second upload. `radio-vm` incorrectly tried ReadVariables while running; `radio-vm-retry` pauses only after its60s window. These files are evidence, not an unattended general-purpose flasher.

Scripts ran from work/v1-single-board-reuse-2026-12-24 with an exclusive persistent USB owner102. EXISTING_CLIENT/EXISTING_PORT are injected by that owner. Do not start a second serial client or replay numbered commands blindly. All tests are bound to UID30962499065124; never select the unrelated camera UART. Firmware/hash/preflight proofs and pairing/Wi-Fi files remain in the local work roots. Provision credentials privately through the supported path; no credentials, complete firmware binaries or raw serial/debug dumps are included here.

Reproduce the exact large linear fixture by running large-vm/generate_source.py in a scratch directory, then firmware/tools/asm/asm.py large.sbs -o large.sbp from source6fcab42. Compare its SHA256 with manifest.json. The malformed OTA fixture is bytes(range(256))*2; the valid ADC2 test source and package are both included. Other fixture paths and SHA checks are preserved in the scripts/bench_common.py; assemble the matching repository test sources rather than constructing missing user code.

Functional windows use the complete physical board, not the simulator, and no debugger. These results do not prove external waveform accuracy, physical cable-loss recovery, simultaneous TCP+GATT controllers, worst-case verifier graphs, extended stability or all original acceptance criteria. No main/tag/release/eFuse/key operation is authorized by this bundle.

Final observed state: boot447/crash0, VMIdle,16rows isolated, radiosOFF, archive27/427 preserved. Owner102 stopped at command13; port released. A later connection must re-read state rather than assume this snapshot remains current.
