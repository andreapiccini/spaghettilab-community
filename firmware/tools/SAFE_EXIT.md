# Confirmed Safe exit attaches code stopped

SYS-03/Flow message62 requires Safe->Standby. The previous handler cleared the
latch then chose Idle whenever no VM context was attached, including the saved
program that Safe deliberately had not loaded. A real loader/three-modeled-reset
regression reproduced the old mismatch (expectedStandby, gotIdle).

Comm now asks program_manager_boot_stopped/poll to verify the saved slot. Runtime
uses the existing stop/isolation/quiescence/detach/attach path with scheduler
start disabled. It creates contexts and bindings, but executes no instruction
or driver init. Completion sets PACKAGE_STOPPED and clears candidate-ready, so
a later explicit Start resumes rather than treating saved code as a new trial.
A failed stopped attach never restores the old program running. The saved slot
and failure remain available for diagnosis/retry while Safe still blocks turns.

The confirmation stays pending under the original Flow epoch/channel/request.
New mutators/Start are refused until it completes. On success: persist next-safe1,
clear crash count, select Standby, then persist next-safe0 and reply. Thus a reset
between writes still boots Safe; final-write failure rolls back to Safe. If that
rollback itself cannot be committed/rendered, health restarts with the durable
safe fence. Old-session replies are suppressed. Empty confirmations also select
the canonical Standby/waiting state through later polls; explicit lifecycle
change clears that hold, and a later clean empty boot selects Idle normally.
No code automatically runs on confirmation in either case.

Tests cover three saved-program crash resets, rejected missing confirmation,
zero locals/stopped scheduler/allHiZ after acceptance and time advances, then
execution only after explicit Start. Initial NVS failure preserves count3/Safe
and permits retry. Wrong HiZ readback preserves saved slot/count3/Safe and no VM.
An exact third-KV-set failure proves count0/next-safe1/Safe, followed by actual
modeled restart still in Safe with no user context. Three-crash red breathing is
observed through all cooperative contexts/System renderer for all16 LEDs.

The third-set failure initially used a deferred settings notification, which was
too late; that test failed rather than hiding the error. A SIM-only scheduled KV
failure now targets the actual pre-mutation set. Its own case checks one-shot
behavior, preserved old bytes, invalid/protected writes not consuming it, invalid
UINT32_MAX preserving schedule and reset clearing fault state. It changes no ESP
storage interface. Factory-reset assertions additionally recreate the complete
firmware after sim_restart and recheck defaults/calibration from storage.

Application validation: full144/144normal431.78s and144/144ASan553.17s. Those
runs precede only the later host KV fault-control helper and extra test assertions;
the five application production file hashes remain identical. Current scoped
87cases/5groups pass normal2.49s/ASan3.28s. All37 native groups pass normal210.13s
and sanitized212.21s sequentially; actual native demo0xFFF0 blocking-service
watchdog passes1/1 in1.14s. No threshold/assertion/queue capacity was relaxed.

Four ESP-IDF5.5.4 images compile with rollback enabled:

| Profile | App bytes | Change from previous image | SHA-256 |
|---|---:|---:|---|
| board | 1437072 | +640 | 77f4a62ea63f5731ec08c1c6a849bd88ba404f436c1daf7097c22b4a50d546d6 |
| bench | 419376 | +0 | 53b8ad04c70630fd1307334ce5abc52f55950799b642f14037bdad75bb0956e3 |
| demo | 1432016 | +688 | 4887ec956bd67f156946b5665a60348490482b5b2138577101864925ef52f33a |
| usb_echo | 224448 | +0 | 9df7f8f3fe7dcb6c8aea6b658660c36cf1cd41ef2351ed43e28777c741816743 |

Target ELF global ProgramManager symbol changes280->288bytes (including layout
padding); safe_exit is16B and its two private flags1B each. These selected symbols
account for26additional static bytes in board/demo, not a measured total free
heap/stack delta or physical margin. No task/queue/PSRAM reserve size changes.
Bench/USB-echo app and ELF hashes remain exactly unchanged. Before/after binary
and symbol fingerprints are saved under firmware-safe-exit-sdk-*.

The actual new board image1437072B SHA77f4a62ea63f5731ec08c1c6a849bd88ba404f436c1daf7097c22b4a50d546d6
passes esptool image_info checksum and appended SHA validation. Actual host
Flow/Runtime/writer transfers it in2807chunks/2810requests and readback matches
that SHA. Three cases pass normal/ASan: full transfer/trial selection, wrong
hardware/no erase, halfway disconnect/old boot preserved. This copies a real ESP
image into modeled storage; it does not execute it or prove a physical new
version, bootloader rollback, power-loss behavior or RF/electrical timing.

All evidence/logs use firmware-safe-exit or safe-exit-* in the working audit area.
No physical port was opened, no board flash/eFuse write was made, and no commit,
push or hosted CI run was performed. Remaining original audit/common/physical
requirements stay open. See ACCEPTANCE_SYSTEM.md for all16rows in this block.
