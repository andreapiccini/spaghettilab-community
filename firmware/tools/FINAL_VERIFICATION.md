# Final local software verification — 16 December 2026

**Latest approved USB30/CPU240 follow-up:** local150/150 normal/sanitized,38/38 native in both profiles, four SDK builds and hosted CI150/38/1 pass. USB-only physical600s/one Hello, ExitSafe,60s without Flow,10KiB and cold restart pass. Complete board firmware remains installed inIdle. Load/memory/all-load and other physical acceptance remain open. [Current report](USB_LINK_2026-12-16.md).

**Later CPU240 follow-up:** approved candidate passes SDK/software (including unchanged repeats after native timing failures), but the600s physical session fails after256s. Not promoted to main; USB transient diagnostic and restored160MHz echo are recorded in [the CPU report](CPU240_2026-12-16.md). No new physical acceptance row closed.

**Later physical follow-up:** HAL-08/1 now passes on the USB-only board without
crossbar, using a corrected diagnostic-only entry. Other physical criteria remain
open. This document and its JSON retain the original software campaign/image
hashes; see [hardware report](HARDWARE_USB_2026-12-16.md) for the new image/proof.

**Publication/documentation follow-up:** the reviewed source was subsequently
committed locally as `2b00657` on main. The community destination is now
`andreapiccini/spaghettilab-community`, under `firmware/`. Hosted CI evidence
must be collected from the publication commit. The
JSON and binary hashes below preserve the original verification checkpoint,
including its then-uncommitted build descriptor; they are not new-commit builds.
See [development guide](../CONTRIBUTING.md) and [current ticket status](../docs/backlog/STATUS.md).
The statements about no production commit below describe that earlier checkpoint.

The current source passes the complete local software checks and the four ESP
builds. This is not whole-project acceptance: 52 original physical rows, two
hosted CI rows, one conflicting requirement and shared physical criteria remain.
All 106 tickets/256 original rows have a source-backed review; 201 rows have
software, historical-stage or build evidence. All whole-ticket completion flags
remain false. The historical102/106 checkpoint is an implementation-sequence
marker, not the current count of reviewed or physically accepted tickets.

## Complete current runs

| Profile | Groups passed | Time |
|---|---:|---:|
| sim | 146/146 | 444.24 s |
| asan | 146/146 | 563.57 s |
| native | 37/37 | 210.10 s |
| native-asan | 37/37 | 212.08 s |

Sanitized runs use ASan/UBSan with halt_on_error=1 and the compatible local
compiler. Raw logs are retained with hashes in final_verification.json. Native
runs and SDK builds were sequential; no heavy SDK compile overlapped them.
No capacities, safety thresholds, assertions or timing limits were reduced.
The independent DBG01 host measurement remains +0.445124496% normal and
-0.311526480% sanitized (21 paired million-instruction samples per path).
That explicit microbenchmark is not deployed ESP timing evidence.

## SDK and built-artifact checks

All four profiles rebuild successfully with ESP-IDF5.5.4 and rollback enabled.
Their app binaries are byte-identical to the prior verified Safe-exit artifacts.
Board/demo alert and sampler IRAM checks pass. Strict esptool checksum/hash
validation passes; the actual current board image also passes all three Flow
copy/readback cases in normal and sanitized host harnesses. These harnesses
explicitly do not execute the ESP image or prove physical boot.

| Profile | App bytes | SHA-256 |
|---|---:|---|
| board | 1437072 | 77f4a62ea63f5731ec08c1c6a849bd88ba404f436c1daf7097c22b4a50d546d6 |
| bench | 419376 | 53b8ad04c70630fd1307334ce5abc52f55950799b642f14037bdad75bb0956e3 |
| demo | 1432016 | 4887ec956bd67f156946b5665a60348490482b5b2138577101864925ef52f33a |
| usb_echo | 224448 | 9df7f8f3fe7dcb6c8aea6b658660c36cf1cd41ef2351ed43e28777c741816743 |

The production source has no release tag; its compiled Flow/banner version is
0.0.0, while the SDK app descriptor identifies the dirty Git build. Separate
bench variants below deliberately use matching explicit app/tag version labels
only in their isolated source copy. Original Git tags/history are unchanged.

## Physical boot fixtures prepared, not executed

Healthy0.1.0 covers the exact FND05 banner target; healthy 0.1.1 supplies a
visibly newer application. Startup-stalled 0.1.2 applies the normal MCU output
defaults and then loops forever in firmware_start. app_main arms its independent
trial guard first. The compiled disassembly contains an actual self-loop;
new-image execution, guard behavior and rollback still need physical testing.
Use the negative fixture as an inactive-slot trial with a confirmed healthy
image already present. Only healthy-a includes initial setup files/offsets;
healthy-b and startup-stalled provide OTA app images. No flash command ran.

| Fixture | Version | App bytes | SHA-256 |
|---|---|---:|---|
| healthy-a | 0.1.0 | 1437072 | b8519289fb8fbe3bccdc12015fe2e47f925f9643429afe72ec307302356dabcd |
| healthy-b | 0.1.1 | 1437072 | 6a1dade8d4f77cd89c15e61d7a78ac58a03a2fc8bdf77a4c7623d01f4337a55e |
| startup-stalled | 0.1.2 | 231936 | 79197a800722f9b2eb36cc652af8ebc9c2e8de0e6e8f9a5f9571f39977e82b24 |

All three are valid SDK images and pass normal/sanitized actual-image Flow
transfer/readback tests. Their physical execution flags remain false. The
first healthy image was retained after a source guard caught regenerated DSDL
metadata. Exact comparison of 198 generated headers found only generation-time
comments, source-file comments and paths in static_assert diagnostics; input
digest, assertion expressions and serialization/function code match. The cache
exception is backed by generated-dsdl-equivalence.json, not a skipped code check.
Only the two remaining variants were built after that terminal guard failure.

## Remaining decisions and external proof

- UART expansion pins are unspecified. GPIO43/44 in the BSP are provisional
  and overlap SPI/default UART0 console. Physical coexistence is not certified.
- VPORT_SEL high=5V is still an unmeasured board assumption.
- PRG01 says to reject a 70 KB package but the same architecture allows 128 KB total
  and 64 KB code. The existing architectural limit is preserved; the clarification
  question remains unanswered. No smaller capacity was silently substituted.
- Hosted CI is configured but unproven. There is no local Git remote and the
  connected GitHub searches found no candidate repository. Its URL is pending.
- The52 physical rows and common memory/stack/current/IRQ/ADC2/RF/boot/power-loss
  criteria are recorded as unperformed in PHYSICAL_ACCEPTANCE.md and the blank
  operator form. Radio credentials require a pre-provisioned protected HMAC root;
  the code performs no automatic eFuse provisioning or plaintext fallback.

No physical port, flash, eFuse write, production commit/push or hosted CI run
was performed. User-created empty app/main.c remains untouched. Sources stay in
Desktop/firmware; the archives and blank bench forms are deliverables under the
Codex outputs directory. Manifest hashes identify their exact versions.
