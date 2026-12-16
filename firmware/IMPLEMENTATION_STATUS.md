# Implementation status

## Variante opzionale U77/CH446 — 16 dicembre 2026

Implementato DEC-MATRIX-20261216: probe con distinzione NACK/guasto, rifiuto
NET e riferimento bufferizzato senza matrice, capacità Info 11..13 e filtro
nel client Python. Suite core 148/148 normali/sanitizzate, 38/38 concorrenti
normali/sanitizzate dopo ripetizione invariata; primi fallimenti conservati. Gate 0x20/0x22 e INA226 0x40 restano obbligatori. Confermato
Info known=true/matrix=false/reference=false sulla scheda reale. Non attestato
avvio completo stabile: osservati Safe, SYS_OUT_OF_MEMORY e watchdog; nessun
bypass applicato. Report, stato del dispositivo, esiti di regressione e ripresa:
[MATRIX_VARIANT.md](tools/MATRIX_VARIANT.md). Le sezioni seguenti sono storiche.

## Collaudo fisico USB — 16 dicembre 2026

HAL-08/1 passa sulla scheda ESP32-S3 collegata tramite sola USB, **senza
crossbar**: 10240 byte inviati/ricevuti identici in 0.042856 s. Restano 51 righe fisiche,
2 criteri CI e 1 conflitto PRG-01; nessun ticket integralmente accettato.
Corretto solo l'avvio di SBB_USB_ECHO secondo il piano DEC-USB-20261216 confermato
dall'utente. Tre gruppi normali/sanitizzati e quattro build SDK passano; i payload
non diagnostici restano invariati salvo descrittore ELF/footer. Non è una nuova
campagna completa. La scheda monta ora la diagnostica USB, non il firmware Flow.
[Report e limiti](tools/HARDWARE_USB_2026-12-16.md).

Le sezioni seguenti sono checkpoint storici, inclusi i vecchi 52 criteri fisici,
«nessun flash» e gli hash delle precedenti immagini.

## Aggiornamento di manutenzione — 16 dicembre 2026

Il sorgente verificato è ora salvato localmente su `main` nel commit `2b00657`.
Destinazione: `andreapiccini/spaghettilab-community`, `main`, `firmware/`.
Gli esiti di CI remota richiedono verifica sul commit pubblicato. Il precedente «nessun
commit» descriveva il checkpoint di prova, non lo stato corrente della repository.
In questa revisione cambiano solo documentazione e renderer dello stato ticket.
Per il lavoro futuro leggere [CONTRIBUTING.md](CONTRIBUTING.md),
[AGENTS.md](AGENTS.md), [architettura](docs/architecture/README.md) e
[stato ticket](docs/backlog/STATUS.md). Ogni modifica con impatto architetturale
richiede segnalazione, arresto e conferma esplicita di un piano prima del codice.
Le vecchie sezioni NEXT/conteggi mantengono soltanto valore storico.

Current local verification: **16 December 2026**. All 106 authoritative tickets
and 256 original acceptance rows have been reviewed. 201 rows have software/stage/
build evidence; 52 physical rows, 2 hosted CI rows and 1 conflicting requirement remain
open. Whole-project acceptance is not claimed.

The current complete suites pass: **146/146 normal, 146/146 ASan/UBSan** and
**37/37 native, 37/37 native ASan/UBSan**. All four ESP profiles rebuild; image
integrity, IRAM placement and actual-image simulated transfer checks pass.
The final current app binaries are unchanged from the verified Safe-exit builds.

Three isolated physical-test images are prepared: healthy 0.1.0, healthy 0.1.1,
and startup-stalled 0.1.2. They have not been flashed or executed on a board.
The radio code is implemented and software-tested; physical RF/ADC2/memory/
security acceptance remains open. Missing UART pin mapping/VPORT_SEL polarity,
the PRG-01 limit contradiction and the GitHub CI repository remain explicit gates.

Read tools/FINAL_VERIFICATION.md, tools/final_verification.json and
 tools/PHYSICAL_ACCEPTANCE.md for current evidence and the final bench plan.
The former 102/106 checkpoint identifies the implementation sequence through
FW-04, not the current reviewed-ticket or physically accepted count.
Historical entries below describe their own checkpoints and are superseded by
this current verification summary. No physical port, flash, eFuse write,
production commit/push or hosted CI run was performed.

## Typed radio protocol and physical USB management — 15 December 2026

Appended Frame64 RadioControl and65 RadioHandshake; existing10..63 fields stay
unchanged. Generated bounded strings/bytes and shared codec/body-table bounds
support both messages. A streaming canonical comparator rejects unknown/duplicate
fields, overlong/default encodings and embedded-NUL truncation without another
Frame/packet copy. Strict role/range validators avoid integer narrowing and
reject response fields or a caller-supplied pairing code in requests.

Actual Flow USB handler now implements STATUS/WIFI_START/BLE_START/STOP/PAIR/
REVOKE. Only local physical USB owner; CAN rejects before acquiring an owner,
foreign USB rejects before forwarding. STATUS does not allocate/enable radio.
Passwords never echo. Starts admit asynchronously and restore off on failure
when previously off. PAIR closes untracked peers and uses the protected service;
unsafe commit/revoke latch persists across logical USB Hello. STOP keeps stored
key, REVOKE removes it. Mode guard permits only read/stop during update and
status/stop/revoke in recovery, no RF enable/pair or revoke during health stop.
This does not yet expose wireless application dispatch.

CLI management commands and hidden-password/stdin input are implemented; no
password argv option or automatic secret file. Typed client validates operation,
board identity, states and16-byte pairing code only on success. Fixed an existing
Error.text vs nonexistent Error.detail reference in generic error reporting,
covered by actual C codec interoperability. 70 Python client cases now pass; the stdin path never echoes its password and
JSON reports exact64-bit UID as hex.
ClientHandshake typed BEGIN/CHALLENGE/AUTH/ACCEPT helpers and canonical parsing
are cross-tested against C codec/role validation + actual pairing HAL model,
including512-byte Frames, reconnect/replay/revoke and rejection of response-role
or ambiguous input before opening a challenge. See RADIO_PROTOCOL.md.

Verification: SIM11/11 groups (/tmp/rad-control-verify-sim-tests.log); UBSan11/11
(/tmp/rad-control-ubsan-tests.log); native7/7 including flow_threads, new USB
radio control, pairing/security/client (/tmp/rad-control-native-tests.log).
Added recovery control test then passed mode/radio groups SIM2/2 and UBSan2/2
(/tmp/rad-control-mode*-tests.log). SDK board/bench/demo builds pass
(/tmp/rad-control-*-build.log), images0x123860/0x60770/0x1224b0. Entry maximum
program/RAM cases pass; no buffer/node/code capacities or safety timing reduced.
No new full-suite or physical validation claim; earlier native CAN/current-
monitor and sleep-interrupted long-test audits remain open.

Final pairing refinement adds matching32-byte readback before publishing code.
Unreadable or acknowledged-corrupt writes revoke the unpublished candidate;
code remains zero. SIM fault mode4 tests successful-but-corrupt storage, without
changing production hardware APIs. Final five related groups pass SIM/UBSan/
native (/tmp/rad-control-readback-*-tests.log), including70 CLI Python cases.
Final SDK3 builds are /tmp/rad-control-readback-*-build.log. Earlier scoped11/7
group evidence above remains the appropriate legacy/owner compatibility scope;
no full-suite claim is inferred from these checks.

NEXT: extend FlowChannel/atomic owner and USB priority; radio RX/pre-auth round;
application MAC verification before any dedup/keepalive/proxy; priority-selected
raw TX signing/partial pinning/unsigned cache and packet paging overhead; actual
Wi-Fi gateway forwarding and encrypted BLE GATT; factory-reset key/ACK lifecycle;
full192-CAN-subscription + maximum-code + active-radio memory/timing audit.
Radio remains OFF at boot and wireless Flow traffic still undispatched.
Full-ticket count102/106, physical provisioning/flash/tests deferred.

## Mutual radio pairing core — 15 December 2026

Implemented the actual HAL-backed pairing/handshake service and Python client.
A physical-USB-authorized caller generates16random code bytes, derives a32-byte
PSK bound to board UID and publishes code only after persistence. Old stored key
and both in-RAM sessions are revoked first. Any failed/ambiguous commit wipes
output and retries revoke; a failed revoke latches blocked until successful
explicit revocation. No caller/Flow ownership permission is implied by this
private service. Production radio stays OFF and undispatched.

Both peers contribute fresh32-byte nonces. Full HMAC proofs bind UID, session,
transport and both nonces under distinct challenge/client/accept phase domains.
The host verifies its own nonce and board proof before replying, then acceptance
before exposing Frame keys, preventing recorded board responses from authenticating
a fresh client. Effective Frame KDF nonce is a domain-separated SHA256 of transport
and both nonces. Five-second monotonic deadlines cannot be refreshed by duplicate
begin; failed pending proofs tombstone the generation. Replayed completed proofs
do not reset live Frame counters. Late old callbacks cannot alter new sessions;
HAL-proven new CONNECTED supersedes even an unread old disconnect. Rereading PSK
at acceptance fences removed/unreadable credentials. See RADIO_PAIRING.md.

Added radio_security_seal_raw for trusted unsigned codec/cache bytes, without
another full Frame. Canonical field3 insertion matches the existing zero-tag
MAC exactly; top-level malformed/overlapping/oversized/presealed input fails
without consuming TX counter. Nested input is trusted codec output, not receive
admission. Future Flow MUST sign once after priority selection/pinning in Comm,
retain sealed bytes through partial TX and cache unsigned logical replies, so
priority/reply retries cannot replay or reorder signed counters. This also avoids
TX-lock -> shared-Frame-lock inversion. Those queue integration changes remain
pending, not implemented merely by having this primitive.

Ten C pairing cases, four Python client cases and actual C/Python HAL-backed
handshake/512-byte payload/reconnect/replay/revoke exchange pass. Independent
Python PSK/proof/effective-nonce vectors agree with C. Raw signer tests cover
maximal UID/request IDs and fresh counters for a repeated unsigned cache entry.
Nine scoped security/credentials/checksum groups pass SIM, UBSan and native
(/tmp/rad-pairing-complete-*-tests.log); SDK board/bench/demo compiles new pairing
and signing code (/tmp/rad-pairing-verified-*-build.log). These do NOT prove full
Flow dispatch, BLE RF, factory provisioning or physical encryption/entropy.
No new full-suite result is substituted for the prior sleep-interrupted runs.

Native CAN audit: all silent proxy/endpoint error exits now print the failed
line, state and available Safety history. Optional SBB_SIM_TRACE_RESET logs each
context/engine join; no trace unless explicitly enabled. History inspection is
skipped when Safety was never created. One actual five-context native run passed
and joined every worker (/tmp/can-audit-native-trace.log); no stack sample was
needed. This is diagnostic progress, NOT a causal fix or closure of the previous
intermittent native CAN/current-monitor audit. Keep that requirement open.

Remaining radio integration: typed control/handshake protobuf + CLI; USB-only
pair/revoke permissions; one Flow owner/epoch and USB priority; pre-auth-only
handshake dispatch; radio TX wrapping and unsigned replay cache; Wi-Fi-to-CAN
forwarding/resealing; encrypted BLE GATT; factory-reset/repair RAM invalidation;
combined192-CAN-subscription + maximum-code + active-radio memory/timing budget.
Full-ticket checkpoint remains102/106; hardware/flash remains deferred.

## Protected radio credential HAL — 15 December 2026

Implemented separate24KiB radio_sec at0x374000 without moving prior partitions.
Actual ESP NVS uses explicit AES-XTS configuration derived with hardware HMAC
from dedicated keyID3; purpose HMAC_UP and read/key-write/purpose-write protection
must already be present. No eFuse generation/write, root/UID/default-key fallback
or default-NVS conversion/erase. Generic KV rejects0x0070; the radio-only blob is
exactly32bytes. Missing root/old partition fails closed for pairing while USB/CAN
boot remains valid. Getter wipes on error. Erase requires no root and only touches
radio_sec. Both KV reset paths revoke first; calibration0x60..0x6F is preserved.
No automatic recovery erase is performed on open/HMAC/NVS failures.

Bounded hardware random reads require a started Wi-Fi RF operation, with modem
sleep disabled in station mode. No SAR-ADC entropy changes. Actual shared
pre/post operation fence wipes results on RF stop, disable or stop/start races;
SDK STOP events invalidate entropy too. SIM explicitly models protected storage
and deterministic entropy, including restart freshness and ambiguous commits.
It is not a hardware encryption or entropy-quality measurement.

Seven credential/fence C cases and five actual-platform SDK-policy cases pass
onSIM/UBSan/native. The harness compiles production hal_radio_secret_esp32s3.c
against a boundary with no eFuse-write/plain-init/default-NVS/key-generation API,
checks all root gates, independent HMAC-derived cfg, failures, zeroing and erase.
Detailed policy/provisioning constraints: platform/radio_core/CREDENTIALS.md.

FullSIM83/83 passed in /tmp/rad-credentials-active-sim.log. FullUBSan82/82 passed
before final RF-fence/policy/socket-fixture refinements; those refinements pass
scopedUBSan/native (/tmp/rad-credentials-entropy-*-tests.log and awake/native log).
Later fullUBSan83 had only network timeouts during Mac maintenance sleep; actual
power logs show902–904-second sleep intervals matching the bursts. Network
success/disconnect rechecks pass; isolated hang recheck again printed its success
message but timed out918.25s during another sleep interval
(/tmp/rad-credentials-ub-hang-final.log). Final fullUBSan83 is NOT certified.
Idle/activity assertions did NOT reliably prevent battery Maintenance Sleep.
TCP backpressure fixture now waits boundedly for real pending bytes rather than
assuming50 immediate pumps delivered1400bytes; all exact-byte checks remain.

ESP32 board/bench/demo builds pass (/tmp/rad-credentials-final-*-build.log),
images0x121c90/0x60770/0x120930. Mixed native26 run had CAN failure and health
fixture timeout. Health passes its isolated3.02s recheck; CAN endpoint/teardown
still fails or times out and remains a mandatory causal audit. Its stdout
`0 514 0` is the demo topic514 value0, NOT evidence of fault0x0202. No native
full-suite pass, CAN fix, physical encryption/entropy or hardware test is claimed.

This completes a HAL foundation, NOT wireless pairing/Flow/BLE integration.
Pairing must authenticate a fresh challenge, wipe active sessions/queued bytes
before revocation/re-pair/reset, and fail closed on ambiguous write/revoke errors.
Full-ticket count remains102/106; RAD-01 physical gate and all prior audits open.

## Radio authentication primitive — 15 December 2026

Implemented incremental HMAC-SHA-256 (RFC4231 vectors, context wipe) and the
RAD-01 canonical zero-tag Frame MAC profile, with streaming nanopb encoding.
No extra full Frame, heap or canonical packet copy. Separate directional keys
bind board UID, session ID and fresh32-byte challenge. Strict canonical byte
comparison rejects duplicate/unknown fields and overlong varints. Fixed16-byte
MAC comparison precedes RX commit; no replay, backwards counter or wrap. Failed
encode does not consume TX counter. Failed input clears decoded output.

Python tools/radio_auth.py implements the same profile. A test-only fixed-key
C peer exchanges20 messages with Python, including512-byte binary firmware
chunks, rejects tampered/repeated/noncanonical messages, and validates replies
in the opposite direction. It is never linked to production. Seven C security
cases cover every-byte tampering/truncation, UID/key/challenge/session/direction,
canonical ambiguity, disabled sessions, failed encoding and UINT64_MAX.
Protocol details and independent golden vector are in RADIO_SECURITY.md/tests.

Software: fullSIM79/79 and UBSan79/79 (/tmp/rad-security-full-{sim,ub}.log).
Subsequently added Python and cross-language cases pass on SIM, UBSan and
native; scoped checksum/security/client/cross-language native4/4 and UBSan4/4
(/tmp/rad-security-{twin,ubsan}-cross-tests.log). ESP32 board/bench/demo built
and compiled both new C sources (/tmp/rad-security-*-build.log).
An accidentally included native virtual-time Flow fixture failed its exact
2000000us assertion (actual2001569us), /tmp/rad-security-twin-final-tests.log.
That fixture is validated in deterministicSIM/UB; no native full-suite pass is
claimed. The separately tracked intermittent CAN/current issue remains open.

This is NOT a pairing/handshake/persistence or wireless-dispatch completion.
The caller must authenticate a fresh hardware challenge before session start,
keep queued sealed bytes immutable through partial TX, and wipe on disconnect,
USB preemption/reset/revocation. Production radio stays OFF and undispatched.
Next: protected randomness/credentials, handshake/protocol, single Flow owner,
Wi-Fi/BLE integration and required full-goal audits. Count remains102/106.

## Radio transport foundations — 15 December 2026

The shared radio stream core and SIM backend enforce bounded queues, distinct
operation/connection generations, partial TX, atomic RX fragments, reserved
control events and stale-callback fences. The actual shared POSIX/lwIP TCP pump
retains pending bytes on backpressure and closes old sockets before reusing a
link. The ESP32-S3 Wi-Fi backend owns asynchronous SDK/netif/socket lifecycle
in a platform worker: WPA2 AP/station, RAM-only driver configuration, explicit
SDK failure propagation, IP-loss/reconnect and deadline handling. Radio is off
at boot and is NOT yet dispatched into Flow. These foundations do not complete
RAD-02, RAD-03 or RAD-04: production BLE, wireless ownership, pairing and
anti-replay remain required before exposing wireless control. RAD-01 proposal
and separately compiled probe are in the Vault; actual physical measurements
remain unexecuted and deferred.

Adding Wi-Fi exposed archive-order and internal-static-DRAM constraints.
app_main is rooted explicitly and application libraries receive a third scan,
following ESP-IDF circular-dependency guidance. Task-only Bus/CAN tables use
counted HAL PSRAM; IRQ/RMT storage stays internal. Pulse middleware staging is
allocated per operation: TX can release it after both HAL implementations'
documented snapshot; RX remains borrowed through cancellation/notice pressure
until actual completion. Allocation failure releases resource reservations.

Four duplicate4752-byte producer Frames were removed from capture, recorder,
settings and debug. They build into the existing locked Flow scratch and send
encoded copies, preserving frozen data, epochs, retained Samples ownership,
queue backpressure and debugger snapshot IDs. Every acquired scratch is sent
or released, including errors; pointers are not read after unlocking.

The bytecode verifier normally retains its dense16-bit block-state table. If
that metadata cannot fit even one type state plus the existing8192-byte reserve,
a lossless byte table with run-compressed full16-bit escapes is used. It has no
255-state cap, does not fold the test's jumps or skip joins, and retains the
same CALL/RET, full-state comparisons and work budget. Escape growth also
preserves the8192-byte reserve and unwinds on errors. Maximum65535-byte graph
checks include301 distinct local-type vectors, a valid backedge, an invalid
extended-state join and a long repeated extended-ID run. Startup PSRAM2000663B,
maximum verification peak2088126B including the additional14KiB transport reserve
in the existing maximum-program test, within2MiB. This does not yet prove the
separate192-active-CAN-subscription + maximum-code + active-radio combined budget.

Final software evidence: SIM78/78 (41.15s) and UBSan78/78 (42.54s), logs
/tmp/rad104-memory-fixed-final-{sim,ub}-tests.log; native thread groups25/25
(96.61s), /tmp/rad104-memory-fixed-final-native-tests.log. Native maximum upload
now passes; the earlier real maximum-program OOM regression is corrected.
The invalid topology unit boot order was corrected: each virtual board now
initializes Bus before registry, matching actual firmware startup. Six TCP
loopback cases cover actual socket fragments, partial TX, RX-full suffixes,
reconnect, disable and IP-loss/listener restart; radio native concurrency covers
10000 ordered packets and late callbacks. Shared-frame tests verify immutable
queued bytes and unlock on both failed send and explicit release.

ESP32 board/bench/demo builds passed in
/tmp/rad104-compact-{board,bench,demo}-build.log (images0x121870/0x60750/0x120510).
These are host/build checks, not physical Wi-Fi execution. The previously
reproduced intermittent CAN/current-monitor native failure is NOT considered
fixed merely because this full run passed. Its causal audit remains mandatory,
alongside TimeSync7168 unequal clocks, SetRows owner/lifecycle, CAN collision
jitter, ADC calibration/mux, generator HAL_BUSY health, recorder wrap and the
full192-subscription memory budget. No capacity, hardware threshold or verifier
reserve was reduced. No hardware flash or physical tests have run.

## Latest checkpoint: FW-03/04 (#101–102)

USB firmware uploads are staged and verified on the gateway, including foreign
Frame destinations. The additive FirmwareBegin.boards field is an explicit
UID list (1..32 distinct nonzero UIDs, at most 31 remote); the master is moved
last. The default empty list preserves single-target/local use. Other foreign
Flow requests still tunnel. Unknown/ambiguous plans fail before erase; chunks
and End remain bound to the original destination. CLI --targets supplies the
list and gateway-only Hello does not require the target's Flow handshake.

The master exposes only its immutable verified inactive image through standard
file.Read 408. Standard ExecuteCommand 435 / 65533 carries the canonical ASCII
filename with hardware, size and full SHA; no binary metadata extends that RPC.
Receivers obtain the same completed Runtime stop/Hi-Z barrier, erase the other
slot, pull 256-byte blocks with 500 ms / three attempts, enforce exact EOF,
verify transport SHA and full flash readback, persist identity, select a trial,
and reuse FW-02 healthy startup/rollback. They need no USB/Hello.

The master advances only after vendor ExecuteCommand 0x5B01 returns exact size
and SHA proof from the target after a confirmed healthy boot. Private NVS key
0x0053 holds a CRC-protected 48-byte FWC1 record written before selecting the
trial. The proof checks the recorded actual running slot, no active trial and
incremental stored-image SHA (4096 bytes/round, 256-byte scratch). Missing/torn
records, rollback and old-image prefix aliases never produce proof. Key 0x0070
remains reserved for radio. Record failure prevents slot selection.

CAN callbacks only copy bounded work or replay immutable encoded replies.
Comm performs lifecycle/flash work; source UID/node/lifetime and serial-tagged
permits fence responses. The complete wire, private-key and lifecycle contract
is middleware/firmware_update/PROTOCOL.md. Disconnect finishes only the current
admitted remote and halts the remaining plan; later Hello does not auto-resume.
A failed remote prevents later remotes and the gateway from starting.

Master/target state uses HAL PSRAM rather than static internal DRAM. The host
allocation tracker was enlarged from 32 to 512 entries: the old artificial block
count caused a real network fixture to fail while below its 2 MiB byte budget.
The byte limit remains enforced. The IO allocation-failure test now exhausts
the byte budget explicitly rather than depending on that bookkeeping count.
No libCanard upstream source was changed. Maximum 192 subscriptions plus maximum
code/RAM still needs the independent full-goal budget audit below.

Software checks: 76/76 full SIM and 76/76 UBSan groups; board/bench/demo ESP32 builds;
CLI local-UID reporting also passed separately in /tmp/fw102-final-cli-tests.log
and /tmp/fw102-final-cli-ub-tests.log; scoped native can_threads, health_threads, firmware_boot_threads and
program_threads (4/4, /tmp/fw102-native-tests.log). New isolated tests cover
manifest/plan/master/target/proof; USB cases include failed identity persistence.
Five firmware_network cases use THREE separate full firmware processes, real
HAL USB/CAN frames, actual discovery and stop barriers,2 MiB PSRAM, persistent
simulated slots/NVS and unequal reboot clocks. They prove remotes 200/300 then
master 100 despite list [200,100,300], remote confirmed-image proof, CAN cut,
valid-CRC corrupt file, 30 s hung trial/rollback, and USB unplug completing only
the current target. Final run logs are /tmp/fw102-ready-{sim,ub}-tests.log and
/tmp/fw102-final-{board,bench,demo}-build.log. These use a fake 10 KiB image and do
not prove actual execution of an ESP binary. Physical acceptance remains final.

Next implement RAD-01..04 (#103–106), then finish the mandatory audits: native
CAN/current-monitor timing failure (no 3 ms relaxation or skipped/red-to-green
relabel), TimeSync 7168 with unequal boot clocks, SetRows owner/lifecycle,
node-ID collision jitter, ADC calibration 0x63 and mux restoration, generator
HAL_BUSY health 500 ms, recorder 32-bit wrap and full 192 subscription/max-code/RAM
budget. The pre-existing native red test and uncertified ASan execution remain
as documented in the previous checkpoint; four scoped native passes are not a
full-native success claim. No hardware flash or physical tests have run.

## Previous checkpoint: FW-02 (#100)

A running trial is confirmed only after all initialization steps and all
requested contexts were created and completed their first round, the System
watchdog was armed, Flow was initialized, and ModeManager reached a
completed Idle/Normal/Standby/Safe mode, and Health is not stopping. No USB
connection is required. Recovery/Boot/Updating and startup after 30 seconds
cannot confirm a trial. Entry publishes startup readiness only after the final
successful context creation; Comm owns the confirmation and flash operation.

An independent 30-second trial-boot timer is armed before firmware_start in the
ESP entry and also in the common entry. It uses time since reset, cannot be
extended by repeated start, and remains active during a startup stall even
before the five contexts exist. The callback inhibits MCU-controlled outputs
and requests restart; successful confirmation cancels it. This complements the
existing one-second task/health watchdog; it does not relax that watchdog.
The simulated native timer starts its clock engine even without any firmware
queue/context, and its metadata snapshots use atomic running-boot fields.

The simulator now matches the two-stage boot contract: hal_boot_slot selects
the NEXT image without changing boot_info for the running image; first restart
enters the trial, only a second unconfirmed restart rolls back. Confirmation
preserves the new slot across future restarts. The USB tests now inspect the
actual running slot separately from selection and from the requested restart.

A successful confirmation produces one unsolicited Result OK; rollback's
last_trial_failed produces one Error FW_BOOT_FAILED at the first Flow link of
that boot. Both use a small tracked TX marker in the existing queue/shared Frame
scratch. Queue-full, priority eviction, partial writes and session loss retry
until complete delivery. Delivery survives logical session reset, preventing a
second notice when Hello arrives before the producer observes completion.
This does not consume proxy receipts or the retained Samples lease.

PC evidence: ten real boot/Flow cases and a new native-thread boot test cover
confirmation without USB, restart/rollback, readiness/deadline, failed hardware
startup, blocked/evicted notifications, session loss and no duplicate notice.
The native test separately proves deadline expiry without queues/contexts and
confirmation after all five concurrent contexts start. Current final runs are
/tmp/fw100-ready-final-{tests,ub-tests,twin-tests}.log; the latter deliberately
names only boot/startup/health/program groups and is not an all-native claim.
ESP32 logs: /tmp/fw100-ready-{board,bench,demo}-build.log. Final scoped results:
66/66 SIM (44.22 s), 66/66 UBSan (45.53 s), boot/startup/health/program native
4/4 (10.31 s), and board/bench/demo ESP32 builds passed. The full native run in /tmp/fw100-final-twin-tests.log
passed 23/24 and failed can_tunnel_threads with PWR_READING_FAILED/row isolation.
An isolated rerun also failed; an independently rebuilt checkpoint-99 copy
reproduced the same failure (/tmp/fw100-baseline99-tests.log). This pre-existing
CAN/current-monitor timing issue remains REQUIRED full-goal audit work, not a
skipped/passed test or proof of a host-only cause. No 3 ms limit was changed. Additional AddressSanitizer execution is not certified here: the
boot test times out at 30 s, and even a trivial puts/return sanitizer probe times
out without output. UBSan and ordinary/native execution are separate evidence.
Actual ESP trial/rollback, a deliberately stalled firmware image, power loss
and electrical timing remain untested; all hardware tests stay at the end.

## Previous checkpoint: FW-01 (#99)


FirmwareBegin/Chunk/End now use the actual Flow transport, CRC/index/reply
cache and a Comm-owned inactive-slot writer. Hardware identity is generated as
FIRMWARE_HARDWARE from decisions.yaml and is also returned by Hello. Empty,
oversized (>1536 KiB), wrong-hardware and unconfirmed-trial uploads are refused
before erasing. Transport SHA-256 and a second hash of the stored bytes must
both match before selecting the opposite slot for a trial boot.

The system event 0x0020 requests a ModeManager/ProgramManager Runtime barrier.
It holds execution, cancels devices/captures/generators, detaches rows and waits
for actual Hi-Z readback and peripheral quiescence. It retains the attached VM,
user topics, saved package, settings and topology. Only its successful
acknowledgement authorizes erase. Erase is limited to one 4 KiB sector per Comm
round; verification reads at most 4 KiB using a 256-byte scratch buffer. No large
image allocation or scheduler call lives in the middleware.

The guarded firmware workflow can enter Updating from Idle, Normal, Standby or
Safe after the barrier, and can leave an aborted update for Idle or Standby.
These are private lifecycle edges; ordinary public mode requests retain the
canonical matrix. Start, package/topology changes, settings writes and other
mutations are refused while updating. Abort releases the barrier without
restarting the old program. A previously dormant saved program remains
unloaded; it is not turned into a resumable attached program.

Every pre-commit writer step checks the Flow session/link. Physical disconnect
or a fresh logical Hello discards the candidate and logs FW_TRANSFER_INTERRUPTED.
Errors never select a boot slot. A verified image selects a trial slot, queues
Result OK and restarts after at least 100 ms and completion of queued transport
output. Disconnect after that commit does not cancel the selected trial.
The CLI command is `flow_cli.py firmware build/board/backbone.bin` (hardware
backbone by default; optional --hardware and --version). It sends 512-byte
chunks with CRC and validates each next_index acknowledgement.

Verification: 10 private writer tests, 12 actual USB/Runtime/storage lifecycle
tests, existing package lifecycle tests including three firmware barrier cases,
CLI cross-language codec/sequence tests and hardware-definition validation.
Final validation: 65/65 SIM groups (20.41 s), 65/65 UBSan groups (20.88 s),
23/23 native-thread groups (94.51 s), and board/bench/demo ESP32 builds passed.
Logs: /tmp/fw99-final-{tests,ub-tests,twin-tests}.log and
/tmp/fw99-final-{board,bench,demo}-build.log. No hardware run is included. The fake 10 KiB image proves the simulator's
boot selection/restart contract, not execution of an ESP binary. Physical flash,
power loss, electrical isolation, MCU timing and first boot/rollback remain
unexecuted; first-boot confirmation is FW-02, then master/target CAN FW-03/04.
RADIO #103..106 and the previously recorded full-goal audits still follow.

## Previous checkpoint: CAN-05 (#98)


The repository now has demo_temp_a.sbs, demo_led_b.sbs and demo_topology.json.
A uses the shared TMP102 bytecode driver, B waits for the logical temperature,
reads its quality and sends LED on/off commands. Only GOOD and greater than
28 C turns it on; exactly 28 C, stale and unreachable turn it off. The actual
LED bytecode driver configures row 2 as GPIO OUTPUT with VPORT gates HiZ and
publishes its state. Source quality is visible at topic 0x0202.

The common TMP102 template takes an assembly polling constant. The original
DRV-01 example retains 250 ms; CAN-05 observes available registers at a 25 ms
interval. Initial warmup and the 8 Hz continuous conversion mode remain. Faster
reads do not make physical conversions or thermal response faster. Software
latency tests begin with a new available register value, not heat applied to a
physical sensor; the heat-to-LED requirement remains for the final bench stage.

The acceptance runs two independent processes containing two complete firmware
instances, each capped at 2 MiB PSRAM. All five contexts are stepped in each;
these are deterministic contexts, not a claim of native-thread concurrency.
The real Flow Client, USB/COBS/CRC, topology transfers and service-200 tunnel
install ordinary packages on A and B through A's USB. GetInfo, Heartbeat and
TopologySummary come from the actual boards, with raw CAN output forwarded in
conservative 400 us frame slots. No temperature/LED handlers are replaced by
success stubs. Fresh logical sessions between PC commands are exercised.

Five temperatures include negative values, equality at the threshold and
changes at different polling phases. Register-change-to-LED is at most 26.7 ms
and publication-to-LED is 0.6 ms in this model, below 50 ms. After A disappears,
B's value and application report UNREACHABLE and its still-healthy local LED
driver writes off. GPIO direction, state topic, HiZ gates and driver READY are
checked, so unrelated Safety isolation cannot satisfy the off assertion.
Physical electrical/MCU timing is not proved by these measurements. Initial
model clocks are aligned; unequal boots and common-time synchronization 7168
remain explicitly required in the full audit, not claimed by this checkpoint.

CLI accepts --board before or after a subcommand and topology as an alias for
topology-apply. load --start uploads and activates before closing its one Flow
session; a new Hello otherwise invalidates READY upload authorization. Plain
load still verifies without activation. Transaction-status queries preserve the
existing logical session by sending no Hello, and report loss when it expired.
Both wrapper selection and real live-transaction inspection are tested.

Current validation: 64 SIM groups and 64 UBSan groups, including the two-process
acceptance, typed package checks, original TMP102 regression and CLI tests;
three ESP32 variants compile cleanly. Evidence: /tmp/can98-final2-*.log and
/tmp/can98-final-{board,bench,demo}-build.log. Production C and native context
implementation are unchanged; their last full native run remains 23/23 at
checkpoint 97. No new native concurrency claim is made for this example.
Remote CI, flash and physical two-board tests have not run. The native monitor
intermittency documented in CAN-04 remains in the full timing audit.

Next: FW-01 (#99), FW-02..04 (#100..102), then the remaining backlog through
#106 and the requirement-by-requirement audit. Hardware validation stays last.

## Previous checkpoint: PWR-02 (#97)

PowerQuota subject 1990 carries the generated four-byte reserved/available mA
payload at priority 4. A board announces its reservation after changes and every
second; only a local USB Flow controller advertises a nonzero total. The default
total is 1500 mA. The master's internal power_set_available_ma API accepts a
nonzero uint16 total while USB-linked; it is separate from local user-current
setting 0x11. If multiple totals are announced, the lowest confirmed UID wins,
including the full uint64 UID range. This is the specified announced-sum budget,
not an atomic allocator across boards or CAN authentication.

Confirmed GetInfo lifetimes and the first HAL frame timestamp fence node reuse
and pre-confirmation queued announcements. Unknown, malformed, future and old
announcements cannot alter the budget. A stale announcement from an identity
that remains present causes new claims to fail closed; loss/replacement removes
that identity's old reservation. All 31 remote slots and uint16 arithmetic are
bounded. Budget grants are additional admission checks; D2 user/fixed current
limits, real measurements and physical current protection remain independent.

Safety permission checks are pure. The actual held VCC dispatch reserves 300 mA
once per row under a lock, rechecking after enqueue. Competing claims cannot
bypass the dispatch check; repeating the check cannot consume another 300 mA.
Turning gates off or accepting an OFF write does not free current. Only a
successful actual HiZ readback releases the row claim, including verified
shutdown. Failed/ambiguous isolation retains it. Manual API claims have separate
accounting, so releasing one cannot free a row's live reservation.

Runtime/Safety mark a dirty version and wake CAN with a correctly sized internal
CanFrame marker; only CAN publishes. Queue-full keeps grants and publication
work for retry. Observer callbacks run outside the quota lock and update current
UID reservations in the board inventory. Repeated values do not advance its
generation; unknown and LOST identities cannot overwrite it. Flow `boards`
already exposes quota_ma. PWR_QUOTA_DENIED is also logged for Flow at most once
per second, with requested mA and total mA (or -1 for uncertain announcements).

Validation: 62/62 SIM groups, 62/62 UBSan groups and 23/23 native groups pass,
including the new native current-budget concurrency test. The allocator suite has
12 cases, plus three actual CAN/USB wire cases, actual Safety dispatch/HiZ
readback, first-frame timestamp and inventory tests. Eight simultaneous claims
admit exactly five at the 1500 mA limit; 8000 concurrent manual/row operations
stay bounded and release all claims. Real wire acceptance proves 1000 mA total,
800 mA already used and a rejected 500 mA request. All three ESP32 variants
compile; final evidence is /tmp/power97-final2-*.log. Remote CI has not run.

The full startup now includes quota state and its CAN subscription. Maximum
65535-byte program cases still fit 2 MiB PSRAM with the existing additional
14 KiB dynamic budget and unchanged 8 KiB verifier reserve: startup 1,975,255,
verification peak 2,086,179 bytes. This is a PC allocation proof for those cases,
not a claim that every maximum dynamic subscription fits simultaneously.

The native current-monitor timing intermittency described in CAN-04 remains
explicitly tracked for the full audit; no failed run was relabeled as success.
Flash, physical multi-board power/current and electrical timing tests remain
unexecuted and deferred to the final board stage. Next: CAN-05 (#98).

## Previous checkpoint: CAN-04 (#96)

Foreign Flow requests now traverse Cyphal service 200 without executing at the
USB gateway. GetInfo-confirmed UID/node/lifetime routes are independent of
expected topology. Unknown UIDs return COM_UNKNOWN_BOARD; stale or replaced
identities cannot inherit jobs. CAN callbacks retain bounded wire data; Comm
owns full decoding and Flow dispatch. One USB/CAN controller owns a session.
A fresh local Hello id starts a logical session even without USB detach; an
identical Hello retry preserves its session.

ReadRows has a real production handler returning all 16 rows. Voltage comes
only from completed measurements at most 100 ms old; otherwise it is NaN.
Status reads never configure or sample ADC pins. The later manual-row audit
adds SetRows with Runtime/session/readback fencing; see the latest section.

Short reads use ordinary RPC replies. Other operations acknowledge receipt
before dispatch and deliver their real result separately; eight compact deferred
records leave wire buffers available for those results. Reverse notifications
and Samples wait for complete USB delivery before ACK. Results wait for the
gateway's same-session cache. Queue pressure, lost ACKs, disconnects, competing
controllers, old frames and reordered receipt/results are covered. This is
bounded session replay protection, not persistence across reboot or CAN auth.

Service 200 transfer IDs are quarantined for 3001 ms, including cancellation,
startup and local-node changes. Admission may wait four seconds; an admitted
RPC has a separate one-second wire deadline. Internal keepalives consume no
client ids. The PC tool selects --board, checks local then remote Hello, filters
source UIDs, labels remote notifications, retries transport failures with exact
bytes/id within one deadline, and accepts only identical duplicate trace chunks.
Remote download time budgets include CAN transfer time; explicit limits remain.

Evidence: 60 deterministic tests, 60 UBSan tests, native context tests and all
three ESP32 variants; see /tmp/tunnel96-verified-*.log. The wire suite has 19
cases, including an actual four-second capture, real ReadRows, the 32-transfer
wrap, cold startup, lost reset ACK, eight deferred jobs and malformed bodies.
Two native firmware boots exercise gateway/endpoint roles through independent
CAN encoders and all five contexts. Native long-capture repetition found the
Mac background scheduler could exceed the real 3 ms power freshness limit;
Safety correctly isolated the row (PWR_READING_FAILED). macOS simulator threads
now request appropriate QoS. Ten full-speed repetitions passed, but a later
loaded run still exceeded the host deadline. The long native test therefore
explicitly uses four host microseconds per firmware microsecond: all timestamps,
queue waits, timers, HAL delays and acquisition counts retain the same firmware
units. Its clock contract checks delays, empty queue timeout, timer delivery,
reset and refusal to change scale after initialization. This exercises all five
native threads and the full four-second/4000-sample acquisition; it is not proof
of MCU timing. Failure diagnostics retain row state, result code and Safety
history; no firmware safety deadline was changed or failure ignored. Occasional
native runs still report PWR_READING_FAILED and MEAS_ROW_NOT_READY. One measured
failure had a maximum engine sleep below 1 ms, so host timer oversleep alone has
not been proved as its cause; context/transaction scheduling remains an explicit
timing investigation for the full audit and final bench stage. A passing run
proves that run's acquisition, not real-time reliability under every host load.

The maximum 65535-byte program cases still fit 2 MiB PSRAM with an additional
14 KiB dynamic command/tunnel budget: startup 1,973,327 bytes, verification peak
2,087,498 bytes. Two redundant full Frame log/black-box buffers were replaced
with the existing shared reply scratch; payload, capture and VM limits remain.
This does not prove all maximum dynamic CAN subscriptions simultaneously.

Hardware flash, physical CAN/USB acquisition and electrical timing remain
unexecuted and deferred to the final board stage. Remote CI has not run.
Next: PWR-02 (#97), then CAN-05 and firmware update tickets through #106.

## Previous checkpoint: DEV-04 (#95)

Logical device commands work locally or through Cyphal service 201. Only the
owning board validates its DriverDef; a caller/reader needs no local driver.
Runtime owns driver admission, registry state and retained VM completions.
CAN callbacks retain bounded metadata. Three immutable same-TID attempts share
one 100 ms deadline; cached results suppress duplicate execution. Request and
response permits, peer lifetimes, register epochs, frame ages and Start/Resume
cutoffs reject stale operations. Transfer IDs resynchronize for about 2.1 s;
the individual VM wait remains bounded to 100 ms. See tools/FLOW_CLI.md for
capacities and the explicit duplicate-horizon limits.

Remote READY follows a new, valid RECEIVED value, not presence or delayed
notification order. Exact 64-bit commit ordinals preserve post-return data and
reject late pre-return observations. Missing peers remain UNREACHABLE; a
coalesced loss cannot retain old READY. Command-only devices may become READY
from a timely success, locally or remotely. Remote staleness never queues a
local driver reset. DeviceEntry.node is only a refreshed read cache; every
command resolves its UID/lifetime again.

Verified: 59 SIM suites, 59 UBSan suites, 21 native context tests, the dedicated
demo-watchdog test, three ESP32 builds and linked IRAM/DRAM placement. The new
remote-command executable has 24 wire/VM cases; the registry has 22 cases. The
five-context native acceptance covers a caller without DriverDef, an actual
VM driver with lost-reply/duplicate suppression, and a reader without local
driver that loses/reacquires a peer. Maximum 65535-byte NOP/JMP/dead-RET test
packages fit 2 MiB with an additional 9 KiB command-resource budget; measured
startup is 1,974,879 bytes and verification peak is 2,083,930 bytes. This does
not assert all possible maximum dynamic subscriptions simultaneously.

Final evidence: /tmp/remote-devices-final95b-*.log. No physical flash, CAN, LED
or timing test has run; these remain deferred by user instruction. Remote CI
has not run. Next: CAN-04 (#96).

## Previous checkpoint: TOP-03 (#94)

Committed expected UIDs are compared with confirmed present/SILENT identities.
ISA major, GetInfo firmware major and the full 32-bit topology version must
match. Read-only Cyphal service 202 TopologySummary echoes a challenge and UID;
Heartbeat modulo 256 alone never proves equality. Missing/incompatible sources
cannot supply shared signal values. Remote registry state uses a Runtime
mailbox, exposes UNREACHABLE immediately, and recovers only to STARTING.

TopologyDiff notifications and explicit reads freeze complete reports with
snapshot/generation, cursors and group totals: up to 32 expected plus 32 extra
UIDs, at most eight UIDs per group per page. Queue eviction/partial USB output
retry, session reset and CLI validation prevent silent truncation. Semantic
changes notify; unchanged heartbeat timestamps do not cause duplicate reports.
The CLI command is topology-diff; see tools/FLOW_CLI.md for the wire contract.

Verified: 58 SIM suites, 58 UBSan suites, 20 native context tests, the dedicated
demo-watchdog test and three ESP32 builds, plus linked IRAM/DRAM placement.
Topology discovery includes 19 acceptance cases; Python/C CLI interop includes
42 cases. The native test verifies complete-version proofs, a lost board,
Flow comparison and Runtime registry state with all five contexts active and
2 MiB PSRAM. A later CLI-only bounds check was independently retested.
No physical CAN, flash, timing or hardware validation has run. Next: DEV-04 (#95).

## Previous checkpoint: TOP-02 (#93)

Persistent topology, bounded full-plan transfer and the CLI are implemented.
Comm validates and prepares storage; Runtime quiesces hardware, rebuilds the
registry and binds topics/drivers, then waits for the durable decision before
resuming. Saved topology precedes saved and embedded packages. Corrupt topology
enters Safe; explicit repair preserves packages/settings/calibration.

Verified: A/B roles, reboot, moving a device without uploading code again,
rollback, lost readback/unknown durable outcome, full 32-board/32-device/
192-signal/32-subscriber plans, duplicate packets, disconnect/expiry, USB
backpressure and same-version idempotence. Constant device references proven
by the verifier are checked before accepting code and before replacing its
topology; computed IDs retain mandatory Runtime checks. Canonical ordering
preserves UID references. A lost UID may be retired only after a committed
replacement stops referring to it and invalidates old routing.

Final validation: 58 host suites, 58 UBSan suites, 20 native context tests,
one deliberately-blocking demo watchdog test, three ESP32 builds and both
IRAM placement checks pass. No physical tests, flash, commits or pushes ran.
Startup PSRAM is 1968519 bytes; recorded maximum verification peak is 2087810
bytes within 2 MiB. Remote CI has not run. Next: TOP-03 (#94).

## Sources

- Backlog and manual: `/Users/andreapiccini/Desktop/VAULT_ARCHITETTURA_FIRMWARE`
  (Italian), **106 tickets**. Andrea supplied this path in this session;
  verified `moc_backlog.md` has 106 tickets. The other Desktop vault
  `architettura_firmware_spaghettilab` is the older 101-ticket edition.
- Every source file and function cites its backlog ticket id
  (e.g. `Backlog: HAL-02`). Commit messages start with the ticket id.

## How to build and test

```sh
# once: tools for the PC build and the definitions generator (FND-02)
pip install pyyaml nanopb==0.4.9 grpcio-tools nunavut==2.3.1   # grpcio-tools provides protoc
cmake --preset sim && cmake --build --preset sim && ctest --preset sim

# board (ESP-IDF 5.5.x, verified with 5.5.4, active: . $IDF_PATH/export.sh; run the same pip install
# inside the ESP-IDF Python environment)
cmake --preset board && cmake --build --preset board
cmake --build --preset board --target flash
cmake --preset bench && cmake --build --preset bench --target flash   # bench firmware
```

Each ESP-IDF preset keeps its own `sdkconfig` in `build/<preset>/`
(`sdkconfig.defaults`, plus `sdkconfig.bench` for the bench: console on USB).
In the agent container ESP-IDF 5.3.2 was installed with newer Python tools;
there the build needs `IDF_COMPONENT_MANAGER=0` and
`-DPYTHON_DEPS_CHECKED=1` (not needed with a normal installation).

Version: `git tag v0.1.0` then configure again (FND-05).

## Ticket status (order = manual chapter 12 "Percorso")

"PC" = unit tests green with `ctest --preset sim`. "builds" = the board /
bench firmware compiles with ESP-IDF 5.3.2. "bench" = the acceptance rows
that need the real board: **none has been run yet** (no hardware access).

| # | Ticket | Status | Notes |
|---|--------|--------|-------|
| 1 | FND-01 folders and empty modules | done, PC | `tools/new_module.py <group> <name>` creates a module |
| 2 | FND-04 sim and board builds | done, PC + builds | |
| 3 | FND-05 version from git tag | done, PC + builds | |
| 4 | FND-06 SDK includes blocked above HAL | done | |
| 5 | FND-07 bench firmware | done, builds; bench to do | `hello` |
| 6 | FND-02 definitions shared with Flow | done, PC | see deviations |
| 7 | FND-03 CI | done (not run: no GitHub push) | `.github/workflows/ci.yml` |
| 8 | HAL-01 HAL interfaces | done, PC | `lib/common/include/hal_types.h`, `hal/<f>/include/hal_<f>.h` |
| 9 | HAL-02 simulated platform | done, PC | `platform/sim/`, controls in `sim_control.h` |
| 10 | HAL-03 time, watchdog, restart (micro) | done, builds; bench to do | bench: `time`, `reason`, `restart`, `wdt_starve`, `timer N` |
| 11 | CTX-01 contexts at power-on | done, PC + builds; bench to do | `app/entry/contexts.c`; module calls are `TODO(<ticket>)` |
| 12 | HAL-08 USB | done, builds; bench to do | `tools/usb_echo.py` |
| 13 | HAL-10 persistent memory and slots | done, builds; bench to do | `partitions.csv`; bench: `kv_set`, `kv_get`, `part_write`, `part_read`, `boot_info`, `retained_*`, `starve` |
| 14 | HAL-11 Backbone BSP tables | done, PC | `bsp/backbone/` |
| 15 | HAL-04 pins and analog (micro) | done, builds; bench to do | bench: `pin_read`, `pin_write`, `mv`, `stream` |
| 16 | HAL-05 I2C, SPI, UART without blocking | done, builds; bench to do | one platform task per bus; bench: `i2c`, `bus_return_time` |
| 17 | HAL-06 pulses (RMT) | done, PC (`pulse_symbols`) + builds; bench to do | bench: `pulse_square`, `onewire_reset` |
| 18 | HAL-07 PWM and edge capture | done, builds; bench to do | bench: `pwm`, `pwm_stop`, `capture`, `ref` |
| 19 | HAL-09 CAN (TWAI) | done, builds; bench to do | 500 kbit/s; bench: `can_send`, `can_count`, `can_state` |
| 20 | HAL-12 interrupts with immediate part | done, PC + builds; bench to do | ring in `hal_system_esp32s3.c`; bench: `irq R`, `irq_stats` |
| 21 | HAL-13 LED chain | done, builds; bench to do | `hal_led_strip_esp32s3.c`; bench: `leds R G B`, `leds_rainbow S` |
| 22 | LOG-01 minimal log | done, PC + builds | `middleware/diagnostics`; started first in `firmware_start` |
| 23 | BUS-01 declare, publish, read | done, PC + builds | `lib/common/include/sbb_types.h`, `middleware/internal_bus`; system topics from generated `system_topic_table` |
| 24 | BUS-02 event queues | done, PC + builds | `next_event`, `unsubscribe`, `set_wake_hook`, `dropped` |
| 25 | BUS-03 filters | done, PC + builds | deadband, max rate, threshold |
| 26 | BUS-04 interrupt dispatcher | done, PC + builds | first call of `round_runtime`; IRQ notices go to the runtime queue |
| 27 | BUS-05 quality | done, PC + builds | every 100 ms in `round_system` |
| 28 | VM-00 assembler for test packages | done, PC | `tools/asm/` (README = `.sbs` syntax), `definitions/isa.yaml`, `test/programs/`, `sbb_test_program()` |
| 29 | VM-01 package in memory, contexts | done, PC + builds | `app/interpreter`; big zone from `hal_big_alloc` in `firmware_start` |
| 30 | VM-02 local instructions | done, PC + builds | `ops_local.c`, `test/interpreter/test_ops_local.c` |
| 31 | VM-03 one turn | done, PC + builds | `interpreter_run_turn` |
| 32 | VM-04 jumps, calls, returns | done, PC + builds | `ops_control.c` |
| 33 | VM-05 SYSCALL services | done, PC + builds | `services.c`, `svc_time.c`, `svc_bus.c`, `svc_buf.c`, `test_services.c` |
| 34 | VM-06 traps | done, PC + builds | event 0x0006 + log record |
| 35 | SCH-01 scheduler round | done, PC + builds | bounded round-robin, runtime queue, heartbeat integration stub |
| 36 | SCH-02 time and topic waits | done, PC + builds | results pushed atomically; per-topic delivery preserves unrelated queued events |
| 37 | SCH-03 operation completion and timeout | done, PC + builds | routed through runtime; interpreter allocates ids; late completions ignored |
| 38 | SCH-04 start, stop, pause/resume, slow round | done, PC + builds | commands between turns, 0xF004 with slowest pt and duration; row-detach stub |
| 39 | VM-07 counter and digital twin | implemented, PC; physical acceptance pending | deterministic twin green; POSIX mode works but host jitter exceeded ±1 ms under build load; `demo` builds, not flashed |
| 40 | COM-01 protobuf / COBS / CRC-32 | done, PC + builds | `sbb_` namespace; shared `checksum` module; all 53 body tags, three data variants, COBS boundaries/corruption |
| 41 | COM-02 Flow receive/dispatch | done, PC + builds | byte reassembly, Hello/Info, handler table, factory identity, comm integration |
| 42 | COM-03 priority TX | done, PC + builds | 4 KB queue, 64 descriptors, bounded flush, partial writes, eviction, loss counter |
| 43 | COM-04 chunks and reply memory | done, PC + builds | ordered/CRC-checked chunks, 8 cached replies, 16 pending deferred requests |
| 44 | COM-05 link lifecycle | done, PC + builds | protocol-1 handshake, Ping/Pong, 3 s timeout, hooks, periodic flow_link |
| 45 | COM-06 bus-to-Flow bridge | done, PC + builds | up to 64 subscriptions, filtered batches, events, owned/writable writes, disconnect cleanup |
| 46 | PRG-01 package reception | done, PC + builds; physical tests at end | inactive-slot writes, streaming SHA-256, exact chunk sizes, disconnect cancellation |
| 47 | PRG-02 bytecode verifier | done, PC + builds | V1..V7, typed CFG and CALL/RET summaries, bounded transient PSRAM scratch |
| 48 | PRG-03 swap, trial, rollback | done, PC + builds; physical tests at end | runtime-only replacement, 5 s trial, trap/safety rollback, commit failure recovery |
| 49 | PRG-04 delete | done, PC + builds; physical tests at end | confirmed runtime detach, comm erasure, persisted empty slot |
| 50 | PRG-05 boot saved program | done, PC + builds; physical tests at end | CRC + verifier before boot; corrupt slot falls back to empty/Idle |
| 51 | PWR-01 periodic voltage/current | implemented, PC + builds; physical tests at end | asynchronous INA226 startup, calibrated readings, failure/staleness checks |
| 52 | SAF-01 threshold evaluator | implemented, PC + builds; physical tests at end | effective limit, 80% warning, latched trip after >10 ms continuous overload |
| 53 | SAF-03 safety-owned row requests | implemented, PC + builds; physical tests at end | 16 copied requests, dispatch/completion revalidation, locked rows, completion backpressure |
| 54 | ROW-01 safe row gates | implemented, PC + builds; physical tests at end | TCA9555 safe latch before outputs, break-before-make writes, register readback, bench commands |
| 55 | ROW-02 row mode state machine | implemented, PC + builds; physical tests at end | settle/readback, analog verification, runtime-only fault handling, syscalls, asynchronous loader isolation barrier |
| 56 | ROW-03 matrix nets | implemented, PC + builds; physical tests at end | documented CH446 serial sequence, Y7-only nets, matrix-aware isolation and driver exclusion |
| 57 | ROW-04 VPORT selection | implemented, PC + builds; physical tests at end | 5/5/10 ms asynchronous sequence, voltage verification, comm-only persistence |
| 58 | LED-01 row colors | implemented, PC + builds; physical tests at end | 50 Hz palette, fault blink, brightness/current cap, pending-transfer protection |
| 59 | SAF-02 immediate intervention | core implemented, PC + builds + ELF placement; physical tests at end | latched ISR inhibit, urgent gate/matrix isolation, history and automatic USB Fault; live limit API follows SAF-04 |
| 60 | SAF-04 recovery and mutable limit | **next** | verify cause/physical isolation, rate limit, stale-request epochs, safe replay of requested modes |

## Current ticket and exact next step

E0, E1 (except RAD-01), E2, VM-00..06, SCH-01..04 and COM-01 are
implemented. COM-02..06 and PRG-01..05 are implemented as well. VM-07's implementation is present; its real-board comparison
is not done. **The firmware as a whole is not complete.** E5..E11 and
future E12 remain to be implemented/validated (47 implementation tickets after SAF-02 core; live limit integration continues in SAF-04).

**Andrea's instruction, 12 December:** physical-board tests will be done at
end of implementation. Continue software work and PC/build checks without
requiring intermediate flashing or hardware acceptance.

Next implementation: **SAF-04**, using the 106-ticket vault above, followed
by the E5 safety/row tickets in the "Percorso" order. No later epic has
been silently marked done because its placeholder init test passes.

New build/run instructions are in `README.md`. `cmake --preset twin`
builds POSIX-threaded `backbone_twin`; `sim` remains the deterministic test
build. `demo` embeds a local `.sbs` through `SBB_DEMO_PACKAGE`, starts the
normal entry/runtime, and prints `relative_time_us topic value`. There are
no new application dependencies in the bench or hardware HAL.

Operation IDs now belong to the interpreter. Completed IDs can be reused;
IDs whose operation timed out remain reserved until the HAL completion or
confirmed cancellation (`interpreter_release_operation`). This avoids a
late completion waking another operation after counter wrap. The resource
owner must still cancel/free hardware work (IO-03/04).

Modules are initialized once per boot/reset. Bus and diagnostics `_init`
create fresh locks so a simulation reset cannot leave dangling lock handles.
There is no general in-place module reinitialization lifecycle yet.

Test packages: write `.sbs` files in `test/programs/` and use
`sbb_test_program(<test> <file>)` in `test/<module>/test.cmake`.
The program manager now declares package topics at runtime replacement.
Standalone interpreter tests/demo still declare their own local fixtures.

### Local verification on 12 December 2026

- PC: 34/34 CTest groups pass, including scheduler, startup completion
  routing, all transport message variants and both ten-second demo programs.
- Scheduler: fairness, infinite loop coexistence, wait deadlines/wrap,
  event/value delivery, filtered samples, topic and operation timeouts,
  late completions, 40,000 operation allocations across id wrap, stack
  overflow trap, stop between turns and slow-round log.
- ESP32-S3: `board`, `bench` and `demo` compile with local ESP-IDF **5.5.4**.
  `IDF_COMPONENT_MANAGER=0` is needed on this Mac; no managed dependencies.
  Previous 5.3.2 acceptance applies to the earlier implementation only.
  New changes have not been tested with the CI's 5.3.2 image.
- POSIX-thread twin produced 100 publications in ten seconds. An initial
  run met ±1 ms; a subsequent run during parallel compilation had a 15.691 ms
  delayed sample. Host wall-clock timing is not deterministic; this is not
  evidence of board timing acceptance.
- UndefinedBehaviorSanitizer: a separate instrumented build passes 34/34
  CTest groups.
- AddressSanitizer binaries hang during runtime initialization, including
  unchanged placeholder tests. Two timed-out probes were stopped; no passing
  address-sanitizer result is claimed.
- No flashing, physical-board tests, GitHub push or CI run was performed.

Pattern for a micro HAL ticket: add `platform/esp32s3/hal_<f>_esp32s3.c`
(picked up by the glob in `platform/esp32s3/CMakeLists.txt`), add the ESP-IDF
components to its `REQUIRES`, add `bench/bench_<f>.c` + declarations in
`bench.h` + rows in `bench_table.c`, then build `board` and `bench`.

## Deviations from the tickets (to confirm with Andrea)

- FND-02: proto fields `int` / `real` / `bytes` of `Value` and `Write` are
  named `int_value` / `real_value` / `bytes_value` (`int` is a C keyword;
  field numbers unchanged, wire format identical).
- FND-02: `pip install nanopb==0.4.9` does not bring `protoc`; also
  `grpcio-tools` is needed.
- FND-02: error severity (info / error / fault, D70) is not a column of the
  catalogue; it was derived from the "reaction" column (Q-SEV).
- FND-02: f32 settings store min/max/default in milli-units in the YAML
  (e.g. gain 0.9-1.1 -> 900-1100).
- FND-02: `published.lock` also lists topics and settings (ticket mentions
  errors, services, messages).
- FND-02: `flow.pb.h` is generated in `lib/generated/include/` (ticket says
  `lib/generated/`), so it is on the include path.
- FND-03: `test_support` is created in FND-04 already because every module
  test includes it.
- FND-04: tests that are not named after a module (e.g. `hal_headers`,
  `platform_sim`, `bsp_backbone`) add their libraries in `test/<m>/test.cmake`.
- HAL-02: one sim file per family except `hal_pin_sim.c` (pin + analog) and
  `hal_misc_sim.c` (pulse, pwm_capture, led_strip, radio). Extra controls:
  `sim_get_matrix`, `sim_restart_requested`, `sim_watchdog_fired`,
  `sim_get_leds`, `sim_set_memory_free`, `sim_set_cpu_load`, `sim_get_signal`.
  A bus transaction to a missing address returns ERR_OK and the completion
  carries HAL_NO_ACK. Simulated flash writes only clear bits (like NOR).
  `SBB_SIM_THREADS` (threads for the digital twin) is left for VM-07.
- HAL-03: `CONFIG_FREERTOS_HZ=1000` and run-time stats added to
  `sdkconfig.defaults` (1 ms queue timeouts, `hal_cpu_load`).
- HAL-08: `SDKCONFIG` per preset (`build/<preset>/sdkconfig`) so board and
  bench do not share one sdkconfig.
- HAL-10: `trial` of `hal_boot_slot` is implicit: with rollback enabled every
  new image starts "pending verify".
- HAL-11: UART expansion pins are not in the hardware map: TXD0/RXD0
  (GPIO43/44, shared with SPI MOSI/MISO) assumed (Q-UART).
- HAL-04: the continuous stream (`hal_analog_stream`) works only on ADC1
  rows; ADC2 rows return HAL_INVALID_PARAM for streams (Q-ADC2). One-shot
  reads on ADC2 return HAL_BUSY when the radio holds ADC2.
- HAL-07: the reference voltage (`hal_analog_write`, sigma-delta on
  GEN_PWM) lives in `hal_analog_esp32s3.c` / HAL-07 commit.
- HAL-12: the immediate part is `IRAM_ATTR` but the GPIO ISR service is
  installed without `ESP_INTR_FLAG_IRAM` (handlers do not run while flash
  cache is off). Bench statistics come from `platform_esp32s3.h`
  (`esp32s3_irq_stats`), not from the HAL.
- HAL-13: the 300 µs reset is a second RMT transaction (copy encoder); the
  completion is sent when it ends.
- LOG-01: protothread sources (0x80 + n) and any source above 30 share the
  last entry of the 32-entry level table (the ticket has `levels[32]` but
  sources go up to 0x9F). `diagnostics_set_level` on such a source sets
  the shared level.
- BUS-01: `Event` keeps 24 B by putting `reserved2` before `timestamp_us`
  (in the manual order the struct would be padded to 32 B). Publish checks
  the length (4 B for INT / REAL, 1-8 for BYTES) -> SYS_INVALID_VALUE.
  The FND-02 generator now also emits `system_topic_table[]`
  (`SystemTopicInfo`, owners checked against the log sources).
- BUS-02: value topics also wake their subscribers (changed flag) through
  the wake hook; system actions run for values and events, after the lock is
  released. Extra function `internal_bus_dropped`.
- BUS-03: the first value after subscribing always passes the filters.
- BUS-04: interrupt topics are published with owner `LOG_SOURCE_HAL` (the
  ticket says "owner 0 (system)", but the system topics `row_edge_*` are
  owned by `hal`); user topics fed by interrupts must be declared with owner
  `LOG_SOURCE_HAL`.
- BUS-05: `internal_bus_set_source_lost` takes the RemoteBoard index (u8),
  not a u64; extra function `internal_bus_set_received` for CAN-03.
- VM-00: the `.sbs` syntax is not in the manual; it is defined in
  `tools/asm/README.md` (directives `.chapter`, `.function`, `.const`,
  `.buffer`, `.topic`, `.resource`, `.command`, `.header`, `.bytes`).
  `--map` lines are `<offset in section 7> <line>`. `isa_table.py` also has
  the service ids and units. Generated headers are `<name>_sbp.h`.
- VM-01: the big buffer zone is given by `interpreter_set_big_zone`
  (allocated by `app/entry` with `hal_big_alloc`) instead of a static array
  (768 KB does not fit in internal RAM). Non-autostart protothread chapters
  get a context in state DONE. Extra limit: 64 buffers per package.
- VM-05: all services are api_level 1, so no per-service level check yet.
  `wait_topic` with timeout 0 = no timeout (Q-WAITTOPIC: the convention says
  "0 = D15 default", but D15 only has bus / pulse timeouts). CRC-8 of
  `buf_crc8`: MSB first, init 0x00, no final XOR (Q-CRC8). Each protothread
  gets one bus subscriber on first use (`pt_subscriber[]`).
- Git author: Andrea Piccini <88668484+andreapiccini@users.noreply.github.com>
  (GitHub noreply address). Change with `git config user.email` if needed.
- The empty `app/main.c` created by hand before FND-01 is not part of the
  module structure (`app/entry/` is the entry point); it is left untracked.

## Open questions

- Q-UART: which pins does the UART expansion use? SPI MOSI/MISO are on
  TXD0/RXD0 (GPIO43/44), which is also the default console UART0, and HAL-08
  moves the board console to UART0: conflict to resolve on the hardware.
- Q-VPORTSEL: active level of VPORT_SEL (1 = 5 V assumed in `board.c`).

- Q-SEV: confirm the severity of each error code (`definitions/errors.yaml`).
- D94 / D95: implementation follows the exact 106-ticket vault Andrea
  identified; no separate architecture confirmation was requested.
- CH446Q matrix command protocol: "to be measured" (needed by ROW-03).
- Fixed current limit 1700 mA, matrix R_on 50 ohm, total quota 1500 mA:
  "to be measured" (`user_current_limit_ma` max = 1700 for now).
- ADC2 on ESP32-S3 conflicts with Wi-Fi: check which rows use ADC2 (HAL-04).
- Board and bench firmware compile (ESP-IDF 5.3.2 in the agent container,
  no warnings) but were never flashed or run: first thing to do on a Mac
  with ESP-IDF 5.3 is `bench` + the acceptance rows of HAL-03 ... HAL-13.

## Additional integration decisions (SCH-01..04 / VM-07 / COM-01)

- Commands use 16 slots, following D85 / `contesti_esecuzione`; one detailed
  SCH-01 table says 8. `RuntimeCommand` and documented scheduler entry points
  are present, with an additional optional reply callback for later handlers.
- Bus wake hooks only notify runtime; they never mutate VM stacks from a
  publisher's thread (C1). Actual topic results are consumed in runtime.
- Subscriber identity remains private to the interpreter, allocated lazily
  by VM-05. It need not equal a protothread index (a system subscriber may
  have been registered first).
- Operation results are pushed as `[HAL status, length]`; topic waits return
  `[value, status]`, with IO_TIMEOUT for a topic timeout. Result buffer and
  stack are checked atomically; overflow uses the normal VM trap path.
- Stop clears contexts/waits and calls `row_manager_detach_all`; the latter
  and `health_supervisor_heartbeat` are intentional backlog stubs for ROW-02
  and HLT-01, not completed hardware safety/supervision implementations.
- `sbb` replaces the original protobuf package name `spaghetti.flow` as
  required by COM-01. Field numbers/wire format remain identical; nanopb
  option names and generated-type tests were updated together.
- Shared CRC helper takes a finalized running checksum (initial argument 0),
  matching Python's `zlib.crc32` chaining convention.

## COM-02..06 continuation — 12 December 2026

- Flow is initialized by `contexts_start` after the comm queue exists and
  before any execution context starts. Future app modules must register
  their handlers after `flow_channel_init` and before contexts launch.
  `program_manager_init` and boot registration now run in this startup
  phase. Future app modules must use the same phase before contexts launch.
- `comm` always calls `flow_channel_round`, including receive timeouts, so
  pending TX, 50 ms batches and the 3 s link deadline keep progressing.
- The stable simulated unique id is `0x5350424241434B01`; the micro uses its
  factory MAC as a zero-extended, big-endian integer.
- A protocol-1 Hello establishes the link. USB_CONNECTED alone does not.
  Only Hello is accepted before negotiation; incoming commands need a
  nonzero request id and an empty security field on USB.
- Unknown local handlers return COM_UNKNOWN_MESSAGE. Remote targets and
  CHANNEL_CAN_TUNNEL return COM_UNKNOWN_BOARD until CAN-04 is implemented.
- TX holds at most 4096 encoded bytes and 64 packet descriptors. Higher
  priorities can evict older, less important notifications; a packet already
  partly sent cannot be preempted or evicted. HAL writes run outside the
  TX lock. A dropped partial stream is terminated with a zero for resync.
- Eight replies are cached, including when a full output queue rejects the
  immediate send. Cache lookup and the 16-entry deferred-request reservation
  are atomic, preventing duplicate runtime execution before its first reply.
  A handler must eventually reply; future app link hooks must invalidate
  their pending work when the session disconnects.
- LoadBegin/FirmwareBegin handlers reply themselves. Chunk handlers run
  synchronously in comm and reply only on error; otherwise the channel
  advances its expected index and sends Ack. A failed chunk write never
  advances. Package verification/storage belongs to PRG/FW, not the channel.
- Disconnect clears cached replies, partial input, chunk tracking, Flow
  subscriptions, pending batches and queued events. Flow-owned topics become
  UNREACHABLE until published again. flow_link is refreshed every second
  to match its declared period and avoid becoming STALE during keepalives.
- Values are sent in groups of at most eight every 50 ms. This conservatively
  fits all wire variants inside CODEC_MAX_PACKET=600. The manual's 1 KB batch
  threshold cannot fit in one transport packet; no new fragmentation format
  was invented. The current schema only specifies numbered Load/Firmware
  chunks; generic oversized Topology transfer remains a later contract gap.
- Subscribe.threshold uses NaN to disable threshold filtering, as in VM-05.
  Write/Emit require both OWNER_FLOW and TOPIC_FLAG_WRITABLE, and a matching
  topic kind and value format. This preserves ownership rule S1.
- Tests: 17 Flow acceptance/boundary tests and startup Hello/idle-timeout
  integration, plus a POSIX test with four simultaneous producers delivering
  400 replies intact through five-byte USB writes. Normal and UBSan suites
  pass 34/34 groups; threaded stress passes separately. board/bench/demo
  compile with ESP-IDF 5.5.4. No physical USB or board acceptance performed.

## PRG-01..05 continuation — 12 December 2026

### Scope and checks

- Software implementation reached ticket 50/106. The user explicitly chose
  to defer physical-board tests until the end. No flash or hardware test was
  attempted or used as a gate for these tickets.
- 36/36 normal CTest groups and 36/36 UndefinedBehaviorSanitizer groups pass.
  New cases include standard SHA-256 vectors (empty, abc, 56-byte vector,
  million a's), 15 full-loader/lifecycle cases, and seven verifier cases
  including 300 mutated packages, repeated scratch allocation/release,
  buffer limits, and a 65,535-byte code section.
- Separate POSIX tests pass: four Flow producers deliver 400 intact replies;
  real comm/runtime threads receive USB upload, verify it and finish the
  actual five-second trial/commit. No manually stepping a threaded runtime.
- board, bench and demo compile on ESP-IDF 5.5.4. The earlier CI version
  5.3.2 and physical flash/cache-pause timing have not been retested.

### Program reception and verification

- A package may total 128 KB; its code section is limited by the format's
  u16 count (65,535 representable bytes, within the 64 KB architecture cap).
  PRG-01 contains a contradictory acceptance example rejecting 70 KB total;
  implementation follows its algorithm, D82, partition sizes and package
  header's 128 KB cap. A 70 KB LoadBegin is intentionally accepted.
- Incoming data is written only to the non-active slot. Each chunk must be
  exactly min(512, remaining), at the next expected byte offset. Failed
  writes do not advance either the loader digest or the channel Ack index.
- LoadEnd requires exact total length, SHA-256, matching advertised versions,
  header CRC and full verifier success. PACKAGE_READY (new enum value 7)
  represents a verified candidate awaiting Start; it does not execute yet.
- The verifier checks header/section bounds and overlap, chapter/code/buffer/
  topic limits, every opcode and operand, branches onto instruction starts,
  function ownership, indexes, declared metadata and resources. The internal
  I2C bus is unavailable as a user bytecode resource.
- Type states pack 32 stack cells and 16 locals into 13 bytes per code byte.
  CALL/RET use structural return reachability and typed continuation merges,
  rather than treating a call as stack-neutral. Recursive control flow
  converges; the runtime still traps at its eight-level return-stack limit.
- Globals have one package-wide type; a second flow pass catches traversal-
  order dependencies. Literal topic operands are checked against declaration/
  subscription metadata; concrete topic reads get the declared value type.
  Dynamic/ambiguous numeric reads conservatively produce a numeric union,
  which cannot enter concrete int/float arithmetic without a type proof.
  Runtime resource/ownership checks remain mandatory for dynamic arguments.
- Verification is capped at 20 million work steps and uses at most about
  1.09 MiB scratch at maximal code size, released after every call with the
  new HAL hal_big_free. Allocation failure rejects safely. Service argument/
  result signatures and opcode pops/pushes now come from the YAML generator.

### Runtime, persistence and recovery

- Start/Stop/Delete reach runtime through the scheduler's external-command
  hook, between turns. A program epoch ends the current round after swap,
  preventing the old round's context count from running new contexts.
- Replacement stops old contexts, calls row detach, removes user topics and
  protothread subscribers, clears VM contexts while retaining outstanding
  HAL-operation reservations, resets I/O/device registries, loads the new
  slot and declares its topics. Row application and actual device instances
  remain ROW-02/DEV-01 work; those existing modules are still stubs.
- Flow detects bus program-epoch changes and discards obsolete user-topic
  observations. System topics, system actions and Flow subscriber identity
  survive replacement. Late old IRQ/IO resource cancellation must be handled
  by the later row/I/O implementations, not by resetting operation ids.
- The five-second trial fails on any protothread trap or safety-fault event;
  publisher callbacks touch atomics only. Rollback reloads the previous slot
  or goes empty/Idle, preserving a previously stopped program as stopped.
- Confirmation writes SHA/name metadata before the active-slot byte (the
  commit point). A failed NVS write queues runtime rollback and reports the
  error. The previous slot remains untouched during upload and trial.
- A queued, not-yet-executed transition is cancelled by disconnect. A trial
  already running continues and may commit without Flow; its old-session
  response is suppressed. Busy transitions cannot be overwritten by a new
  upload or Delete. Status reads runtime-produced snapshots under a lock;
  its running list is limited to 16 by the existing protobuf schema.
- Delete requires confirmation. Runtime first detaches/unloads; comm then
  persists slot=0xFF before erasing both slots. A power loss after that
  commit cannot restart the deleted program. Unrelated settings/topology
  remain intact. Error results are returned if persistence/erase fails.
- Boot maps the saved slot, checks CRC and runs the same verifier before
  queuing runtime startup, without a new trial. Corruption logs PRG_INTEGRITY
  and leaves the board empty/Idle. SYS-01/SYS-03 will add mode/crash policy.

### Build fix discovered during verification

- Concurrent presets previously collided on lib/generated/nanopb_tmp.
  The generator now owns a unique temporary directory per invocation and
  publishes complete files atomically, retaining unchanged output files.
  A deterministic two-worker regression test exercises this collision.
- Definition inputs and generator scripts now trigger CMake reconfiguration,
  so changed service/opcode metadata cannot leave stale generated headers.

- Explicit demo/twin packages bypass persisted boot selection; the production
  board build still boots the confirmed slot. A regression test preserves the
  saved slot while proving an explicit one-second demo was not replaced by
  the saved 100 ms counter.

- Status.board_mode still belongs to SYS-01/mode_manager; this stage fills
  package state and runtime snapshots, leaving that future mode field at
  its schema default. The obsolete raw operation-id counter was removed;
  future services must use interpreter_begin_operation's reserved namespace.


## PWR-01 / SAF-01 continuation — 12 December 2026

- Software implementation reached ticket 52/106; 54 implementation tickets
  remain. Physical acceptance remains deferred by Andrea's instruction.
- INA226 startup writes CONFIG=0x4097 (one average, 332 us bus and shunt,
  continuous) and CAL=2048, then allows a full conversion before sampling.
  The configuration follows TI's INA226 datasheet, register descriptions:
  https://www.ti.com/lit/ds/symlink/ina226.pdf .
- Startup is deliberately asynchronous rather than blocking on queue_receive:
  deterministic HAL queue waits do not advance simulated time. Until startup
  completes, power_last_reading returns PWR_READING_FAILED; safety disables
  VPORT and never enables it. A missing monitor does not prevent diagnostics
  and communication from starting.
- The safety context starts a voltage/current pair every 1 ms when idle,
  and chains its two completions without waiting for another timer. Acquisition
  may be delayed by real I2C traffic; no hard real-time claim is made before
  hardware measurements. Buffer storage remains owned until actual completion.
- Conversion uses signed 62.5 uA current and unsigned 1.25 mV bus voltage.
  Factory f32 gains are stored as actual 0.9..1.1 values (default 1.0);
  system.yaml represents their metadata bounds/default in milli-units.
  Current offset is stored in mA, range -10..10. See the correction below. Invalid/nonfinite/out-of-range keys fall
  back to defaults. Snapshots are protected by a HAL lock.
- Two consecutive failed pairs invalidate the reading. Samples older than
  3 ms, and register pairs taking longer than 3 ms, fail closed. A late/lost
  completion never causes active transfer buffers to be reused. Values are
  published to topics 1/2 no faster than every 100 ms.
- SAF-01 obtains fixed limits through hal_board_limits, without middleware
  depending on the BSP. The effective limit is min(fixed,user), default user
  300 mA. Magnitude is compared in integer microamps so exact 80% / 100%
  boundaries do not change due to float noise. Reverse current is protected.
- More than 10 ms of fresh, uninterrupted over-limit samples latches TRIPPED;
  short pulses reset when current drops. Repeated evaluation of one sample
  cannot advance the filter. Missing/stale data interrupts continuity and
  disables VPORT. A trip also disables VPORT and cannot clear automatically.
- This stage does NOT implement isolation of all rows, alert ISR, fault
  events, recovery or the permission/request queue: SAF-02/03/04 are still
  outstanding. Do not equate SAF-01 with the complete safety subsystem.
- Simulated I2C now supports word-indexed registers and sensor removal;
  accepted concurrent transfers retain separate descriptors, fixing the old
  single-descriptor overwrite. A short atomic lock protects descriptors from
  the POSIX completion thread. The simulator still models fixed 100 us
  transfers, not physical bus arbitration or analog conversion waveforms.
- Eight power and seven safety tests cover conversion, negative current,
  factory/default calibration, absent/unplugged/reconnected devices, stale
  and delayed samples, publish throttling, overlapping bus reads, short and
  sustained overloads, exact boundaries, user/fixed limits and latched trips.
- Validation: 36/36 normal CTest groups and 36/36 UBSan groups pass, plus
  both POSIX Flow/program lifecycle tests. board/bench/demo compile on
  ESP-IDF 5.5.4. No flash, multimeter comparison or physical timing test.


## SAF-03 / ROW-01 continuation — 13 December 2026

- Software implementation reached ticket 54/106; 52 implementation tickets
  remain. Hardware acceptance remains deferred, including oscilloscope checks.
- safety_supervisor accepts copied GateRequest values in a 16-slot queue.
  Permission validates row/mode, latched trip, locked-row mask and a fresh
  power measurement. Inter-board quota remains the future PWR-02 policy.
- Permissions are checked at submission and dispatch. A change in permission
  during an active operation triggers a Hi-Z operation before returning the
  original error. Hi-Z requests remain available while tripped, locked or
  missing a measurement. allow_change itself still rejects changes in those
  conditions, including FREE: isolation is the explicit request exception.
- Only one supervisor-owned HAL gate operation is in flight. Its completion
  returns to the safety context with the supervisor owner tag; the original
  operation id is restored when relaying the result. A full requester queue
  retains the result and pauses further dispatch rather than losing it.
  Immediate HAL_BUSY retains/revalidates the request. Work per round is bounded.
- A dedicated ESP platform worker serializes row operations. All TCA9555
  traffic goes through the existing hal_bus_transfer internal-I2C queue/task;
  it does not create a second I2C controller or independent driver instance.
  The worker waits only inside platform code, retaining live transfer buffers.
- First use writes 0x5555 to both output latches (0x20/0x22), then makes both
  direction registers outputs. Changes write the selected row Hi-Z first,
  then its requested state. Other rows retain their shadowed latch values.
  Readback uses actual output registers, rejects P-low/N-high combinations,
  and updates the shadow. I2C failure invalidates initialization and disables
  VPORT; retry starts again from safe latches. Hardware reset while outputs
  are active remains a physical/fault-policy validation concern.
- Register layout follows TI TCA9555 datasheet SCPS200E, sections 9.6/9.7:
  https://www.ti.com/lit/ds/symlink/tca9555.pdf . GPIO mapping/active polarity
  follows the existing Backbone BSP. No physical mapping validation claimed.
- The simulator performs two asynchronous writes and records latch history
  (up to 1024 writes). It rejects overlapping gate operations rather than
  overwriting active descriptors. ESP instead queues platform operations;
  the supervisor uses one active request on either platform.
- Bench commands gates R vcc/gnd/hiz and gates_read R were added and compiled;
  they have not been executed on hardware. Matrix on ESP explicitly returns
  HAL_FORBIDDEN until ROW-03 supplies its datasheet-verified implementation.
- Tests cover all source/target gate-state pairs across 16 rows (576 recorded
  writes), no forbidden intermediate latch, completion ordering, readback,
  invalid inputs, copied requests, queue capacity, stale/locked/tripped
  revalidation, in-flight isolation, and completion-queue backpressure.
- Validation: 36/36 normal and 36/36 UBSan groups pass, plus both POSIX Flow/
  program lifecycle tests. board/bench/demo compile on ESP-IDF 5.5.4. No flash.
- ROW-02 must implement mode transitions, pin/analog verification and syscall
  completion shapes. Crucially, program_manager's current detach_all stub
  must become an asynchronous barrier before swapping/deleting programs.
  Do not simply replace it with a fire-and-forget gate request.
- SAF-02/04 remain outstanding: full fault isolation, immediate alert ISR,
  intervention events/history and explicit recovery are not complete yet.


## ROW-02 continuation — 13 December 2026

- Software implementation reached ticket 55/106; 51 implementation tickets
  remain. Hardware acceptance remains deferred by Andrea's instruction.
- RowStatus snapshots are copied under a HAL lock. Runtime owns per-row
  transitions and receives row-owned HAL completions (owner 0x02). Safety
  now serializes actual gate-register reads as well as gate writes.
- Every mode change first switches the MCU pin to INPUT, requests Hi-Z,
  waits 1 ms after completion, applies the target gates, waits another 1 ms,
  then reads the actual gates. POWER requires a fresh VPORT measurement and
  row voltage >=90% of VPORT; GROUND requires <=10%. Invalid readback or
  voltage triggers Hi-Z cleanup and FAULT; no success before confirmation.
- INPUT/OUTPUT retain Hi-Z gates. OUTPUT starts with its GPIO latch low,
  then enables the MCU output only after gate verification. Isolation also
  rechecks that the MCU can be placed in INPUT, not merely that the expander
  reads Hi-Z. NET remains rejected until ROW-03.
- Init starts an all-row isolation barrier because external expanders may
  retain latches across an MCU reset. Program turns do not run before that
  barrier succeeds. A failed barrier leaves the VM stopped; the current
  health/mode stubs do not yet implement the final SYS safe/recovery policy.
- detach(mask)/detach_all are asynchronous and idempotent while active.
  They cancel in-flight row changes without overwriting live read buffers;
  detach_status stays HAL_BUSY until every selected row is confirmed Hi-Z.
  Cancellation errors sent to old callers are distinct from isolation failure.
- A safety_fault SYSTEM_ACTION only latches an atomic row mask. Runtime
  consumes it, locks the rows and requests isolation. row_changed emits the
  documented six-byte payload after completion. Full immediate fault action,
  alert ISR and recovery remain SAF-02/04, not completed by this ticket.
- configure_row / row_state services check the package's declared row and
  chapter. Configure uses reserved interpreter operation ids and returns one
  result; operational refusals return status, undeclared resources trap.
  recover currently returns SAF_RECOVER_REFUSED until SAF-04 implements the
  required checks. No permissive recovery stub was introduced.
- Scheduler completion/timeout paths respect the service's result_count,
  retaining the existing two-result behavior for other asynchronous work.
  A row-operation timeout requests isolation and suspends further VM turns
  until the barrier finishes. Late results do not resume the old wait twice;
  operation reservations remain until terminal completion. Completed-row id
  associations are acknowledged/cleared before an id can be reused.
- The standalone scheduler initialized with NULL still supports isolated
  VM tests/wake binding without owning row hardware. Production passes its
  runtime queue at initialization and enforces the row barrier throughout
  each round, including after a timeout or external command starts isolation.
- Program swap, Stop, Delete and rollback now stop VM turns first and wait
  for the row barrier in runtime. Only then may topics/VM bindings be removed,
  new code start, a stop complete or Delete authorize flash erasure in comm.
  Failed isolation unloads/stops the VM and reports an error while preserving
  both slots and the persisted active slot. Tests prove no early erase/ack.
- Disconnect cancels commands that have not started. A transition already
  isolating rows continues, and any response to its old link is suppressed;
  this uses the same policy as a trial already running. Restoration also
  passes through the asynchronous barrier. Previously stopped programs remain
  stopped when restored. The trial timer starts after actual isolation/load.
- The simulated twin starts its ten-second observation window after initial
  isolation; deterministic integration tests now pump safety completions as
  well as runtime. No simulated-time waits were added to firmware modules.
- Ten row tests cover state/event/settle timing, POWER/GROUND voltage checks,
  all-row cancellation barriers, runtime-deferred faults, resource checks,
  one-result service completion/timeouts, MCU output disable and stuck gate
  readback. Two added loader tests prove Delete waits for isolation and a
  readback failure preserves flash. A new POSIX test configures a real row
  service then publishes a fault and waits for physical simulated isolation.
- Validation: 36/36 normal and 36/36 UBSan groups pass, plus three POSIX tests
  (Flow concurrency, upload/trial/commit, row configuration/fault isolation).
  board/bench/demo compile on ESP-IDF 5.5.4. No flash or hardware test.
- Next: ROW-03, Y7-only matrix nets. Read/document the CH446 manufacturer
  datasheet and board-control wiring before writing its protocol. Pulse,
  capture and device-resource cancellation must be integrated when the later
  IO/DEV tickets introduce those active peripherals; they do not exist yet
  as callable row-driving bytecode services in this implementation.


## ROW-03 / ROW-04 / LED-01 continuation — 13 December 2026

- Software implementation reached ticket 58/106; 48 implementation tickets
  remain. The autonomous whole-backlog goal remains active. No flash or
  physical acceptance was attempted; those tests remain at the end.

### Matrix and nets

- The CH446Q manufacturer's serial mode, address order, data/strobe timing
  and reset were read before code. The required signal table was written
  first in platform/esp32s3/CH446_PROTOCOL.md. The vault confirms P/S tied
  to ground, rows X0..15 and generator Y7. Address/pin/timing still require
  physical acceptance; no switch-conduction readback is claimed.
- A small shared protocol encoder drives both ESP and simulation. The ESP
  rows worker uses the existing internal-I2C task to write expander 0x21.
  Initialization preloads RST high before enabling its four output pins,
  then releases reset. The simulator records the same serial signal levels.
- GateRequest now carries kind/value for gates or Y7 matrix connect/detach.
  Safety revalidates both, retains a conservative connected-row mask and
  rejects power/ground gate requests on a matrix-connected row. Connect
  also requires Hi-Z gates in the platform. Disconnect stays available
  while tripped, locked or missing a measurement.
- Every row mode change and isolation barrier now disconnects the matrix
  after gate Hi-Z, including startup after an MCU reset. NET connects only
  to Y7 and publishes net=1 after completion and gate verification. A NET
  row refuses POWER/GROUND/OUTPUT until detached; the generator remains its
  only permitted driver. Pending NET work is cancelled through actual
  disconnect before a program swap/delete barrier can succeed.
- A HAL error can cause shared expanders to be reinitialized. Runtime
  therefore logs it and invalidates/locks all rows before that reset can
  silently change another row's gates. This is latched once per fault so
  persistent failures finish the barrier with an error instead of endlessly
  restarting it. SAF-04 must clear this latch only after verified recovery.
- Simulated row completions retain their result under queue backpressure
  without repeating physical writes. Signal traces decode the correct Y7
  address for all 16 rows, seven rising clocks, one data strobe and a reset
  pulse. Tests also cover net driver exclusion and mid-transfer cancellation.

### VPORT

- set_vport accepts only when every row is FREE, disconnected and idle.
  It disables EN for 5 ms, selects the source for 5 ms, then optionally
  enables and verifies a fresh voltage after 10 ms within +/-5%. This uses
  the ticket's conservative algorithm rather than its conflicting 1 ms
  file-table shorthand. Row configurations are blocked during the change.
- Enable passes through the Safety lock/fresh-measurement/trip check. A
  stale/missing/incorrect voltage, persistence failure or cancelled switch
  leaves EN low. An isolation request cancels any in-flight switch, avoiding
  a delayed enable after program teardown.
- Runtime never writes NVS: row_manager_comm_round persists a validated
  source in comm, then reports completion. Source/enable/status snapshots
  are locked; a generation guards completion after cancellation. Init
  applies the stored source (default 3.3 V) with EN disabled. SYS mode/start
  policy must explicitly enable VPORT when appropriate; no blind boot enable.
- Tests cover the 5/5/10 ms sequence, row refusal, wrong voltage, commit
  failure, cancellation, disabled-source persistence and safe boot selection.

### LEDs and definition corrections

- System renders rows every 20 ms, with 250 ms on/off fault/locked blinking,
  brightness default 10%, and conservative integer scaling against the
  configured current cap (default 200 mA, 20 mA/channel model). It never
  overwrites an in-flight frame and skips until its actual completion.
- LED settings are read at init or explicit comm reload, not from system's
  round. The generator now exposes validated default-byte values from YAML;
  malformed byte defaults fail generation. The simulated strip serializes
  writes and protects its buffers/counter from POSIX host readers.
- Contract reconciliation: LED-01 says "16 RGB colors", but the shared
  definitions/system.yaml key 0x22 and published SettingInfo size specify
  21 bytes: seven mode/fault RGB triples. Implementation preserves that
  shared contract, with FREE/POWER/GROUND/INPUT/OUTPUT/NET/FAULT palette
  entries; it does not silently change the setting to a 48-byte payload.
- Corrected PWR-01 factory calibration: YAML's f32 min/max/default values
  are metadata in milli-units; stored values are actual floats. Gains now
  accept 0.9..1.1, and current offset -10..10 mA. The previous implementation
  incorrectly expected stored gains 900..1100. Tests use actual 1.05/0.95
  gains and a non-cancelling -3 mA offset, proving calibrated conversion.
- LED tests check palette/mode colors, blinking, current cap, cadence,
  pending completion, custom settings and malformed-setting fallback.

### Validation and next step

- 36/36 normal CTest groups and 36/36 UBSan groups pass, plus all three
  POSIX tests (Flow concurrency, upload/trial/commit, row fault isolation).
  board/bench/demo compile on ESP-IDF 5.5.4. Physical timing, source polarity,
  analog switch behavior, voltage and LED-current measurements remain pending.
- Next SAF-02: immediate alert ISR must be IRAM/cache-safe and disable VPORT
  before posting its notice, then Safety isolates/locks rows and publishes
  intervention events/history. Complete SAF-04 recovery and LED-02 modes
  afterwards, then continue E6 and all remaining epics autonomously.
- Recovery must preserve the pre-fault requested modes/owners, clear the
  Safety locked/matrix masks and row-manager HAL fault latch only when safe,
  and avoid replaying queued pre-trip energizing commands. Current recovery
  remains explicitly refused; it has not been marked complete.


## SAF-02 continuation — 13 December 2026

- Implemented the SAF-02 intervention core (ticket 59/106); 47 numbered
  implementation tickets remain. Dynamic limit updates are the immediately
  following SAF-04 integration, not yet exposed as an available feature.
  The full autonomous backlog goal remains active; physical tests are deferred.
- HAL alert registration installs the GPIO ISR service with IRAM allocation.
  The immediate handler latches an output inhibit, directly clears EN via
  GPIO LL registers, then posts 0xFFFE using xQueueSendFromISR. It does not
  read BSP/flash tables, allocate, perform I2C, log or invoke middleware.
- A short internal-memory spinlock serializes the ISR with EN writes from
  the other core. A queued/late enable cannot undo the inhibit. An already
  low alert is detected at arm time; a full notice queue still leaves EN
  disabled and the safety round polls the hardware latch as a fallback.
  Releasing the input alone never clears the inhibit. HAL clear does not
  enable EN and is reserved for the verified recovery policy in SAF-04.
- Generic GPIO ISR reads now use GPIO LL (the SDK GPIO read was not placed
  in IRAM in this configuration). No unknown preinstalled non-IRAM GPIO
  service is silently accepted. The initial EN output latch is forced low
  before its direction is enabled.
- Analog reference writes and row OUTPUT mode changes check the inhibit;
  post-checks prevent a racing configuration from leaving an output enabled
  after task-side shutdown. The analog channel starts at zero density before
  enabling. A zero reference on an unused channel does not allocate one.
- The Safety context programs INA226 MASK off, ALERT threshold, then SOL
  enable asynchronously with stable buffers and actual completion ownership.
  Threshold uses shunt-voltage units (2.5 uV/LSB): floor(mA*20.8) for the
  40 mOhm shunt and 130% policy. Counts clamp at signed full-scale 32767;
  the requested 130% threshold exceeds the monitor's range above ~1575 mA.
  This is conservative; the fixed hardware limiter remains independently
  responsible for its physical limit. Source: TI INA226 datasheet register
  definitions: https://www.ti.com/lit/ds/symlink/ina226.pdf .
- Initial alert configuration must complete before new energizing changes
  or VPORT enable are permitted. De-energizing/read requests remain usable.
  Changing user limit and reprogramming the threshold through its public API
  will be completed in SAF-04; direct external NVS mutation is not a supported
  live-settings interface.
- Safety records runtime-reported row usage plus accepted gate/matrix drives.
  Rows not yet confirmed isolated after startup are conservatively unknown.
  Intervention captures their union, disables EN and generator output, forces
  MCU row inputs, latches locks, and prioritizes direct gate/matrix disconnects
  ahead of normal requests or a blocked client reply. It never calls upward
  into row_manager. Runtime's atomic subscriber updates RowStatus/LED state
  and performs the existing readback/isolation barrier.
- Hardware alert records SAF_SHORT_CIRCUIT; filtered overload records
  SAF_OVERCURRENT. Lost/stale measurement while rows or VPORT are active also
  intervenes with PWR_READING_FAILED. A missing monitor with no active output
  remains disabled/unavailable without inventing repeated fault events.
- A 16-entry Intervention ring captures action time, first cause, rows and
  signed mA. Topic 4 receives the exact eight-byte event; topic 3 reflects
  the latched state; diagnostics emits F008. Repeated edges while tripped do
  not flood the history. Full ring-wrap tests follow when recovery exists.
- Each queued request carries an epoch captured before permission checking.
  Intervention increments it. Old queued/active energizers cannot be replayed
  after later recovery; even a success reply held before a fault is converted
  to a refusal before delivery. Read/off requests retain their lifetimes.
- Flow now has a dedicated automatic fault subscriber. Comm builds/sends the
  Fault frame with fault priority; Safety never allocates a large protobuf
  frame on its 8 KB stack. Delivery is independent of user subscriptions and
  drops disconnected-session events. CAN tunnel delivery remains CAN-04 work.
- Tests cover immediate cutoff without stepping time, late-enable refusal,
  already-low startup, queue-full notice fallback, emergency priority over
  blocked replies, gate/matrix isolation, generator shutdown, software trips,
  event/log/history values, threshold scaling/clamp and unsolicited USB Fault.
  Healthy firmware lifecycle fixtures now provide the simulated INA226 rather
  than conflating missing hardware with normal loader/boot timing.
- All 36 normal and 36 UBSan groups pass, plus three POSIX tests. The row test
  now triggers the actual simulated alert across threads; the program test
  receives its unsolicited Fault over USB after the five-second commit.
- board/bench/demo compile on ESP-IDF 5.5.4. tools/check_alert_iram.py passes
  on board and demo ELF files, checking handler/literals/shared state and
  required kernel entry-point placement. An equivalent gate was added to CI.
  Hosted CI (still pinned to 5.3.2) has not been run, nor has compatibility
  with that SDK been re-established by this local 5.5.4 build.
- The compiled ISR is in .iram0.text and its mux/flags/queue pointer in
  internal DRAM; disassembly shows direct GPIO writes and IRAM kernel calls.
  This static placement evidence does not substitute for cache-pause,
  oscilloscope latency, short-circuit/current-limited supply or analog tests.
  No physical 1 ms isolation guarantee is claimed from the simulated timing.

### Exact next work (SAF-04)

- Recovery is STILL REFUSED by the bytecode service. Implement cause-gone
  checks (fresh current below limit, alert inactive), confirmed gate/matrix/
  MCU isolation and idle transactions before clearing either inhibit or locks.
- Preserve pre-fault requested modes/owners before runtime detach overwrites
  requested=FREE; use them only after an explicitly authorized recovery.
  Clear row-manager HAL fault latch as part of verified recovery as well.
- Add 3-in-60s accounting with OWNER_FLOW override; never bypass active causes
  with the override. Retain the request epoch check across recovery so queued
  pre-trip energizers cannot execute. Test repeated history ring wrap there.
- Mutable user limit must validate against the fixed limit, persist in comm,
  and reprogram alert registers in safety with live buffers protected. Do not
  write NVS from runtime or change an active transfer's buffer/phase from comm.
- Add LED-02 mode animations next, then E6 and all remaining epics. System
  board-mode policy and peripheral/resource cancellation remain their later
  tickets; this block does not declare the whole safety subsystem complete.


## Continuation: SAF-04 and LED-02 (13 December 2026)

Software implementation now reaches ticket 61/106; next is IO-01 (#62).
Recovery requires fresh safe measurements, inactive ALERT, confirmed physical
isolation, no outstanding transfers, and completed alert configuration. Three
recoveries per rolling 60 seconds are allowed; Flow bypasses only this quota.
Runtime preserves requested modes across faults and reconfigures them after
verified recovery. Explicit detach discards this intent. A refused recovery
can request a new isolation readback without enabling outputs. Old queued
energizers and stale fault notices cannot undo the recovery policy.

User-limit updates validate the settings range, apply and acknowledge the
INA226 threshold before committing NVS, and restore the previous threshold
on persistence failure. The conservative lower software limit remains active
until the transition finishes. NVS runs in Comm outside safety locks.

LED mode rendering implements the four-second spatial rainbow, two-second
red breathing, solid recovery red, and blue update progress. Brightness and
current caps apply to every mode; in-flight frames remain immutable. Normal
and Standby retain row colors; Boot is dark. Actual mode selection belongs
to SYS-01, so the renderer defaults to Normal until that integration.

Focused safety/row/LED tests pass. Final full-suite, UBSan, POSIX integration
and ESP32 build results are recorded in the accompanying continuation report.
Physical cutoff/isolation timing, cache-pause behavior, visual LED checks,
flash and all board acceptance remain deferred. No hardware test is claimed.


## Continuation: IO-01 arbitration and IO-02 pin services (13 December 2026)

IO-01 now loads the borrowed package resource section at interpreter load,
clears it at unload, and binds Runtime's queue without discarding declarations
prepared before context startup. Checks enforce chapter/all-chapter grants,
permitted row modes, and actual connected RowStatus. configure_row also checks
the requested declared mode (FREE remains permitted for safe disconnection).

Arbitration uses one owner per physical bus across addresses, row and pulse
identities, FIFO queues of eight waiters, duplicate suppression, and a retained
grant under completion-queue backpressure. Timeout/stop can remove queued or
unconsumed grants; operation ids already posted remain reserved until consumed.
The dispatcher contains the IO_BUSY retry path: arguments remain, PC rewinds
the three-byte SYSCALL, and a zero-result completion resumes it. This path's
end-to-end bus exercise remains part of IO-03; no bus or pulse VM service is
claimed implemented yet. Shared subscription slots are bounded by the package
maximum of 192 topics. Runtime owns all arbitration state.

IO-02 implements pin_write, pin_read and pin_voltage with full-width VM argument
validation before RowId narrowing, current row-mode checks and float volts.
Output writes check the safety inhibit, including a post-write check that
returns the pin to input if a trip raced the operation. Tests cover permissions,
mode transitions/locks, 2 V input, VCC write refusal, FIFO ownership, queue-full
retry, cancellation, and waiter bounds. An assembled package exercises the real
interpreter and row manager, checking returned stack cells and isolated traps.

Validation: all 36 host targets, all 36 UBSan targets and three POSIX integration
targets passed. ESP32-S3 board build (local IDF 5.5.4) and compiled IRAM/DRAM
placement check passed. Hosted CI IDF 5.3.2 and physical tests were not run.
Next: IO-03 (#64), including end-to-end IO-01 retry and buffer lifetime under
timeout/stop/unload, then IO-04. Flash and board acceptance remain deferred.


## Continuation: IO-03 bus transactions (13 December 2026)

Software implementation reaches ticket 64/106 (42 numbered tickets remain).
IO-01's previously deferred end-to-end SYSCALL retry is now exercised by the
real VM and scheduler. Next is IO-04 (#65), then device/driver services.

The bus service validates all seven full-width VM arguments, package buffer
bounds and exact chapter/bus/address grants before starting a nonblocking
transfer. FIFO ownership spans every address on one physical bus. IO_BUSY
rewinds the SYSCALL with its seven cells intact and no intermediate result;
the grant resumes it with zero cells, then the actual transfer returns one
status. The absolute timeout includes arbitration and retries; a grant whose
retry cannot run before the deadline produces IO_TIMEOUT without hardware
access. Zero timeout selects the generated 100 ms default. HAL_NO_ACK and
HAL_TIMEOUT map to IO_NO_ACK and IO_TIMEOUT.

Each accepted transfer stages a TX snapshot and RX storage via HAL big memory.
Up to 32 descriptors, including cancelled work, retain storage/id until the
real completion. Runtime copies successful, timely RX to the program before
waking it; timeout, Stop and unload detach the target. Failure/timeout leaves
program RX unchanged. This deliberately replaces the backlog's suggested
literal direct HAL RX pointer with staging: otherwise a late worker could
write into buffers already reused by a new package. No automatic bus retry
was added. Allocation/start errors release ownership and become operation
results; declaration errors remain traps.

Program swap/rollback/delete/restart now waits for accepted bus operations to
complete as well as row isolation. A cancelled operation may finish physically,
but cannot act after the next program starts or modify its buffer. A bus timeout
releases logical ownership without blocking other running protothreads; old
staged memory remains protected until actual HAL completion. HAL operations
that fail to terminate keep this restart barrier closed rather than pretending
to have cancelled hardware. IO-04 and later peripheral families must extend
this lifecycle/barrier to their own accepted jobs.

ESP bus workers retain completion ownership under a full queue instead of
silently dropping notices. Both simulator engines likewise retry notices
without executing their data callback twice. SPI now zero-pads its TX buffer
to max(TX,RX) in internal DMA memory, preventing an SDK read past a shorter TX.

Tests cover the fake 0x48 device, I2C/SPI/UART paths, no ACK, allocation failure,
FIFO retries with unchanged argument/result stack shape, timeout while queued,
late completion, late retry after a timely grant, stop/unload/restart barriers,
unchanged cancelled RX, and completion backpressure without repeated reads.
A POSIX test runs HAL completions on an independent engine with a full queue.
The CI definition now includes the four POSIX integration targets.

Validation: 37/37 host targets and 37/37 UBSan targets passed, with focused
host/UBSan checks repeated after the final test additions; all four POSIX
integration targets passed. Local ESP32-S3 build with IDF 5.5.4 and actual ELF
IRAM/DRAM placement check passed. Hosted CI IDF 5.3.2 has not been run. Real
Qwiic 100-read test, SPI/UART electrical tests, cache-pause/cutoff timing and
all other physical acceptance remain deferred with flashing until the end.


## Continuation: IO-04 pulse services (13 December 2026)

Software implementation reaches ticket 65/106 (41 numbered tickets remain).
Next is DEV-01 (#66), then DEV-02/03 and DRV-01 in the authoritative backlog.
Physical acceptance is still pending for this and prior hardware tickets.

The VM now implements pulse_send and pulse_receive with row/chapter grants,
OUTPUT/INPUT mode validation, RES_PULSE FIFO arbitration and a 256-item limit.
The default timeout is one second; it includes resource waits and retains its
absolute deadline across retries. Negative counts/idle/timeout, invalid buffer
references and byte ranges are rejected before narrowing. Unaligned program
buffers are handled through aligned persistent staging. Send yields one status;
receive yields exactly count,status, including timeout while queued. Late results
never update detached/reused program storage.

Pulse resources remain held until physical cancellation has completed and its
notice is consumed. Stop, unload, deadline, safety inhibit or a row-mode change
cancel live work. Row-manager transitions request HAL cancellation before using
the MCU as input; applying a powered/matrix target and proving final isolation
wait for pulse hardware quiescence. Normal successful TX restores GPIO OUTPUT
only in Runtime after rechecking the connected row and safety inhibit. Pin writes
cannot interfere with a live pulse job. Program restart/swap barriers now include
accepted pulse operations as well as buses.

ESP RMT lifetime is now owned by a platform worker (priority 4, core 0). IRQ
callbacks latch metadata and notify that worker; they no longer copy into user
buffers, stop esp_timer from ISR, or announce completion before cleanup. RX
expiry/cancellation disables/deletes the channel, converts RX in task context,
and retries a full completion queue without repeated conversion. The worker
retains handles and its busy barrier if the driver cannot confirm deletion.
Queued TX checks the output inhibit; active TX checks it and stops. Temporary
channel resources are freed after each terminal operation. RMT runs at 10 MHz;
RX retains 512 symbol words and idle is clamped to 3,276.7 us. TX now uses a
constant-space streaming encoder: each of the 256 input items can use its full
31-bit duration without expanding the whole sequence into a fixed word array.
The VM's one-second send deadline still cancels sequences that outlast it, as
specified by D15. The raw HAL can stream until completion or explicit cancel.

The simulator now supports per-row waveform fixtures, independent jobs, cancellation,
empty-input timeout and retained notices. A fixture is snapshotted for the next
receive; this is a deterministic model, not an electrical/protocol simulation.
Unit and actual VM/row-manager tests cover FIFO retry, output/result shape,
unaligned buffers, excessive/negative counts, receive expiry, cancelled RX,
queue backpressure, Stop and safety fault. A transition from a long pulse to
VCC is held until the pulse hardware stops. A new POSIX test starts all firmware
contexts, configures rows and verifies pulse results through locked topic reads.
CI now includes five POSIX integration targets.

Validation: full 37/37 host targets and 37/37 UBSan targets passed, with the three
affected targets rerun after final argument/deadline guards. All five POSIX
integration targets passed after those guards. Local ESP32-S3 board and bench
builds passed with IDF 5.5.4; the board build and compiled alert IRAM/DRAM check
were repeated after the final service guards. The final board build has no new
compiler warning. Hosted CI IDF 5.3.2 was not executed.

Deferred physical gates: pulse resolution/shape, cancellation/output cutoff,
cache-pause behavior, TX-to-RX turnaround, and DS18B20 reset plus ROM reading.
In particular, separate cooperative send/receive calls and dynamic channel
turnaround have not been proven to meet one-wire timing. Do not treat simulated
waveforms or the existing reset-only bench command as evidence for the ROM test.
This needs measurement and, if necessary, a combined turnaround mechanism at the
hardware/driver boundary. Flash and board testing remain deferred as requested.


### IO-04 final TX streaming verification

The actual portable core used by the RMT encoder is tested through empty,
one-word, seven-word and 48-word hardware-sink windows. Tests verify no dropped
or repeated words, retained symbols across backpressure, simultaneous FULL and
COMPLETE at an exact boundary, reset, equivalence with the independent bulk
converter, 256 long items (3,968 encoded words), and a full 31-bit duration.
Only a constant-sized iterator and pending word are retained. RMT's copy encoder
is used as the hardware sink, with its SDK completion/full flags mapped directly.
This removes the former TX 512-word expansion limit; RX storage is unchanged.
Affected host and UBSan targets passed again. The POSIX pulse target passed after
the waveform semantics update. Board and bench builds plus the compiled alert
IRAM/DRAM check passed after the final streaming adapter; no new compiler warning.
Actual RMT refill timing and one-wire turnaround remain physical validation gates.
Next remains DEV-01 (#66).


## Continuation: DEV-01 registry and driver instances (13 December 2026)

Software implementation reaches ticket 66/106 (40 numbered tickets remain).
Next is DEV-02 (#67), then DEV-03 (#68) and DRV-01 (#69). The new registry
retains up to 32 decoded device descriptions as entries; class identifiers
remain opaque. Board zero is normalized to this board's supplied unique id.
Local and remote entries remain distinguishable, with 0xFF for unbound/remote
instances. Unknown ids return DEV_UNKNOWN. Logical id 0xFFFF is refused because
it is the interpreter's no-device sentinel. Command has its required 12-byte
layout; command queues/dispatch are the next ticket, not claimed implemented.

Runtime owns mutations; public metadata reads copy under a lock. Build validates
all descriptors, duplicate ids, binding ids/rows and overlapping topic ranges
before replacing the table. Detach drops program-owned instances/queues while
preserving topology. Thus a failed replacement can rematerialize old drivers.
Boot init clears the registry; topology NVS restore and Flow Topology application
remain TOP-02 work and must precede boot program materialization when added.
No device configuration is invented for an empty topology.

Package load now preflights every local driver chapter and the total 32-context
budget before creating any instance. It declares each device's topics as a
contiguous local block, independently of interleaving in package serialization,
then resolves ranges, creates interpreter instances and records their pt ids.
Only topics owned by that driver chapter may be assigned to it; expected-owner
checks prevent stealing another publisher. Remote entries are retained, but
remote routing/availability remain later CAN/TOP/DEV-04 work.

A driver's first N owned package topics are its template slots. Publication,
read, subscription/filter and topic waits translate those slots through that
instance's topology-assigned first network topic and count. The bus publisher
is that specific protothread, so two instances of one chapter publish separate
values. Out-of-range template ordinals are refused. This supplies per-instance
signals without teaching the firmware any sensor class or model. The binding
service returns bus, address, three rows or device_id, with 0xFF for unused
fields; it rejects regular chapters, invalid fields and unregistered instances.
As in the existing HAL/resource/assembler contract, binding's bus is BusId
(I2C user=1, SPI=2, UART=3, unused=255). The prose service table's 0..2 bus list
conflicts with that compiled enum; no alternate implicit numbering was added.
The state name is DEVICE_STARTING from the canonical state machine, corresponding
to the backlog's informal INIT; readiness/retries follow in DEV-03.

Tests exercise two local devices and a remote entry, all binding fields,
unknown ids, invalid/duplicate topology, topic resolution and local contiguity,
instance uniqueness, capacity rejection without partial driver creation, and
runtime service guards. The actual Flow upload/start/trial path creates two
instances of one bytecode driver, validates distinct binding values, and checks
separate publish/read/filter/wait results. An incompatible replacement is refused
and the old drivers reappear from retained topology. A package with interleaved
topics still materializes contiguous device ranges. A POSIX test rebuilds 32
entries while another context reads locked snapshots. CI now runs six POSIX
targets, including this one.

Validation: full 37/37 host targets, 37/37 UBSan targets and six POSIX integration
targets passed after final changes. Local ESP32-S3 build with IDF 5.5.4 and the
actual ELF alert IRAM/DRAM placement check passed with no new compiler warnings.
Hosted CI IDF 5.3.2 and physical board tests were not run. Flash and all hardware
acceptance, including previously documented pulse/one-wire timing gates, remain
deferred until the end as requested.


## Continuation: DEV-02 device commands (13 December 2026)

Software implementation reaches ticket 67/106 (39 numbered tickets remain).
Next is DEV-03 (#68), device states/retries, then DRV-01 (#69). Commands now
travel from device_command through the topology-bound local driver's FIFO to
next_command and command_reply. Every device has four queue slots. The verified
package command section is loaded by the program manager; only command numbers
listed for that driver chapter are accepted. 0xFFFF is reserved for DEV-03 reinit.
Unknown, remote/unbound and full-queue requests return explicit operation errors.
No device-class meaning is interpreted. Remote forwarding remains DEV-04 work.

Each caller has at most one active request; 32 bounded request records retain
full signed 32-bit results plus status until their terminal Runtime notice is
consumed. A full notification queue preserves the reply and retries with a
rotating cursor. Runtime flushes before and after VM turns so new replies cannot
continually overtake older retained replies. Duplicate replies cannot overwrite
the first result. Driver authorization checks the instance, not merely its
chapter. The low-level C queue API still accepts arbitrary nonzero opaque tokens;
VM submit adds caller/operation/deadline bookkeeping and generation allocation.
Non-VM external reply routing will be attached in DEV-04.

Safety refinement to the suggested token formula: VM tokens are opaque generation-
tagged identifiers, not reused pt+1. Reusing pt+1 after a timeout cannot distinguish
an old driver reply from its next request. Five token bits identify the driver,
eleven identify a nonzero generation. A handed-out token remains reserved after
caller timeout until that driver retires it, or a full Stop clears all driver
contexts. There are 2,047 available generations per driver. Exhaustion safely
refuses new commands rather than aliasing a live stale token. Tests exhaust and
retire the generation space. This leaves the bytecode service signatures and
request/reply echo behavior unchanged.

The caller's absolute command deadline is 100 ms, using existing D36. next_command
uses WAIT_COMMAND, returns command,argument,token,status, and defaults zero timeout
to the same 100 ms. Its explicit positive timeout can be different. Device-command
results are result,status, not the HAL status,length order. Empty driver waits
and caller expiry return IO_TIMEOUT without exposing DEV_NO_COMMAND to bytecode.
The driver-only services reject regular contexts and validate field widths.

Queued caller cancellation removes the command; in-flight cancellation detaches
its reply recipient and preserves a token tombstone. A reply already posted keeps
its operation id reserved until consumed. Stop clears queues and driver waiters;
restart/swap barriers include retained device notices as well as accepted I/O.
Command metadata survives Stop/Start and is cleared/reloaded on package detach.
A raw low-level queue token has an independently checked driver owner; small
literal tokens remain valid there. All queue/record mutation is locked and owned
by Runtime. Embedded driver-demo/topology setup is still DRV-01/TOP-02 work; the
current non-device demos do not invent a device configuration.

Tests cover descriptor rejection, unknown/remote devices, four-entry FIFO bounds,
full-width signed arguments/results, wrong-driver replies, duplicate/late replies,
queue backpressure, queue expiry, generation exhaustion, and posted-notice
cancellation. Real VM tests verify the four-cell waiting-driver result, two-cell
caller result, empty timeout, Stop/Start, and an old 150 ms reply arriving while
its caller waits on a newer request. The actual Flow upload/start/trial path
loads the command descriptor and runs a bytecode request/reply driver. A POSIX
test repeats the normal and late-reply cases with real clocks, a one-slot Runtime
queue and a concurrent locked-snapshot reader. CI now runs seven POSIX targets.

Validation: full 38/38 host targets, 38/38 UBSan targets and seven POSIX integration
targets passed after final changes. Local ESP32-S3 build with IDF 5.5.4 and actual
ELF alert IRAM/DRAM placement check passed with no new compiler warnings. Hosted
CI IDF 5.3.2 and physical board tests were not run. Flash and previously recorded
hardware acceptance gates remain deferred until the end as requested.


## Continuation: DEV-03 device state/retries (13 December 2026)

Software implementation reaches ticket 68/106 (38 numbered tickets remain).
Next is DRV-01 (#69): TMP102 driver/application bytecode, decoded test topology,
host Flow CLI and end-to-end software tests. Flow topology persistence/application
and remote availability remain TOP/CAN/DEV-04 work; physical acceptance stays deferred.

report_error (0x0904) is now driver-only, accepts 0x8000..0xFFFF and consumes its
argument without trapping on a valid reported failure. The first and second
failed attempts set RETRYING and request internal command 0xFFFF, token zero;
the third sets ERROR. The counter saturates at three. D35_DEVICE_RETRIES is now
generated explicitly rather than reusing the CAN-named constant. A changed
state or last-error code publishes device_state (0x0009) as exactly six bytes:
device_id little-endian u16, DeviceState u8, reserved zero, error u16. Repeating
the same terminal error does not flood the event bus. Build/detach/start state
changes also emit snapshots; no state event is published under the registry lock.

Internal retry commands bypass the user's command descriptor but remain in the
four-slot queue. They do not expire on the ordinary 100 ms command deadline and
never create a waiting caller. If the queue is full, bounded pending retry counts
are retained and inserted when room returns, ahead of remaining user requests.
A good value or exhausted budget removes obsolete resets. Accepted user commands
keep their FIFO order and are not silently evicted to make space for a reset.

The loader activates one SYSTEM_ACTION subscriber after instances and topic
ownership have been bound. Its callback only increments an atomic publication
counter. Runtime reads current ownership/quality and performs transitions. A new
accepted GOOD publication makes the local device READY, resets retries and clears
last_error, even after ERROR. Previous cached values, including an earlier good
publication followed by report_error in the same VM turn, cannot undo the newer
failure. Watch activation, error, Stop and resume invalidate cached user quality;
counter baselines and current-quality checks prevent stale callback hints from
making an old reading appear fresh. Counters also distinguish identical values
published at the same simulated microsecond. Remote entries are not watched here.

Periodic VALUE topics use the existing D28 max(3*period,1 second) freshness window.
TopicInfo now exposes period_ms internally. Missing startup data waits for that
actual window; stale data requests one retry per window rather than counting a
failure every Runtime round. A new good publication has recovery priority. Once
ERROR is reached there are no further automatic reset requests until recovery
or restart. Nonperiodic/event topics do not acquire an invented periodic timeout.
Pause suspends the automatic monitor; resume rearms freshness. Stop suspends it,
and Start begins from STARTING with a fresh budget and invalidated old samples.
A generic stale-data failure records DEV_DRIVER_ERROR; driver-supplied failures
retain their opaque driver codes. Explicit driver error reports remain independent
of the periodic timer.

Tests cover three attempts plus a fourth repeated error, exact event payloads,
recovery, same-turn old-publication ordering, retry queue backpressure, removal of
obsolete resets, periodic stale cadence, a long startup period, nonperiodic data,
Pause/Stop/Start, and service authority/range guards. The actual Flow package-load
path runs a bytecode driver that reports errors, receives both internal resets,
reaches ERROR and recovers by publishing. A POSIX test publishes from a different
context, stops publications until three real-clock stale windows produce ERROR,
and resumes publication to prove READY recovery. CI now runs eight POSIX targets.

Validation: full 38/38 host targets, 38/38 UBSan targets and eight POSIX integration
targets passed after final changes. Local ESP32-S3 build with IDF 5.5.4 and actual
ELF alert IRAM/DRAM placement check passed with no new compiler warnings. Hosted
CI IDF 5.3.2 and physical unplug/replug tests were not run. Flash and previously
recorded electrical/timing acceptance gates remain deferred until the end.

## DRV-01 / ticket 69 — TMP102 bytecode and USB client (13 December 2026)

Software implemented; physical acceptance remains deferred to the final board
stage. 69/106 numbered backlog tickets now have software implementations.
37 remain, beginning with MEAS-01 (#70).

- `tmp102_app.sbs` includes the model-specific driver; firmware middleware has
  no TMP102 conversion logic. Binding supplies bus/address, configuration uses
  normal 12-bit continuous conversion, signed temperature conversion covers
  negative fractions, and report_error/reinit/recovery uses DEV-03.
- Driver command 1 accepts a 125..500 ms sampling interval. Topic 0x0200 is
  temperature; application wait_topic republishes it on 0x0201.
- The demo preset embeds the decoded one-device topology and package.
  Startup now initializes the registry before binding an embedded fixture.
  Flash slots and demo share the existing generic topic/instance preparation
  path; local fixtures are verified before startup. Flash slots retain their
  existing comm-side verification and Runtime CRC recheck.
- `tools/flow_cli.py` uses generated Python protobuf + pyserial. Hello,
  SHA256 upload, 512-byte chunks/CRC32/Ack, Start, Subscribe, Values and Ping
  are supported. Transport tests cross-decode/re-encode with the actual C
  codec. Errors/uncertain timeouts stop rather than blindly retrying actions.
- `.include` resolves relative to its source, rejects cycles, and reports
  expanded-source line numbers. CMake tracks the included driver dependency.
- Tests cover actual upload/trial, positive/negative/boundary conversion,
  application delivery, Flow Values, stale/error after unplug, no false
  publication during failure, recovery, and embedded topology binding.

Validation: full sim 40/40; full UBSan 40/40; POSIX integration 8/8. Changed
startup/loader paths also passed targeted regression checks after refactoring.
ESP32 board and TMP102 demo compile with ESP-IDF 5.5.4; both alert IRAM/DRAM
checks pass. No flash or real TMP102/Qwiic test has been performed. Hosted CI
on ESP-IDF 5.3.2 has not run. Ordinary board firmware has no injected test
topology: persistent/Flow topology management is still TOP-02 work.
Setup and commands: `tools/FLOW_CLI.md`.

## MEAS-01 / ticket 70 — single level/voltage measurements (13 December 2026)

Software implemented, with bench accuracy acceptance still pending. 70/106
numbered backlog tickets have software implementations; 36 remain, starting
with MEAS-02 (#71).

- Runtime-owned ADC and digital resource reservations reject a second request
  with MEAS_BUSY, enforce release ownership and clear holdings on Stop.
- Only connected INPUT rows can be measured. Other physical states return
  MEAS_ROW_NOT_READY. Voltage is an eight-sample mean in volts; every sample
  is range checked, and failure leaves the caller's result unchanged.
- HAL_ANALOG_MAX_MV is a conservative 3100 mV usable full scale matching the
  ESP32-S3 12 dB fallback already used by the HAL. Saturation/clipping and
  calibrated accuracy cannot be proven from simulated millivolt readings.
- Services 0x0600/0x0601 return value,status immediately for these synchronous
  measurements. Undeclared rows/missing INPUT permission remain VM traps;
  operational failures are result statuses. A program publishes the returned
  result on its declared signal; no hidden topic ids or ownership are added.
- Meter initialization and round are integrated into startup/Runtime.
- Unit tests prove exactly eight HAL reads, mean, full-scale boundary,
  overrange and HAL-error cleanup, busy ownership/cancel and non-input rows.
  Integration bytecode uses real simulated row transitions and publishes
  1.2 V; verifies operational failure, permission traps and Stop cleanup.

Validation: full sim 40/40, full UBSan 40/40; ESP32 board build and alert
IRAM/DRAM placement check passed with ESP-IDF 5.5.4. POSIX concurrent regression
suite passed 8/8. Physical 1.2 V
±30 mV, clipping behavior and calibrated full scale remain final bench work.
No continuous measurement or capture is claimed here (MEAS-02/03).

## MEAS-02 / ticket 71 — continuous measurements and frequency (13 December 2026)

Software implemented; electrical/timing acceptance is still final bench work.
71/106 numbered backlog tickets have software implementations; 35 remain,
starting with MEAS-03 (#72), triggered capture and Flow Samples.

- A 16-row stream table tracks owner, kind, topic, interval and phase. Level
  (kind 0) and voltage (kind 1) publish as INT/REAL owned by the requesting PT.
  The first value follows one interval; late rounds skip missed deadlines
  rather than inventing historical samples. A physical measurement resource
  remains reserved until stop/failure; one ADC stream and one digital job
  can coexist. This is millisecond-paced measurement, not D9 high-rate capture.
- Pause suppresses stream publications and rearms timing on resume. Stop,
  VM trap and a row becoming unavailable stop owned streams and mark their
  signal stale. A PT cannot stop another PT's stream/capture. Driver topics
  use the same per-instance translation and owner checks as publish.
- Service 0x0604 captures actual edge timestamps, computes frequency from
  first/last rising edges, and returns real-bits,status. No edges or fewer
  than two rising edges return MEAS_OUT_OF_RANGE. The current finite window
  is 1..1000 ms, with 512 edge records; overflow returns HAL_IO, never a
  falsely successful frequency. These bounds are explicit, not claims about
  maximum physical event rate. D9 capture bandwidth remains MEAS-03/bench work.
- The ESP32 capture HAL now has a worker owning setup/teardown, guarded ISR
  storage, a window deadline, cancellation, partial-setup cleanup and retained
  terminal notifications under queue pressure. Sim records real injected
  transitions and implements equivalent overflow/cancel/queue behavior.
- Static edge staging and VM operation ids stay reserved through terminal
  notice consumption after timeout/Stop. Scheduler and package restart/swap
  barriers include the meter. Late notices cannot wake a restarted context.
- Simulation input voltages/levels are atomic for the concurrent fixture.
  A new POSIX test exercises ADC input and edge injection concurrently with
  stream sampling, full completion queue and capture cancellation; CI runs it.

Evidence: unit tests cover exactly 100 publications in a simulated second,
phase after delay, pause, owner rejection, stop/error cleanup, rising-edge
frequency and no-edge refusal. Verified bytecode runs the stream and frequency
services against actual simulated row transitions and 1 kHz edges. Integration
also covers overflow, retained full-queue notice, timeout/Stop/Start barriers
and absence of duplicate notices. Full sim 40/40 and full UBSan 40/40 passed;
changed interpreter/scheduler/loader paths passed targeted regressions after
final refinements. POSIX suite passed 9/9. ESP32 board build and alert IRAM/DRAM
check passed using ESP-IDF 5.5.4. No board flash, signal-generator comparison,
ADC cadence or physical frequency accuracy test has been performed.


## MEAS-03 / ticket 72 — triggered capture and Flow Samples (13 December 2026)

Software implemented; electrical/timing acceptance remains final bench work.
72/106 numbered backlog tickets have software implementations; 34 remain,
starting with GEN-01 (#73), reference voltage generation.

- Capture requests are queued from Comm to Runtime. Runtime owns the sampler,
  512 KiB PSRAM ring, real prehistory/trigger/posthistory and cleanup. Another
  request returns MEAS_BUSY. Stop, disconnect and row invalidation cancel the
  source; reservations survive until cleanup and terminal notice consumption.
- Digital capture uses 16-bit row masks and a continuous cyclic GDMA backend
  with explicit descriptor ownership and overrun failure. GPIO41 is reserved
  for the internal camera clock loopback. Analog capture supports one ADC1
  row, calibrated millivolts, persistent DMA and rate decimation; ADC2 DMA is
  explicitly unsupported. D9 upper rates are software configuration limits,
  not measured physical throughput. Both backends retain terminal notices
  under queue pressure. SIM preserves actual chronological input changes.
- Triggered windows preserve exact sample counts through ring wrap. Digital
  edge/level and analog threshold triggers support pre_percent 0..100. At
  100%, trigger_sample equals the window length (the edge follows the record).
  A separate digital trigger row is sampled internally and excluded from
  the payload mask. Forced-trigger plumbing is available for future sources.
- Samples contain up to 512 bytes of little-endian uint16 data, original
  request id, capture id, sequential index and stable trigger index. One
  retained TX chunk prevents eviction by reply traffic; session generations
  prevent stale packets crossing disconnect. The CLI writes a file only after
  complete, consistent reassembly; gaps, truncation and late errors discard it.
- ESP32 callbacks/flags are explicitly placed in internal IRAM/DRAM. Critical
  sections touch internal staging only; caller PSRAM buffers are copied after
  unlocking. The backend and CI require the audited ESP-IDF 5.5.x API, pinned
  to 5.5.4 in CI. CI has not been executed remotely.
- The first fully linked board image exposed DRAM exhaustion. Diagnostics'
  existing 64 KiB ring and the capture protobuf scratch now use hal_big_alloc;
  mutexes/control metadata remain internal. This anticipates part of HLT-02
  but does not implement or complete that later ticket.

Evidence: full SIM 43/43; full UBSan 43/43; POSIX concurrent suite 11/11.
Tests include the full 512 KiB ring, chronological ADC samples, stale-clock
race, overflow, busy/cancel, 20% rising trigger, independent trigger masking,
USB/codec/Runtime/Samples round trip, priority congestion and partial USB writes,
CLI rejection of corrupt/incomplete records, and disconnect/restart lifetime.
Board, bench and demo builds and placement checks are recorded in the accompanying
checkpoint report. No flash or hardware test has run. GPIO41 loopback, byte
order, sustainable rate, ADC accuracy, cache-pause behavior and electrical
safety timing require the final physical validation in SAMPLING_VALIDATION.md.


## GEN-01 / ticket 73 — measured DC reference (13 December 2026)

Software implemented; electrical acceptance remains final bench work.
73/106 numbered backlog tickets have software implementations; 33 remain,
starting with GEN-02 (#74), square-wave generation.

- A single Runtime-owned Y7 source accepts only connected NET rows and finite
  0..3.3 V settings. It settles asynchronously for at least 5 ms, then reads
  actual row voltage (eight samples). Service 0x0605 returns real-bits,status;
  the program publishes this actual value on its declared owned signal. No
  caller pointer survives the call. The API uses begin/completion/take_result
  instead of retaining the backlog sketch's float output pointer while waiting.
- While active, every 10 ms it checks all connected Y7/NET rows against the
  board's matrix_switch_ma limit using abs(Vset-Vrow)/83 ohms. Overcurrent,
  unavailable rows, ADC contention/read error, clipped readback or a safety
  inhibit stop the source. Absolute difference also covers reverse current.
  This is the specified software estimate, not a physical current sensor or
  a guarantee that a short cannot exceed 15 mA before the next check.
- The output has one pilot. Busy and owner checks reject overlap and another
  PT's stop. Service 0x0607, Stop, VM trap, operation timeout, and completion
  arriving after the VM deadline all drive zero. A failed zero write retains
  ownership and is retried; restart/package-swap barriers wait for shutdown
  and consumption of the retained terminal notice. No silent source reuse.
- Background failures are logged with row/setpoint. Pausing the interpreter
  does not pause load monitoring. ADC readback above the conservative 3.1 V
  usable measurement scale fails closed even though a 3.3 V setting is valid.
- The native capture fixture now announces row readiness through a Flow value
  rather than reading Runtime's row table from the test thread. Failure dumps
  include diagnostic records. One initial concurrent run reported a row-not-ready
  capture failure; isolated capture passed and the final full POSIX suite
  passed 11/11. This does not establish a host scheduling or hardware root cause.

Evidence: full SIM 43/43 and full UBSan 43/43; final changed-path regressions
5/5 in both builds. Ten generator unit cases cover settling, measured value,
exact 15 mA boundary, all connected switches, backfeed, NaN/range/mode rejection,
ADC failure/contention, overload after success, owner/busy checks, queue pressure,
failed start and failed shutdown retries. Real bytecode integration proves
asynchronous wakeup, actual-value publication, permissions, stop/restart lifetime
and late-completion shutdown. Final POSIX suite 11/11. ESP32 board/bench/demo
builds use ESP-IDF 5.5.4; board Alert/sampler placement checks pass.
No physical 1 V accuracy/load test, matrix current measurement, flash or scope
trace has run. Those remain final bench work; no hardware acceptance is claimed.


## GEN-02 / ticket 74 — direct row square wave (13 December 2026)

Software implemented; electrical acceptance remains final bench work.
74/106 numbered backlog tickets have software implementations; 32 remain,
starting with SET-01 (#75), validated persistent settings and Flow handlers.

- Service 0x0606 requires declared OUTPUT access, finite 1..1,000,000 Hz,
  duty 0..100%, and one free generator pilot shared with the DC reference.
  The HAL drives the row's MCU pin directly, bypassing Y7 and the RC filter.
  Requested float frequency is rounded to integer Hz at the HAL boundary;
  hardware may refuse unattainable low frequencies. The returned/published
  frequency is the HAL's actual timer frequency, not the requested float.
- Stop accepts declared NET or OUTPUT access and checks the pilot. VM trap,
  scheduler Stop, row invalidation and safety inhibit stop PWM. Failed start
  cleanup or failed stop retains ownership and retries in Runtime; restart
  and package swap wait for shutdown. No completion or caller pointer is
  borrowed by this synchronous service.
- ESP32 LEDC state is serialized across task-side starts/stops without holding
  a spinlock over SDK calls (overlap returns HAL_BUSY). Start checks the safety
  inhibit before and after touching hardware. Stop checks SDK errors before
  releasing its slot; partial channel setup remains owned for cleanup. Duty
  0/100% uses constant low/high instead of an out-of-range LEDC duty register.
- SIM now models four PWM resource slots, reconfiguration, pin/duty validation,
  stop, safety inhibit and reset, with a thread-safe configuration snapshot.
  It intentionally does not generate periodic electrical edges; this snapshot
  cannot prove frequency accuracy, duty accuracy or physical shutdown latency.

Evidence: full SIM 43/43; full UBSan 43/43; POSIX suite 11/11. Fourteen generator
unit cases (including retained DC regressions), a real verified square-wave
bytecode fixture, direct-pin/duty state, actual-value return, 5 MHz rejection,
owner/busy rejection, failure cleanup, boundary duties, row changes and safety
inhibit. SIM HAL tests cover capacity, slot reuse, update, invalid pin/duty,
inhibit and reset. ESP32 board/bench/demo builds pass with ESP-IDF 5.5.4;
board Alert and sampler IRAM/DRAM placement checks pass. No board flash,
10 kHz/30% oscilloscope check, 1 MHz bandwidth validation, load or physical
cutoff latency test has been performed. All remain final physical work.


## SET-01 / ticket 75 — validated settings and factory reset (13 December 2026)

Software implemented; persistent-storage/electrical acceptance remains final
bench work. 75/106 numbered backlog tickets have software implementations;
31 remain, starting with SYS-01 (#76), startup mode selection.

- Generated SettingInfo is the allowlist. Type, exact numeric/blob size,
  UTF-8 byte limit, min/max, finite float, per-source log levels, special
  CAN-node/active-slot enums and the actual board current ceiling are checked.
  Missing/invalid stored values use typed generated defaults, including RGB
  palette and 32 INFO log levels. Calibration keys are factory-only; Flow
  cannot write system keys or next_boot_safe (reserved for Restart).
- Reads use a locked RAM snapshot, with caller buffers copied outside the
  lock; Runtime/Safety/System perform no per-round NVS reads. Startup/Comm own
  writes. Cache changes follow successful commits; failure preserves the prior
  value. Settings_changed carries a four-byte key and retries publication
  failure. Power calibration, LED config, row source and safety limit consumers
  subscribe and reload in their owning context. Package metadata commits/read
  also use settings. Diagnostics remains a leaf: startup/Comm reloads raw NVS
  log levels through an entry-owned settings subscriber.
- ReadSetting/WriteSetting use the existing binary Flow contract. Protected
  current/source writes use registered hardware controllers; there is no raw
  Flow commit bypass. VPORT requests cross to Runtime, preserve enable state,
  enforce free rows and complete switch/settle/verify before persistence. Busy
  before acceptance cannot be mistaken for successful completion. Current
  changes wait for hardware apply, commit and any failure rollback. One pending
  protected write/reset prevents overlap; old-session replies are suppressed.
- Confirmed FactoryReset reserves the program manager, stops/unloads the VM,
  waits for row isolation and hardware job cleanup, erases both package slots,
  topology and persistent blackbox, resets noncalibration NVS and retained
  state, then requests restart after reply drain (100 ms unavailable-host bound).
  Errors report failure without restart; a retry is possible. Partial failure
  can leave other data erased but never deletes calibration keys 0x0060..6F.
- The new HAL reset primitive deletes individual noncalibration keys; it never
  erases/recreates calibration as the backlog sketch suggested. ESP32 NVS
  init no longer auto-erases the partition on version/full-page errors, which
  would lose calibration. The HAL reports those faults; startup mode handling follows in SYS-01/02.
- CLI setting-read/setting-write use raw little-endian hex payloads; factory-
  reset requires --confirm. A timed-out accepted physical transaction must be
  checked before retrying. No destructive command was sent to real hardware.

Evidence: full SIM 44/44 and full UBSan 44/44; POSIX concurrent suite 12/12,
including live Comm/Safety/System settings commits and cached reads. Tests
cover all generated defaults, enum/float/size/UTF-8/writer rejection, failed
commit cache retention, corrupt-storage fallback, notifications, actual USB
read/write/LED updates, hardware limit apply/rollback, VPORT busy/free-row
constraints, confirmed reset with a loaded PT and active generator, unknown
calibration retention, partial erase error and retry, and Python/C CLI codec
interoperability. ESP32 board/bench/demo builds and Alert/sampler IRAM checks
use ESP-IDF 5.5.4. No flash, real factory reset, power-cut experiment, NVS fault
injection, LED electrical/current check or physical source/limit test was run.
Later LOG-02 must coordinate its live retained-ring owner with the factory
reset barrier; no live blackbox writer exists yet. The factory ADC gain key
0x0063 is validated/preserved; use by all measurement paths remains a final
calibration audit item, rather than a claimed physical accuracy result.


## SYS-01 / ticket 76 — boot modes and execution gates (13 December 2026)

Software implemented; startup/LED acceptance remains final bench work.
76/106 numbered backlog tickets have software implementations; 30 remain,
starting with SYS-02 (#77), detailed startup hardware checks and recovery.

- mode_manager uses the canonical cap.11 macchine_a_stati transition matrix,
  rejects self-loops/disallowed edges, updates the LED mode, publishes board
  mode 0x0007 and records 0xF002 with from/to. The system value is refreshed
  every second and failed publication is retried. current() is a locked
  snapshot; lifecycle transitions run in startup/Comm and require disabled execution and no lifecycle job before entering
  non-running modes. Hardware quiescence remains the lifecycle caller’s
  responsibility through the existing program-manager/row/HAL barriers. The canonical matrix omits
  STANDBY->UPDATING (present in a broader cap.9 sketch); it is refused here.
- An empty cold boot selects Idle; a saved valid program selects Normal only
  after Runtime has loaded/enabled it. A queued command is not evidence that
  it runs. The Runtime-produced program snapshot includes loaded/enabled/busy
  and an explicit completed-Delete epoch; Comm never reads VM stacks/state.
- Scheduler turns are gated until Normal. A newly enabled trial can select
  Normal before the trial commits, so the trial actually executes and can
  fail; there is no circular wait between a mode gate and trial completion.
  Stop/Start/Delete drive Standby/Normal/Idle from completed lifecycle work.
- next_boot_safe is consumed before any local or saved program preparation.
  A failed clear is logged and stays Safe. Normal saved packages and embedded
  fixtures remain dormant in Safe. Flow Start is rejected in Safe, Recovery,
  Updating and Boot through a registered guard, without a program-manager
  dependency on mode_manager. Status.board_mode reads the system mode topic.
  Polling an empty program cannot leave Safe; an explicit successful Flow
  Delete can move it to Idle. ExitSafeMode handling belongs to SYS-03 (#79).
- Mode transitions/snapshots avoid reverse program/mode lock order. LED failure
  does not falsely commit a transition. Hardware checks, recovery-only task
  creation and crash-count policy are subsequent tickets, not claimed here.

Evidence: all 49 canonical transitions/self-loops, logging/value/LED effects,
empty/deferred/trial boot, safe flag/failed clear, execution refusal, dormant
embedded fixture, true saved-package reboot without PC, Stop/Start/Delete,
Status and explicit safe-mode Delete are covered. Full SIM 44/44; full UBSan
44/44; POSIX concurrent suite 12/12. ESP32 board/bench/demo builds and board
Alert/sampler IRAM checks use ESP-IDF 5.5.4. No flash, physical LED animation,
real autonomous restart, safety timing or recovery hardware test was run.


## SYS-02 / ticket 77 — startup hardware check and Recovery (13 December 2026)

Software implemented; electrical/hardware acceptance remains final bench work.
77/106 numbered backlog tickets have software implementations; 29 remain,
starting with HLT-01 (#78), heartbeats/watchdog and clean restart.

- Before application contexts start, startup inhibits VPORT, drives GEN low,
  makes MCU row pins INPUT, probes 0x40/0x20/0x21/0x22, clears the gate latches
  and matrix and verifies every row Hi-Z. INA226 bus voltage also uses the
  saved factory gain: inhibited zero is allowed; above 5.25 V (largest 5 V
  rail plus the existing 5% tolerance) refuses startup. This is a health check,
  not a new calibration or proof of physical voltage/current accuracy.
- Startup has a dedicated completion queue and persistent TX/RX/gate staging.
  A timeout does not cancel the underlying HAL job or free/reuse its buffers.
  Late completions remain confined to that queue; repeated boot attempts in
  the same run are refused. The new startup wait advances deterministic SIM
  only to completion/deadline; ordinary round polling stays nonblocking.
- Failures log SYS_HARDWARE_CHECK with address/cause, latch the output inhibit
  and ask Safety to isolate unknown rows/matrix independently of Runtime.
  Recovery creates only Safety, Comm and System (for LEDs/diagnostics), with
  neither Runtime nor CAN. No saved or embedded program starts, and flash
  package contents/selection are preserved.
- Recovery's Flow policy runs after request deduplication: Hello/Ping/Status,
  subscriptions, read settings/logs and nonhardware setting writes stay live.
  Program control, capture, protected source/current changes, factory reset
  and other runtime-dependent actions return an explicit refusal instead of
  queuing work for a nonexistent Runtime. Status reports Recovery and LEDs
  show fixed red. LED-driver errors are warnings and do not stop healthy boot;
  repeated identical failures are suppressed until a successful completion.
- SDK matrix disconnect no longer requires a healthy gate bank: opening a
  connection/resetting the matrix remains possible when another expander is
  missing. Enabling connections still requires both banks safely preloaded.
  A disconnected chip still cannot be controlled; inhibit/Recovery does not
  claim physical isolation of failed hardware.
- Healthy SIM/twin fixtures now explicitly include all board chips. sim_reset
  does not hide absent devices. Fault fixtures cover missing chips, gate
  readback mismatch, late transfers and LED write failure. Timing assertions
  measure program deadlines relative to completion of actual startup work.

Evidence: full SIM 45/45, full UBSan 45/45, POSIX suite 13/13 (including live
Recovery USB/LED/Safety with no Runtime/CAN). Tests cover each absent address,
0x22 specifically not added, all16 verified gates, high bus voltage/factory
correction, timeout/late completion, healthy and failed LED writes, saved
flash preservation and explicit command refusal with working diagnostics.
ESP32 board/bench/demo builds and Alert/sampler IRAM checks pass with ESP-IDF
5.5.4. No flash, physical unplug test, GPIO waveform, failed-chip isolation,
voltage accuracy or electrical timing test has been performed.

## HLT-01 / ticket 78 — heartbeats and bounded restart (13 December 2026)

Software implemented; hardware acceptance remains final bench work.
78/106 tickets have software implementations; 28 remain, starting with SYS-03.

- Every created context reports progress on each round, including empty queue
  paths. Recovery registers only Safety/Comm/System. Registration follows slow
  hardware checks. System alone starts and feeds its 1 s task watchdog and
  checks the context limits every 100 ms (50/500/2000/2000/1000 ms).
- Heartbeats and 64-bit time snapshots are serialized. A fault is sticky;
  later heartbeats cannot undo it. Its CRC-protected RTC capsule records cause,
  context, timestamp, cleanup error and whether isolation was confirmed. No
  NVS write is made on the fault path. The layout reserves separate areas for
  subsequent boot tracking and black-box records; no black-box ring is claimed.
- Shutdown first inhibits VPORT, stops GEN/PWM and sets row GPIOs to INPUT,
  before logging or waiting for another context. System only sends requests
  and reads atomic acknowledgements, so it never waits on the failed context's
  mutex. Safety disables all row gates/matrix, reads every gate back and
  publishes completion even with a full caller queue. Runtime, if alive,
  cancels PT operations, capture and device jobs and detaches rows without
  running new user instructions or accepting new program commands.
- Cleanup has a 500 ms deadline. Missing Safety, failed gate readback or driver
  errors preserve an unconfirmed capsule; they never become successful cleanup.
  System then requests restart and stops feeding the hardware watchdog. Startup
  failures also record a cause and request restart. The independent watchdog
  remains the fallback if System or the restart path itself cannot proceed.
- Package/factory flash erases are sector-sized and report a Comm heartbeat
  only after real progress. SDK flash-yield support is enabled. Factory RTC
  clearing is serialized with fault recording and refused once a fault latches.
  Flow admission and the scheduler block new work during shutdown.
- Simulation watchdog state is atomic for native worker concurrency, and its
  clock check handles an old tick snapshot. An explicit context-pause fixture
  supports fault tests without holding module locks.

Evidence: SIM 46/46, full UBSan 46/46 plus the final added Safety backpressure
case, POSIX suite 14/14 including actual entry workers and a stalled Runtime.
Core tests cover one virtual hour healthy, exact deadline boundaries, retained
CRC and independent region clearing. Entry tests cover Runtime/Safety/System
stalls, bad gate readback, Recovery without Runtime/CAN and GPIO/matrix shutdown.
ESP32 board/bench/demo build with ESP-IDF 5.5.4; Alert/sampler IRAM checks pass.
No flash, actual watchdog restart, electrical isolation, cache-pause timing,
GEN decay or failed-chip physical behavior has been tested. SYS-03 still owns
persistent crash counting, safe-mode recovery and the demo-only blocking service.

## SYS-03 / ticket 79 — repeated-crash Safe mode (13 December 2026)

Software implemented; physical watchdog/reset acceptance remains final bench work.
79/106 software tickets implemented; 27 remain, starting with HLT-02 (#80).

- Before hardware/program boot, read the durable crash counter and reset reason.
  Watchdog/panic increments saturating at 255. A health-supervisor RTC capsule
  also identifies its software-requested reset as an unexpected failure; consume
  it only after the NVS increment succeeds. A later clean restart cannot count
  it twice. Power-on, brownout and ordinary restart preserve the prior counter.
- Three crashes latch Safe and log SYS_REPEATED_CRASHES; neither saved nor
  embedded user code starts. An unreadable/corrupt counter or failed increment
  also stays Safe. Hardware check failure still takes priority as Recovery.
  Explicit Delete cannot automatically leave repeated-crash Safe (the existing
  next_boot_safe/delete behavior is retained for that separate boot flag).
- Sixty continuous seconds in Normal clears crash history. Leaving Normal
  resets the interval. Failed persistence retries at most once per second.
  Startup/Comm owns these NVS writes, rather than doing flash work in System.
- ExitSafeMode requires confirm=true and current Safe mode. Clear crash history
  and the next-boot-safe flag durably before moving to Idle/Standby. User code
  stays stopped. Invalid mode/unconfirmed requests are refused. Flow CLI exposes
  exit-safe --confirm. Settings preserves read provenance, so default bytes
  from corrupt/unreadable NVS cannot disguise a crash counter as healthy zero.
- The 0xFFF0 blocking test service and verifier metadata are compiled only when
  an embedded demo package is selected. Production/bench reject that service.
  test/programs/watchdog_block.sbs deliberately waits inside Runtime so the VM
  instruction budget cannot yield around the test. The dedicated native demo
  executes the actual syscall and observes verified Safety/System cleanup/reset;
  it exits the process instead of joining the intentionally stuck worker.
- SIM models pending reset causes separately from current-boot reason, including
  watchdog expiry, ordinary restart and explicit test overrides. CI includes the
  dedicated blocking demo test (configuration updated; remote CI not executed).

Evidence: full SIM 47/47 and full UBSan 47/47, followed by passing focused tests
for the final crash-Safe/delete guard; POSIX suite 14/14; actual blocking-service
native demo 1/1. Tests cover three persistent reboots, once-only capsule counting,
counter saturation, preserved clean-boot history, corrupt storage, failed writes,
exact 60 s continuous Normal boundary, interval reset, rate-limited retry, Flow
confirmation and stopped exit. ESP32 board/bench/demo builds and Alert/sampler
IRAM checks pass with ESP-IDF 5.5.4. ELF inspection finds the block service in
Demo and absent in Board. No flash, physical reset sequence, LED waveform or
hardware watchdog/electrical isolation test has been performed.

## HLT-02 / ticket 80 — memory and CPU diagnostics (13 December 2026)

Software implemented; 80/106 tickets implemented, 26 remain, starting LOG-02.
Hardware flash, load calibration and electrical tests remain final bench work.

- System samples free memory and CPU once per second while liveness watchdog
  checks continue independently. HAL now supplies actual allocatable heap
  capacities, captured at initialization; free-at-boot is not mistaken for
  total capacity. Internal and PSRAM percentages use overflow-safe arithmetic,
  clamp out-of-range free counts and support an absent PSRAM heap. The larger
  percentage drives memory_used, so spare PSRAM cannot conceal internal RAM
  exhaustion. Both memory_used (0x000C) and cpu_load (0x000B) publish float %.
- Strictly above 80% is warning, strictly above 95% is error, matching the
  backlog's "oltre" thresholds. health_warning keeps its documented six-byte
  code-u16/percentage-i32 layout. Appended system message ids F009 (memory
  pressure) and F00A (CPU pressure) identify warnings/recovery; critical memory
  uses SYS_OUT_OF_MEMORY. CPU pressure logs warning/error with F00A and does
  not mislabel overload as a watchdog failure. No resource-pressure restart.
  Integer event percentages round upward to preserve fractional crossings;
  the value topics retain float precision. Events/logs mark severity changes
  and recovery rather than repeating an unchanged warning each second.
- Status reads the latest CPU topic snapshot instead of taking a competing
  hardware sample in Comm. System owns CPU sampling after startup. SDK idle
  counter deltas use modular arithmetic in the configured counter type, so
  32-bit runtime-counter wrap cannot underflow the load calculation. Simulation
  resource readings/setters are atomic for native worker tests.
- The 64 KB log ring and large VM buffer already use hal_big_alloc/PSRAM; no
  duplicate allocations were introduced. Startup now cuts MCU-controlled VPORT,
  GEN and row outputs before log/VM allocation can fail. A forced early restart
  inhibits outputs even before cleanup hooks are installed, and cannot mark
  unverified isolation successful. Later boot checks still verify the gate and
  matrix hardware; this does not prove a physical power/reset waveform.

Evidence: full SIM 48/48; full UBSan 48/48 plus final four affected test groups;
POSIX suite 14/14 plus final entry-watchdog/Recovery integration checks. Resource
cases cover 85% warning, fractional/exact boundaries, both heaps, no PSRAM,
UINT32_MAX capacity/free math, one-second sampling, recovery, log severity,
unchanged-warning suppression and no pressure-induced reset. Status snapshot
and early failure without cleanup hooks are covered. ESP32 board/bench/demo
and Alert/sampler IRAM checks pass with ESP-IDF 5.5.4. No flash, actual CPU-load
accuracy, heap-stress board test or physical output/reset timing was performed.

## LOG-02 / ticket 81 — retained and persistent crash log (13 December 2026)

Software implemented; 81/106 tickets implemented, 25 remain, starting LOG-03.
Physical crash/reset/power-loss acceptance remains final bench work.

- Enabled log records also enter a 200-slot RTC ring. Two CRC-protected headers
  commit alternately; per-record CRCs include sequence numbers. A torn new
  header/record or overwritten-but-uncommitted oldest slot is rejected without
  unchecked indexes or fabricated records. Chronology survives 16-bit sequence
  wrap. Byte formats are explicitly little endian and fit the existing 4096 B
  retained region with separate health-capsule and boot-metadata areas.
- Startup after panic/watchdog, a health-controlled reset or a pending failed
  archive copies previous-boot records into the 16 KB blackbox partition. Four
  4 KB banks rotate; payload/header CRC and a final magic commit identify a
  complete snapshot. The written bank is read back before RTC is reused. A
  failed new erase/write preserves the prior complete bank, freezes pending
  RTC evidence and retries at a subsequent warm boot. Normal boot does not
  replace the last crash snapshot; losing RTC still leaves completed flash.
- Metadata includes cause, failing context/detail, full boot count, generation
  and cleanup/isolation status. Bare hardware reset detail is -1 (unknown).
  A stale health capsule awaiting durable crash counting is not archived twice;
  a new fault with identical cause/time/CRC is recognized by its pending marker.
  Health writes cause after the immediate output cut; flash is never written
  on the crash path. The independent watchdog remains the fallback if logging
  itself is stalled. Failed/missing verification never becomes confirmed.
- Normal entry increments the boot-count key through the diagnostics leaf,
  stamps the ring modulo 64 and emits the boot record. A corrupt/unreadable
  counter is not overwritten. Low-memory initialization clears stale handles;
  unrecoverable allocation failure uses the existing safe restart path.
- Logging, source levels, reads and lost counts share the diagnostics lock.
  Factory retained clearing acquires that lock under the health guard, disables
  the RTC writer until boot and invalidates the cached crash snapshot. It cannot
  race a logger that repopulates erased retained memory; calibration stays under
  the existing settings/HAL preservation policy.
- ReadBlackBox/BlackBox keep their original protobuf field numbers. Optional
  offsets/counts and snapshot metadata expose all 200 records in <=32-record,
  <=600-byte pages. An unchanged empty request returns the latest 32 records.
  Invalid pages return explicit errors; remembered replies and partial USB
  sends preserve page identity. The Frame scratch is allocated in large memory.
  CLI black-box --output reads/validates all pages before saving. The CLI's
  ExitSafeMode message mapping is also covered by a new interoperability test.

Evidence: full SIM 50/50 and full UBSan 50/50, with subsequent focused checks for
final stale-capsule/RTC-loss cases; POSIX suite 15/15 including 80,000 concurrent
records, level changes/reads, sequence wrap and factory clearing; real demo-only
blocking service 1/1. Tests cover retained wrap/filtering, torn headers/records,
four-bank rotation/invalid commit, archive failures/retry, preserved metadata,
boot-counter persistence/corruption, loss of RTC with flash retained, all seven
USB pages, legacy request, invalid ranges, dedup/partial sends and Python/C
interoperability. ESP32 board/bench/demo builds and Alert/sampler IRAM checks
pass with ESP-IDF 5.5.4. CI is updated but has not run remotely. No flash, actual
crash/reboot/power-cut durability or physical isolation test was performed.

## LOG-03 / ticket 82 — live logs, levels and VM services (13 December 2026)

Software implemented; 82/106 tickets implemented, 24 remain, starting LOG-04.
No physical flash/test has been performed.

- Comm sends enabled diagnostic records to Flow in 32-record/512-byte batches,
  or smaller batches after 100 ms. Log priority stays below replies, faults,
  events and values. Frame staging lives in large memory; data is explicitly LE.
  A fresh connection reads the available ring window and starts a new cursor;
  TX epoch changes handle disconnect/reconnect even between polling rounds.
- Loss accounting is in records, not packets. A locked diagnostic read reports
  records overtaken before that reader's cursor; a separate window API starts
  correctly even across modulo-u32 cursor wrap. Ring occupancy is independent
  of the cursor and counters saturate. Ordinary ring rotation does not claim
  that already streamed records were lost.
- TX entries track log record counts and reported loss. Priority eviction adds
  the evicted record count; refusal of a new batch is counted by the producer.
  Delivered-loss and pending-loss metadata allow a final empty Log notice and
  retry it if that notice itself is evicted. Slow/no-new-data links therefore
  still receive the final lost count when capacity returns. Generic packet-drop
  metrics and retained capture-packet behavior keep their existing meanings.
- SetLogLevels validates all 32 bytes, persists the table, then atomically
  replaces live levels. A failed write never partially changes the live table.
  The handler lives in settings_flow to preserve the existing dependency
  direction (Flow must not depend back on Settings). Boot still restores saved
  levels. Entry's settings notification reads the RAM cache rather than NVS.
- VM log1/log2 implement services 0x0800/0x0801: level 0..3, message id
  0x8000..0xEFFF, source 0x80+PT and preserved raw value cells. Invalid levels,
  reserved/wide ids and stack underflow cannot forge system logs or partially
  pop arguments; a runtime trap isolates only the offending protothread.
- CLI logs prints decoded batches/lost counts; log-levels updates one source
  slot through the full table request. Source slots >=31 share the existing
  final table entry. Existing transport fixtures distinguish unsolicited logs
  from their explicit reply/priority checks instead of disabling streaming.

Evidence: SIM 52/52, full UBSan 52/52, POSIX 15/15, real blocking demo 1/1;
Python/C client interoperability includes level messages and log rendering.
Focused cases cover 100 ms/full-batch pacing, durable/invalid/failed table
updates, reboot reload, raw log values/source/trap isolation, 5000 records with
no false overwrite losses, blocked-link exact delivered+lost totals, eviction
of the final loss notice, high-priority preemption and reconnect replay.
ESP32 board/bench/demo builds and Alert/sampler IRAM checks pass with ESP-IDF
5.5.4. SDK was explicitly reconfigured to discover the new source files.
No flash, real sustained USB throughput, hardware timing or physical test ran.


## LOG-04 (#83): signal recorder — software checkpoint

Implemented a fixed 512 KiB PSRAM ring holding 43,690 complete 12-byte records.
Runtime controls start/stop, duration, subscriptions and reliable downloads;
publication callbacks only copy values under a brief lock. Up to 16 distinct
integer/real topics are supported. Old pending publications cannot contaminate
a new recording, and a user-topic generation change stops its recording.
System-only recordings continue across program replacement. USB disconnection
does not stop recording; reconnect permits reading the frozen ring again.

Reads require a stopped/expired recording and freeze its data for the complete
transfer. Capture and Recorder share a whole-download lease, preventing their
retained Samples packets from mixing. Capture acquisition remains independent.
Samples uses capture_id=0xFFFF, sequential block indices and the first absolute
record index in trigger_sample. The CLI validates the entire stream before
saving, including length, identity, cursor and reserved record fields.

Evidence: SIM 53/53; UBSan 53/53; POSIX 16/16; actual blocking demo 1/1.
Cases include three 100 Hz signals over 60 simulated seconds, ring overwrite,
expiry across timestamp wrap, interrupted/repeated downloads, concurrent
publishers, stopped-buffer immutability and stale callbacks after topic reuse.
ESP-IDF 5.5.4 board/bench/demo builds and Alert/sampler IRAM checks pass.
No flash or physical tests ran. The follow-up verifier memory audit below
adds capacity-limited full-startup evidence for the 2 MiB PSRAM profile.


## Follow-up audit after #83: verifier memory and scheduling

The previous verifier needed 1,138,671 transient bytes for 65,535 code bytes,
in addition to the complete firmware's 1,927,536 live PSRAM bytes in SIM. That
could not fit the N4R2 board's 2 MiB heap, even though unrestricted calloc tests
passed. Replaced per-byte typed states and u16 work queues with structural
reachability, ranked basic-block entries, bit work lists and interned immutable
13-byte states. Strict joins, all instruction/index checks (including dead
code), procedure-specific CALL/RET summaries and two-pass global checks remain.
No weaker type assumptions or new code-size limit were introduced.

The state pool is sized from available PSRAM with an 8 KiB reserve. A highly
complex type graph or other concurrent allocations can still exhaust memory;
verification then reports SYS_OUT_OF_MEMORY, never accepts unchecked code, and
releases all scratch. Full-startup capacity tests include maximum-length NOP,
21,844-branch and mostly unreachable RET code. The live/peak allocations are
1,927,536 / 2,072,764 bytes, below 2,097,152, and unchanged after every verify.
Both early/late allocation failures and distinct-state pool exhaustion release
all temporaries; the same typed program succeeds again with memory available.
The optional SIM cap/accounting is serialized in native mode and does not
replace independent memory-pressure fixtures. Heap metadata/fragmentation and
actual board free-memory margins still require the final hardware tests.

Bounded verifier progress renews Comm's heartbeat and yields one scheduler tick
per 32,768 work units. System remains the only watchdog feeder; a stopped or
stuck verifier cannot manufacture progress. SDK yields with vTaskDelay rather
than taskYIELD, allowing lower-priority System to run. The deterministic model
keeps explicit time control; native mode waits a real millisecond.

Evidence: full SIM 53/53 and UBSan 53/53, followed by final focused entry/verifier
2/2 in both builds including the new pool-exhaustion case. Native intended
suite 16/16 and blocking demo 1/1 pass. Native uploads a maximum-sized branched
package through framed USB with the real five contexts and 2 MiB cap, then
uploads/starts the ordinary counter; no watchdog/restart occurs. A temporary
independent comparison with the previous verifier agreed on acceptance for
12,000 CRC-correct mutated packages (2,316 accepted, 9,684 rejected).
One exploratory native selection accidentally included deterministic-only
entry_health and failed its manual-clock assumptions; the intended CI native
selection was rerun explicitly and all 16 passed. SDK board/bench/demo and
Alert/sampler IRAM checks pass on the final verifier. No hardware run occurred.


## DBG-01 (#84): unconditional breakpoints — software checkpoint

Runtime owns the 16-entry table and validates absolute section-7 positions as
instruction starts inside the selected PT's chapter. IDs are 0..15 and freed
slots are reused. Out-of-chapter, operand-byte, oversized PT/id and unknown
remove requests fail without truncation. Conditional, count>1 and log-only
fields were refused at this checkpoint; DBG-02 below implements them.
Comm copies a command into a bounded mailbox; Runtime applies it between turns
and sends the Result with its actual id/error. Full TX backpressure defers the
reply. An atomic VM program identity, bus generation and Flow session prevent
old commands/debug state from binding to a reused PT or a new connection.
Load/unload clears VM breakpoints, and initialization clears the old hook.

A hit pauses before the instruction with unchanged PC/stack and TURN_WAITING;
debug pause is an orthogonal flag while PT_READY remains schedulable after
Resume. Other PTs continue, and actual waits/DONE/ERROR are never fabricated or
revived by debug cleanup. The outward hook stores StoppedAt metadata; Runtime
retries a full TX queue. StoppedAt priority is between Fault and ordinary events.
Disconnect cleanup already releases breakpoint pauses, without restarting done
PTs or cancelling hardware waits; the full conditions/watchpoints lifecycle is
completed by the later debug tickets.

The identical turn body is instantiated twice through turn_loop.inc. The fast
instantiation has no debug branch/table/hook per instruction; selection happens
once per turn. A temporary paired PC benchmark compared the pre-change core
against the new empty-table path, using 1 million warm-up instructions and
100 million measured instructions per sample, 12 alternating pairs. Medians
were 0.4042495 s baseline / 0.4076065 s current, +0.8304%, below the 1% criterion.
This is a PC timing observation, not an ESP32 throughput measurement.

CLI breakpoint PT PC keeps the session open, pings and prints StoppedAt JSON;
Ctrl-C disconnects and releases the pause. The reusable Client exposes remove
within the same connection. No standalone remove command opens a new session
and accidentally discards the table. Six C acceptance cases and Python/C codec
cases cover the bounds, all 16 ids, stop-before-execution, independent PT,
mailbox ownership/stale program, disconnect and queued-notification retry.
The threaded case uploads a real two-publisher program through USB and pauses
one PT while the other, USB and watchdog stay live for over one second; it then
observes resumed publication after disconnect. Its topic owner is named worker:
other is the assembler's reserved foreign-owner token, not a local chapter id.

Evidence: SIM 53/53; UBSan 53/53; POSIX 17/17; actual blocking demo 1/1.
A final focused debug test also passed after SDK indentation warnings were
made explicit. SDK board/bench/demo builds and Alert/sampler IRAM checks pass;
SDK configuration explicitly included the new source files. Full-startup
2 MiB capacity checks still pass: live 1,932,288, verifier peak 2,077,516 bytes.
CI's native build/test lists include debug_threads; remote CI has not run.
No physical timing, board flash or hardware test has run.


## DBG-02 (#85): condition, count and log-only breakpoints

Creation validates the complete <=64-byte expression, including dead code:
PUSH_*, LOAD_L/G, scalar arithmetic/conversions/comparisons/bits, forward-only
JMP/JZ/JNZ and HALT. It checks full instruction/constant/buffer/local indices,
jump boundaries and every reachable operand-stack depth. A terminal HALT or
implicit end needs a nonempty top value. Empty condition means true. Conditions
use the separate eight-cell scratch stack explicitly specified by ticket #85;
they read locals/globals without borrowing or consuming the live VM operand
stack (which can already contain 32 cells). The manual's broad copy-of-stack
wording is resolved by the ticket's concrete separate-stack contract. The
self-contained expression cannot read arbitrary live stack cells. No heap is
used and execution is bounded at 64 steps. Stored VM state remains unchanged.

Scalar arithmetic is shared with the VM so integer wrap, signed overflow
corner cases, logical shifts and float/NaN conversion semantics agree. A
runtime expression error (e.g. data-dependent integer division by zero) makes
that condition false, emits one warning per continuous error episode and does
not trap the program. A successful evaluation re-arms the warning.

Only true evaluations increment the saturating u16 hit count. Zero/one acts
on the first true visit, three on the third. The target is a threshold: on the
Nth and later true visits the action runs, following the backlog pseudocode.
Log-only writes INFO/F00B with PT and absolute PC, then continues checking other
entries and executing code. Wide wire counts are rejected before truncation;
invalid creation does not allocate or partially overwrite a breakpoint.

Debug-only work (each matching entry, even an empty log-only expression, plus
each condition instruction) has a turn budget. Once D10 units are reached,
the interpreter finishes the current real instruction then cooperatively ends
the turn. This also bounds sixteen colocated log-only entries and avoids
replaying part of an instruction/condition on the next turn. Real instruction
counts, actual waits and traps keep their meaning. All these checks/macros are
absent from the existing debug-disabled turn-body instantiation.

CLI breakpoint now accepts --condition-hex, --count and --log-only. The Python
client validates the actual byte length, including non-byte memoryview inputs,
and C/Python codec tests preserve every condition byte, full count and flag.
Repeated Hello while already linked is idempotent and preserves the table;
a physical disconnect or session timeout changes the session and clears it.
The earlier documentation implying every Hello starts a fresh session was
corrected; product code already used the actual Flow epoch.

Evidence: SIM 54/54, UBSan 54/54, native 17/17 and blocking demo 1/1 pass.
Eight condition cases cover read-only full-stack snapshots, every CFG stack
path, allowed indices, all forbidden side effects, byte/stack bounds, integer
and real edges, arithmetic failure and work limits. Ten Flow/VM cases include
false visits not counted, third-true stop, log-only continuation, 65,540 visits
across u16 saturation, invalid creation and failure/recovery. The native live
publisher test now receives an actual conditional/count=3 breakpoint through
USB while the other publisher, communication and watchdog continue. Final
focused SIM/UBSan tests cover all sixteen empty log-only entries, and a final
client test covers a memoryview whose byte length exceeds 64. SDK board,
bench and demo builds plus Alert/sampler IRAM checks pass with explicit source
reconfiguration. No physical test or flash ran; next is DBG-03 (#86).


## DBG-03 (#86): Step, Resume, Pause and complete variable snapshots

Comm copies the complete request and posts a coalesced, pointer-free CMD_DEBUG
wake to Scheduler. A dedicated outward callback dispatches between turns;
Entry also polls for deferred TX/link cleanup and the wake-before-payload race.
A full scheduler queue refuses the request before publishing its payload, so
an error response cannot later mutate the VM. Full wire PT ids are checked
before casts. The Scheduler/Interpreter do not depend back on DebugControl.

Pause is an orthogonal debug flag and is idempotent while already paused.
Resume skips only an already-hit breakpoint at that same PC, once; a later
visit is checked normally. Step bypasses breakpoints for one actual instruction
and then pauses with StoppedAt reason 1. Its PC follows the real opcode width,
jump or call target, not a hardcoded +1 byte. A waiting SYSCALL remains a real
WAITING context with its operation id/deadline intact. A subsequent Step can
wait for completion before executing its one instruction; Resume never forces
it ready or cancels hardware. Stepped HALT and traps retain DONE/ERROR and are
inspectable, and debug controls cannot revive them. Context reset removes
stale resume-skip bookkeeping. The debug-disabled loop still has empty debug
macros, including the new post-instruction/error hooks.

StoppedAt appends sequence=4, a nonzero monotonic stop event identifier.
Control Result.position is the prior stop fence. The console waits for a new
Step event beyond that fence, including early delivery before its Result and
32-bit wrap; old queued events cannot complete a new Step. A stop stays pending
until all framed bytes are accepted by HAL. Flow exposes exact session/event
pending/delivery state, including partial packets. Priority eviction therefore
causes retry with the same event sequence, without duplicate queue entries or
using the retained Samples lease. A control/program/session change cancels
obsolete local pending notices. Delivery state resets with the TX epoch.

ReadVariables is Runtime-only and creates a frozen copy of stack (up to 32),
16 locals and all 256 globals only for a debug-paused or terminal PT. A single
1232-byte PSRAM snapshot is allocated at startup. Later hardware completion or
Resume does not change it. Explicit <=32-global pages fit 600-byte packets,
including worst-case uint32 values; stack and locals repeat for consistency.
The original field numbers stay unchanged. ReadVariables appends snapshot=2,
offset=3,count=4. Variables appends snapshot=4,offset=5,total_globals=6,
next_offset=7,last=8,protothread=9,position=10,state=11,error_code=12,
error_position=13,debug_flags=14. A new snapshot uses snapshot=0,offset=0;
count=0 defaults to 32. Existing ids retrieve that frozen snapshot even after
Resume. A new snapshot replaces the old id; program/session changes invalidate
it. Offset 256 is an empty terminal page; invalid offsets/counts are refused.
A deferred reply is not recopied, and a VM change before delivery converts it
to PRG_STATE_NOT_ALLOWED. No general message fragmentation was assumed.

CLI debug keeps one connection with break/remove/step/resume/pause/vars/help/
quit. A bounded stdin-reader thread never touches serial; the main loop keeps
USB alive, handles notifications and issues requests. Step waits for its new
stop before accepting a queued vars command. The Python client reassembles all
256 globals and validates identity, metadata, page bounds and repeated stack/
locals before returning or saving a JSON file. Invalid/partial/time-out data
never overwrites the output. The codec peer build now depends on the Python
proto target, so focused interoperability builds cannot use a stale schema.

Evidence on final production sources: SIM 54/54, UBSan 54/54, native 17/17 and
blocking demo 1/1 pass. DebugControl has 18 acceptance cases: exact single-step,
new/current breakpoint resume, preserved real waits/operation ids, HALT/trap
state, all 256 frozen globals, deferred snapshot/VM invalidation, scheduler
queue pressure and CMD_DEBUG dispatch, and retry after an accepted Stop is
evicted. Python/C interoperability has 28 cases, including console sequencing,
malformed/changed pages, partial-file refusal, packet bounds and stop fences.
The real-thread test uploads two publishers, holds one at a conditional
breakpoint, steps LOAD_L, reads eight frozen pages, resumes to the next hit,
pauses/resumes the other PT and observes live USB/watchdog plus disconnect
cleanup. Full-startup 2 MiB capacity checks still pass: live 1,933,520 and
verifier peak 2,078,748 bytes. SDK board/bench/demo and Alert/sampler IRAM checks
pass. No flash, physical latency or hardware validation ran; next is #87.


## DBG-04 (#87): signal watchpoints and owned capture

Eight Runtime-owned watchpoints use ids 16..23, distinct from breakpoint ids
0..15. Watchpoint Result.position/Result.watchpoint returns that id and
watch_generation a nonzero lifetime token. RemoveBreakpoint removes either
kind. Unknown network is BUS_UNKNOWN_TOPIC; the ninth watch is DBG_TOO_MANY.
Numeric comparisons >, <, = accept INT/REAL, reject NaN thresholds, compare
integer samples without rounding to float, and fire on every matching
publication. Compare 0 detects a change in raw bytes/length (including BYTES).
A Bus SYSTEM_ACTION observer receives the exact prior value, full program
epoch and 64-bit publication serial captured under the Bus lock. Callbacks
run outside that lock: concurrent, out-of-order callbacks cannot invent a
change or replay a publication preceding registration.

Publisher callbacks only compare/copy bounded metadata and enqueue work.
Pause posts canonical CMD_PAUSE_ALL to the Scheduler's outward debug binding;
actual per-PT debug pauses happen at Runtime boundaries, retaining real I/O
waits and ordinary global pause ownership. StoppedAt reason=3 reports live
PT stops. Logs and Capture also run in Runtime. There are 32 pending hit slots,
an eight-hit round budget, rate-limited loss/error diagnostics, and a retained
pause retry if the Scheduler queue is full. Removing/reusing a slot, changing
program, or losing the Flow session invalidates queued work by lifetime and
full program/VM/session epochs. Removing a watch does not undo an existing
pause; Resume or session cleanup does.

Capture actions validate/save all capture parameters, including trigger row,
kind, level and pretrigger percentage. They share the normal asynchronous
sampler and retained Samples pipeline. Capture status/Samples are unsolicited
(request_id=0), tagged by watch id and generation, and never reuse the watch
registration RPC id. Busy capture reports a diagnostic rather than replacing
an independent acquisition. Removing a watch cancels only the capture owned
by that exact id/generation; delayed old cancellation cannot affect a reused
slot or manual acquisition. Cancellation still waits for the HAL terminal
state before resources are released.

The persistent Flow console supports `watch` and removing ids through 23;
it prints asynchronous capture blocks/status with their lifetime identity.
Step waits accept a newer watch stop as an interruption instead of timing out.
Wire additions: Result.watchpoint=5/watch_generation=6 and
Samples.watchpoint=6/watch_generation=7. Existing field numbers are unchanged.

Validation: full SIM 55/55, undefined-behavior checks 55/55 and native concurrent
suite 18/18 pass. Eight acceptance cases cover all comparisons, capacity,
Runtime-only pause, temperature 31 > 30 starting analog capture with temporal
values, distinct trigger row/pretrigger retention, generation-safe owned
cancellation, overload retry/loss reporting, stale program and session work.
A controlled two-publisher test deliberately delivers the second Bus callback
first and verifies exact previous values/publication cuts outside the Bus
lock. Python/C codec tests cover saved capture parameters, handles, invalid
inputs and unsolicited status/Samples metadata. ESP32 board/bench/demo builds
and IRAM checks are recorded in the accompanying applied checkpoint.
No flash or physical tests ran; next is DBG-05 (#88).


## DBG-05 (#88): disconnect/timeout cleanup

The link hook now posts a coalesced CMD_DEBUG boundary wake as well as recording
the disconnect generation. Runtime clears all breakpoint/count/condition and
watch registrations, pending Step/debug pauses, pending stop notices and frozen
variable snapshots (including clearing the cached cells). Session-tagged copied
commands and deferred replies cannot act or be sent after reconnect. Queued
watch actions validate their lifetime; owned captures cancel and drain through
the normal HAL completion barrier. New sessions can reuse all 16 breakpoint
and eight watch ids without inheriting their previous contents.

Cleanup deliberately preserves actual WAITING deadlines/operation ids,
DONE/ERROR states and independent ordinary global pause ownership. READY PTs
resume on the next scheduling opportunity; a real hardware/timer wait completes
normally. Comm never mutates the VM. Physical USB loss triggers cleanup promptly;
logical silence while USB remains present triggers at the existing 3000 ms
Flow timeout. Both paths use the same Runtime cleanup and epoch fencing.

Validation: full SIM 55/55 after production changes; new targeted C tests
(21 debug-control cases and nine watchpoint cases) pass in SIM and UBSan.
Acceptance checks the exact 2999999/3000000 us boundary, Runtime-only mutation,
execution after breakpoint removal, full handle reuse, pending mailbox Pause
and Step discard, preservation of a real operation/error/global pause, and
cancellation of an armed watch capture after logical timeout. The full-firmware
long timeout fixture advances all five contexts so it tests Flow silence
without accidentally simulating a dead CAN heartbeat. Native debug and observer
tests 2/2 pass; all three ESP32 variants compile. No hardware tests or flash ran.
Next: CAN-01 (#89), network identity and Cyphal presence.


## CAN-01 (#89): Cyphal transport, identity and presence

Pinned libcanard v4.0.0 and o1heap 3.0.0 sources are self-contained modules;
lib/DEPENDENCIES.json records exact official repository commits, including the
vendored public_regulated_data_types DSDL snapshot. This snapshot keeps fresh
builds offline after installing tools, rather than requiring a submodule fetch.
Upstream licenses are preserved. Nunavut 2.3.1 generates C11 standard uavcan
and custom spaghetti types with support headers; input/output content hashes
cache generation and detect missing/corrupt generated files. Root CMake tracks
DSDL changes recursively. CI installs the pinned generator in both build jobs.

The transport uses an aligned 16 KiB o1heap arena allocated at startup. The
Classic CAN TX queue is priority ordered, capped at 128 frames, and retries HAL
backpressure. Reassembly verifies Cyphal CRC/toggle/transfer ids through
libcanard; subscriptions and extents bound receive memory. There are up to
200 subscription records, 256 outgoing transfer-id sessions, eight outgoing
requests and eight outstanding served replies. Registered subscription state
uses PSRAM and can fail explicitly if capacity is exhausted. Callbacks run
in CAN context outside the transport lock and may reenter publish/respond.
Responses preserve request priority and transfer id; missing/expired response
contexts are refused. Outgoing RPC expiry calls the handler with NULL/0 and
its transfer id; late replies are ignored. Service ids, node ids, priorities,
lengths and null payloads validate before allocating sessions.

The maximum serialized transfer is 602 B: Tunnel's array length plus its
600-byte protobuf Frame. Custom Value is 7 B, maximum Event 11 B; capture/Flow
transport packet limits are unchanged. New test cases independently construct
and decode CAN peer frames (including CRC), check a full 602-byte transfer,
priority, heap-exhaustion rollback/recovery, transfer-id wrap and backpressure.

The saved node setting 0x0040 is reused. Unassigned 0xFF chooses
1 + CRC32(factory uint64 in little-endian bytes) modulo 120 and persists it
before joining. GetInfo uses those eight factory bytes followed by eight zeros
as its stable 128-bit UID, reports build software version, protocol/hardware
versions and ISA-major<<32 | ISA-minor<<16 | API-level in the VCS field.
Standard Heartbeat publishes every second with locked health/mode and topology
version modulo 256 (empty topology initially 0). Entry services CAN even with
no received frame; Comm supplies mode/status and persists later node changes.
Recovery keeps CAN disabled, with explicit startup state reset preventing
references to an earlier simulated boot. Flow-written node settings apply
from the RAM cache; choosing 0xFF again computes/persists an automatic id.

Heartbeat alone has no UID. A same-node presence therefore initiates GetInfo
from a temporary free source id while continuing to serve the old identity.
A matching reply proves the peer UID. Equal UID is ignored as loopback; a
lexicographic UID tie-break leaves one node at the old id and moves the other
to the next recently unused number, logging CAN_NODE_CONFLICT. The previous
source's queued frames are discarded, outstanding RPCs expire, and Comm
persists the selected id with retry on storage error. No NVS operation runs
inside CAN. Failed/unanswered probes retry three times and a later presence
can initiate another; no UID is inferred from heartbeat payload bytes.

Validation: full SIM 55/55; UBSan 55/55; concurrent integration 19/19;
blocking-demo watchdog 1/1; board/bench/demo ESP-IDF builds and alert/sampler
IRAM placement checks pass. Twelve CAN cases exercise persistence, standard
Heartbeat/GetInfo, CRC/duplicate/address rejection, RPCs/timeouts, reentrant
priority-preserving responses, live settings changes, max payload/heap recovery
and conflict/loopback/storage-failure cases. A native five-context test receives
ten peer heartbeats and transmits presence for ten seconds without watchdog
or restart. Existing full-startup 2 MiB PSRAM checks remain green. These are
software peers, not physical two-board acceptance; CAN wiring, simultaneous
power-up, physical bus faults and throughput remain final bench work.
No flash or hardware test ran. Next: CAN-02 (#90), shared signal publication.


## CAN-02 (#90): shared signal output and priority under pressure

Bus set_sharing selects LOCAL/PUBLISHED/RECEIVED and a unique local CAN channel.
Immutable 32-byte Topic snapshots reach RemoteHook outside the Bus lock only
for PUBLISHED topics. The additional RemoteObserver includes the full program
and sharing generations plus 64-bit publication serial, captured with that
sample. It prevents delayed callbacks from acting in a reused topic/mapping.
LOCAL and RECEIVED never echo onto CAN. The legacy set_received boundary also
advances sharing generation so a role change invalidates pending output.

Publisher callbacks copy into a fixed 32-slot priority queue, with no DSDL
serialization, transport allocation or diagnostic writes. Per-topic state
accepts at most one sample per 10000 us, retaining source timestamps; delayed
older publications cannot reset a newer mapping's rate limit. Event and BYTES
samples have priority 2; numeric values use 3 for period_ms<=100, otherwise 4.
CAN processes at most eight queued samples per round, validates their exact
mapping/program generation and serializes Value (7 B) or Event (up to 11 B),
using origin milliseconds modulo 65536. A mapping/program change discards stale
pending samples and purges queued signal transfers. HAL-accepted prefixes
cannot be recalled; atomic topology lifecycle integration remains TOP-02.

A full ingress queue admits more urgent samples by replacing a less important
one; otherwise it drops and counts the new sample. The pinned libcanard v4 TX
adapter traverses its documented readable AVL links, uses public pop/free
operations and evicts complete remaining transfers of strictly lower priority
when traffic of priority <=3 needs space. Equal/higher priority traffic is
preserved. Already-sent suffix loss yields an incomplete transfer at the peer,
not a fabricated complete payload. There are no vendor-source modifications;
a compile-time layout assertion guards the adapter's pinned representation.
Loss/expiry counts are reported from CAN, outside publisher callbacks.

Protocol clarification: channel 990 is reserved because subject 1000+990=1990
is already PowerQuota. Other channels 0..999 remain valid. Accepting both would
make a one-byte Event and the four-byte quota indistinguishable; set_sharing
therefore rejects 990 rather than routing ambiguous data. Topology allocation
must skip it. The canonical subject id table is unchanged.

Validation: full SIM 55/55 and UBSan 55/55 pass; final Bus/CAN targeted UBSan
checks also cover the legacy received-role invalidation. Concurrent suite 19/19
and all three ESP32 builds pass, with IRAM checks. Eighteen CAN cases include
exactly 100 transfers from 1000 publications in one second; no LOCAL/RECEIVED
output; source time/quality/priority and 16-bit time wrap; distinct Event/Value
encodings; channel validation; old queued sample/transport removal; nested
mapping callbacks arriving out of order without resetting the new rate limit;
whole multiframe low-priority eviction and protection of fault traffic.
The native ten-second five-context case also forwards shared values with
monotonic values and origin-time spacing >=10 ms while maintaining presence
and the watchdog. No physical timing, simultaneous topology switch, CAN bus
throughput or flash has been tested. Next: CAN-03 (#91), incoming shared data.


## CAN-03 (#91): received signals and source-presence leases

Incoming routes bind an explicit board-table index (0..31) to its expected
node (1..125). A frame cannot choose its owner. listen(channel, network)
requires an existing OWNER_CAN topic, RECEIVED role, matching unique channel
and a bound source. Topology discovery will provide the stable index/node
association in TOP-01, and topology installation calls listen in TOP-02.
Binding one node to two board slots, binding the local node, invalid roles,
unknown topics and reserved channel 990 are refused.

A port-aware callback carries the subject and immutable subscription lifetime
captured under the transport lock. Rebinding resets partial reassembly, while
normal monitoring callbacks remain independent. Receipt checks node, lifetime,
source generation and exact Value/Event encoding before an atomic Bus commit
against program epoch, sharing version, channel, source index, role and owner.
Changing a source invalidates prior Bus bindings before publishing the new
association. Deferred old receive/loss work cannot overwrite replacement
bindings. A new valid route installed before CAN observes a program change
survives that change; stale routes are removed. forget_all removes received
routes, preserving standard services, source identity associations, local
outgoing signals and independent monitors. A monitor unsubscribe likewise
preserves an active route.

Value retains its quality field; Event retains bytes, length and source time.
The low 16-bit millisecond origin extends to the nearest local epoch with
underflow protection. This assumes a synchronized time base; standard time
synchronization and unequal-boot clock alignment remain an explicit full-goal
audit item, not a proved physical clock claim. Future timestamps cannot wrap
unsigned stale-age arithmetic. No received topic is echoed onto CAN.

A source loses its lease exactly 3000 ms after its last presence. Before any
presence, a newly configured source has a three-second initial lease. Data
frames do not renew it, and an expired lease overrides wire GOOD quality.
A fresh presence followed by a valid sample restores quality immediately.
The common CAN round performs 32 small lease checks; mapping scans occur only
on configuration or loss transitions rather than 32*256 locks on every frame.

Quality-only loss/stale transitions now wake VALUE readers and Flow using
their last filtered sample and original timestamp, without a new publication,
watch/capture action, event payload or empty initial sample. This also covers
byte values and recovery that a numeric deadband suppresses. UNREACHABLE is
preserved by mark_stale until a genuine publication recovers it. System
quality expiry and producer loss share the same notification path.

Validation: full SIM 55/55, UBSan 55/55, concurrent suite 19/19, blocking-demo
watchdog 1/1 and all three ESP32 variants pass; alert/sampler IRAM checks pass.
Seven new CAN cases (25 total) cover owner/encoding/quality checks, no echo,
exact lease expiry, byte events/time wrap, route/monitor independence, source
rebinding and stale-loss fences, a new program route installed before CAN runs,
and a pre-rebind partial transfer that cannot finish in the new lifetime.
Two new Bus cases cover byte-quality notifications, no fabricated initial
sample and filtered-data identity during quality recovery. The native
five-context case receives thousands of values for ten seconds, checks silence
changes only quality, rejects a different sender and recovers after presence,
with the watchdog live. No physical two-board, clock precision or flash test
ran. Next: TOP-01 (#92), stable discovery and paged board listing.


## TOP-01 (#92): stable discovery and complete paged board inventory

The 32-slot roster includes this board at index 0 and up to 31 peers, matching
the 32-board network limit. RemoteBoardState follows UNKNOWN/PRESENT/SILENT/
LOST = 0/1/2/3. Presence updates last_seen, topology version and state;
silence >1 s is SILENT and >=3 s is LOST. New/changed states publish the
canonical 8-byte board_presence event: node, state, low 48 UID bits. The full
64-bit UID remains in the roster. Unknown nodes can appear with UID 0 while
GetInfo is pending, but cannot own received topics until identity is confirmed.

Standard GetInfo supplies UID, name, software major.minor and packed ISA/API.
There is at most one query admission per CAN round, with transport-bounded
outstanding requests, three 500 ms attempts and a cooldown before another
cycle. Cancelling an obsolete query suppresses its callback; old replies cannot
satisfy its replacement. A confirmed UID keeps its source index when its node
changes. A different UID reusing a node receives a different slot while the
old identity remains LOST, unbound and unreachable. UID-prefix collisions
with different 128-bit suffixes are rejected rather than merged. Known identity
slots are retained; a full roster rejects additional peers without stealing
configured ownership. Dead unidentified probes can be reused. Invalid protocol versions and node
names outside the standard ASCII alphabet cannot claim an identity or inject
invalid strings into the Flow roster.

Lost/rebooted sources suspend their configured routes while identity is
rechecked. A confirmed same-UID return restores those routes without requiring
a new topology; a different UID cannot inherit them. The discovery heartbeat
consumer uses an independent port callback, so normal monitoring subscriptions
cannot replace it. The canonical list API returns a separate immutable view
valid until the next list call; concurrent users have a locked caller-owned
snapshot API. find returns confirmed non-LOST identities only. No mutable CAN
registry pointer is handed to Comm.

Boards and BoardList now expose explicit snapshot paging. Boards appends
snapshot=1,offset=2,count=3. BoardList keeps boards=1 and appends snapshot=2,
offset=3,total=4,next_offset=5,last=6,generation=7. BoardInfo keeps fields 1..9
and appends topology_version=10,last_seen_us=11,source_index=12. A request with
snapshot=0,offset=0 freezes a roster; later pages use that id. Up to eight rows
are attempted (default four), reducing the page until the actual protobuf +
CRC/COBS packet fits 600 bytes. Terminal offset==total is empty and last.
Pages stay frozen through live presence changes, retain the exact deferred
reply under TX backpressure and invalidate on Flow session changes. No fifth
link hook or generic fragmentation layer is introduced.

Local inventory remains readable in Recovery with CAN disabled (node 255),
and local labels refresh from the settings RAM cache. The Python boards method
checks every page's snapshot/generation/total/cursors, row bounds, source-index
ordering and confirmed-UID uniqueness before returning. Several UID-0 unknown
nodes are allowed. The CLI writes JSON only after the complete roster validates;
malformed pages or a timeout cannot produce a partial saved inventory.

Validation: full SIM 55/55, UBSan 55/55, native suite 20/20, blocking-demo
watchdog 1/1 and board/bench/demo ESP-IDF builds pass, with IRAM checks. Twelve
C discovery cases cover three identities, exact silence/loss transitions,
UID-stable node migration, different-UID node reuse, reboot/loss confirmation
and route recovery, 32-row adaptive frozen pages with 64-bit time-width stress,
capacity, query retries, deferred pages, session cleanup and CAN-disabled
local inventory. Three Python/C codec cases exercise all 32 rows, corrupt
page/row variants and timeout handling. A real five-context native test
exchanges two peers' GetInfo transfers, reads three-board USB pages, emits a
loss event, preserves frozen pages and recovers at the original index.
Full-startup 2 MiB PSRAM checks still pass: live 1,960,311 bytes and verifier
peak 2,079,602 bytes. Physical discovery, wire timing/clock synchronization,
simultaneous power-up and flash remain untested final bench work. Next:
TOP-02 (#93), validated persistent topology installation.

## TOP-02 (#93): durable topology, Runtime transition and full-plan transfer

- Public apply/load_saved APIs and Flow Topology (21) work for bounded single
  packets; TopologyTransfer (63) supports complete plans without growing the
  4752-byte Frame. Two 4104-byte plans live in PSRAM; small encoding/reply
  scratch lives in internal RAM.
- The explicit transaction has OPEN/DATA/COMMIT/ABORT/STATUS, canonical-body
  rolling CRC, exact duplicate checking, frozen response metadata and session
  expiry. A complete 32/32/192/32 plan uses 832 bounded DATA packets and saves
  a lossless semantic 3308-byte encoding.
- A 64 KiB topology partition holds two 32 KiB CRC-checked banks. The commit
  footer is programmed last. A prepared bank never supersedes a committed
  one; corrupt copies fall back or boot Safe. A lost readback is resolved by
  re-reading storage, never by assuming the write failed. Unresolved outcomes
  keep the VM stopped until restart. Explicit validated repair does not erase
  packages, settings or calibration.
- Application is asynchronous: Comm owns storage and reception; an outward
  program-manager barrier owns Runtime stop/cancellation/isolation, registry
  installation, unchanged-package reload and resume/rollback. Stopped/paused
  programs retain their condition; health shutdown cannot resume code.
- Package topic/driver binding precedes sharing assignment. Unconfirmed
  producers remain RECEIVED/UNREACHABLE with no CAN authority; confirmation
  resolves only an exact Bus epoch/mapping. Old producers cannot overwrite a
  signal that moves locally. Committed aliases survive peer product refresh.
- Full u32 versions are acknowledged; Heartbeat carries modulo 256. Canonical
  ordering makes identical reapplication a no-op, including reordered lists;
  a different plan with the same current version is refused.
- The loader rejects provable constant calls to unknown devices (DEV_UNKNOWN),
  including calls whose other arguments are loaded from locals. A lightweight
  Comm preview checks the immutable attached package against candidate IDs
  before flash preparation or stopping code. This uses at most two bitmaps
  (16 KiB for 65535 bytes), not a second typed-state graph. Data-dependent IDs
  remain guarded at Runtime; no universal static proof is claimed.
- Saved plans take precedence over compiled fixture defaults. Expected lost
  identities are retained; only unreferenced LOST identities may be recycled
  after an explicit replacement, with old subscriptions and scopes invalidated.

Validation evidence: /tmp/topology-final-sim-tests.log (58/58),
/tmp/topology-final-ub-tests.log (58/58),
/tmp/topology-final-native-tests.log (20/20),
/tmp/topology-final-demo-tests.log (1/1);
SDK /tmp/topology-final-{board,bench,demo}-build.log and
/tmp/topology-final-{alert,sampler}-iram.log all pass. Hardware validation
remains the final bench step requested by Andrea. See tools/FLOW_CLI.md for
JSON, transfer semantics and commit-outcome handling. Next: TOP-03 (#94).


## TOP-03 (#94) — complete topology difference and source compatibility

Implemented UID-based missing/incompatible/extra classification and GetInfo
firmware-major capture, with paged lossless TopologyDiff notifications/reads.
The private controller exposes only committed expected identities. The registry
mailbox keeps VM mutation in Runtime, preserves remote loss during detach and
never treats reappearing presence as device READY. Standard GetInfo remains the
identity authority; the vendor read-only full-version proof has two outstanding
requests maximum, a 500 ms timeout and one-second refresh. Late challenges,
node/UID replacement, reboot and loss cannot restore stale signal permission.
Versions 1 and 257 are explicitly tested as incompatible despite equal
Heartbeat bytes. No cryptographic topology-content digest is claimed.

Final software evidence (14 December 2026): /tmp/topology-diff-final-*.log
(SIM 58, UBSan 58, native 20, demo watchdog 1, SDK board/bench/demo and IRAM).
19 topology-discovery cases cover missing at startup, incompatible ISA/firmware,
full-version aliases and stale challenges, service response encoding, complete
64-UID reports, frozen reads, evicted notifications, partial writes and reconnect.
42 Python cases include complete 64-UID comparisons, all malformed metadata,
ordering, duplicate/group/overflow checks and timeout; the CLI bounds refinement
passed separately in /tmp/topology-diff-final-cli-tests.log. Hardware gates are
explicitly deferred by user instruction. Next: DEV-04 (#95).


## DEV-04 (#95) — transparent remote commands and fresh device state

Implemented both sides of DeviceCommand 201, exact deadline and retained
result/status delivery, identity/binding/lifecycle fences, same-transfer retry
and bounded replay, owner-only command validation, opaque driver tokens and
cancellation of unsent requests. A result slot is reserved before execution;
full tables reject new work rather than overwriting live results. Server
responses have serial-tagged permits, and service-201 HAL frame timestamps
prevent stale queued requests or responses from being consumed as new work.
No extra nonce/timestamp was added to the 8-byte/6-byte DSDL contract.

Health now includes remote CAN-owned ranges. An observer retains exact commit
ordinals with monotonic 64-bit atomics; metadata admission and Runtime state
changes remain separate. The 4 KiB bookkeeping table is in PSRAM, registration
failure releases it, and out-of-order callback tests prove that old observations
cannot recreate READY while new commits survive delayed observer delivery.
Successful zero-topic commands prove driver readiness on either board. Other
devices require an actual new good value. Lost-board flags dominate and remain
sticky through a return coalesced before a Runtime turn.

Tests include capacity/reply backpressure, three attempts, 32-ID wrap/quarantine,
missing first frame, old out-of-order request, cached results across Stop,
expired cache reuse, old response permits, stale RX frames and first-frame
reassembly age, Pause/Resume/Start cutoffs, proxy command forwarding without a
DriverDef, signed results, timeout status, node cache, fresh/stale/lost/recovered
values and actual five-context VM traffic. Final software checks all passed
in /tmp/remote-devices-final95b-*.log (14 December 2026). Hardware acceptance
remains unproved and deferred. Next: CAN-04 (#96).


## Manual SetRows lifecycle audit (15 December 2026)

Implemented the previously missing Frame23 handler and CLI `set-rows`. One
bounded32-byte row/mode batch travels through the existing Runtime command
queue; successful Result follows actual row readback. Idle/Standby permission,
program/factory/health state and session are checked again at execution.
Duplicate/invalid batches cannot partially execute; pending/completed retries
use normal Flow dedup. Session loss/preemption isolates completed and changing
manual rows; new owner admission waits for cleanup. Lifecycle commands request
release before starting a program. Failure/500ms expiry rolls back through the
existing Hi-Z barrier; no hardware or safety timeout was relaxed.

Twelve end-to-end SIM cases cover deferred completion/free, full16 rows,
foreign ownership, USB takeover of CAN, new Hello before execution, active
cleanup, invalid batches, permission changes, update/factory reset, dedup and
readback failure and active-capture exclusion/terminal cleanup. Python CLI has72 cases, including real C codec roundtrip of
SetRows. SIM regression8/8 and additional transport/startup/update groups8/8
pass. UBSan regression8/8 passed before the final two added test cases; final
scope recheck8/8 also passed. An additional real loader/VM integration case
checks Normal rejection, Standby admission, unconfirmed Delete preserving
rows, and isolation before restarting the stopped program. ESP32 board/bench/demo compile:
0x123ef0 /0x60770 /0x122b40 bytes. This closes the missing SetRows implementation,
not the entire106-ticket goal. Radio Flow ownership/TX/gateway/BLE and all other
listed audits/hardware gates remain open. See app/program_manager/MANUAL_ROWS.md.

Final source checks: SIM5/5 and UBSan5/5 (`/tmp/manual-rows-verified-*-tests.log`),
including12 manual-row cases, full program-manager lifecycle suite and72 CLI
cases. Final three ESP images compiled (`/tmp/manual-rows-verified-*-build.log`).
These are scoped regressions; no new full-suite/native/hardware claim.


## Authenticated radio Flow stream (15 December 2026)

Connected HAL events to the existing Comm Flow dispatcher: bounded COBS RX,
canonical mutual handshake before ownership, MAC/replay verification before
keepalive/dedup/forwarding, one controller with local USB priority. WIFI/BLE
channel values are appended; physical USB/CAN values remain unchanged. Production
Wi-Fi uses the actual TCP backend; BLE dispatch here is a SIM model, with the
ESP backend still explicitly unsupported. Radio remains default-off.

Unsigned canonical radio queue/cache entries are signed only after selection;
per-channel pins preserve partial packets. Logical Hello resets Flow state
without resetting crypto counters and inserts a delimiter after a dropped wire
prefix. Physical replacement wipes old bytes/keys. Gateway firmware staging,
CAN forwarding/resealing/receipts and power-quota master checks include radios.
Board-list/black-box paging reserves signing overhead; maximum permitted512-byte
Samples fit the558-byte unsigned budget without lowering application capacities.

Factory reset and committed OTA quarantine radio traffic and notifications,
retain only the final reply path, wait for the HAL TX ring and a drain grace,
then close/reboot. hal_radio_tx_pending is generation-fenced and non-consuming;
physical network acknowledgement is still a hardware/integration gate.

13 new actual Flow/HAL stream tests pass. SIM15/15 and UBSan15/15 scoped groups
pass (/tmp/radio-wire-verified-*-tests.log), plus final lifecycle6/6 on both
(/tmp/radio-wire-lifecycle-*-tests.log). Native Flow/radio queue tests2/2 pass;
this is not a new whole-native result. Final ESP images: board0x1265e0,
bench0x60770, demo0x1251d0. Client TCP adapter, production NimBLE GATT, full
radio-to-CAN application/OTA checks, combined maximal RAM, other mandatory
audits and physical gates remain open. Ticket count remains102/106.

Build-audit correction: late manual_rows tests in the previous checkpoint lacked
an explicit flow_channel.h include. It is now fixed. This checkpoint rebuilt
with stop-on-error pipelines and executed all12 manual-row cases from current
source; earlier green CTest logs alone did not prove those late additions.
No physical board, flash, eFuse write, commit or push was performed.


## Authenticated TCP Client/CLI (15 December 2026)

Connected `Client.connect_tcp` to the typed mutual handshake and RadioAuth:
expected gateway UID and explicit128-bit code required; fresh OS host nonce,
no plaintext fallback, canonical board proof/acceptance, MAC verification
before callbacks. Existing request APIs route over this same Client. Retries
keep unsigned logical request/id and use fresh counters even after a Ping;
EOF clears the session and never reconnects an application automatically.
CLI uses --tcp/--tcp-port, mandatory --gateway-uid and hidden/--pairing-stdin
code; physical USB controls are refused before radio I/O. Same-session
operations such as topology-status/manual capture require a persistent Client.

A new actual loopback fixture runs the production socket pump and all five
firmware rounds, provisioned through actual USB Flow controls. Nine cases
passed on SIM and UBSan:512-byte capture,797-byte multichunk loader, cached
reply/new counter, reconnect, wait for USB expiry, wrong UID/code, CLI stdin
credential, EOF, real factory Runtime/Hi-Z+revocation/error barrier and local
OTA final signed ACK followed by simulated trial-slot selection. This is a
software model image, not physical ESP firmware execution or flash proof.
Client Python/C codec suite86 cases passes; targeted SIM/UBSan groups7/7,
native client/queue groups3/3. No new full-suite/native-CAN/ASan claim.

Production ESP code is unchanged by this host/SIM integration. The3 ESP builds
are rechecked; no flash/eFuse/physical radio tests performed. Production NimBLE,
full radio-to-CAN applications/OTA, maximal combined RAM, other listed audits
and physical gates remain open. Whole-ticket count remains102/106.


## CAN common-clock protocol core (15 December 2026)

Implemented the bounded, separately mapped clock core described in
`middleware/can_bridge/CLOCK.md`: previous actual-TX/previous local-RX pairing,
master ordering/timeout, checked16-bit time reconstruction, explicit epoch
creation and non-reused completion tickets.14 core tests pass on SIM and UBSan;
scoped CAN regression4/4 and all3 ESP builds pass. A400-message two-clock
transcript covers unequal boots and counter wraps.

This is not operational TimeSync: subject7168, HAL interrupt timestamps/actual
TX completion, deadline/bus-off lifetime handling, Flow master authority and
preserving a running network epoch across master reboot still need integration.
No bridge behavior changes in this checkpoint; count remains102/106. All other
mandatory audits and final physical-board gates remain open. No flash, eFuse
write, commit or push.


## Actual CAN completion HAL (15 December 2026)

Replaced the legacy TWAI receive task path with the ESP-IDF callback driver.
RX is stamped in the ISR; tracked TX reports matching actual completion/failure.
A copied internal descriptor pool preserves16 waiting plus one in-flight frame.
Only the core0 worker submits; the SDK queue stays empty across standard bus-off
recovery. Original bridge deadlines now reach the HAL and expire waiting frames.
See `middleware/can_bridge/CAN_DRIVER.md` for precise guarantees and limits.

Ten tests execute the actual ESP CAN source against an SDK boundary; five test
the SIM HAL completion model. SIM/UBSan and network regressions pass; all3 ESP
builds are checked and the target memory tool charges the actual1224-byte fixed
internal descriptor pool. No physical timing, cache-off, native concurrency or
whole-suite certification. No capacity reduction, flash/eFuse write/commit/push.

TimeSync7168 is still not wired to this API, master epoch inheritance is open,
and safe cancellation/stale-command prevention for an already active hardware
frame still needs implementation. Other mandatory audits and physical gates
remain open. Whole-ticket count stays102/106.

Completion-driver verification update: the full cooperative SIM suite passes
104/104 in127.21s. Final driver/SIM API group2/2 (15 Unity cases) passes on SIM
and UBSan. Target board/bench/demo images are0x15a880/0x64d20/0x159490. This is
not a native/ASan, hardware, maximum workload diversity or full-goal certificate.


## Expired hardware-pending CAN request abort (15 December 2026)

The core0 CAN worker now requests one controller abort when it observes an
expired active descriptor. It retains SDK ownership until the TX callback or
standard recovery and preserves a cancellation flag across recovery. Aborted
requests cannot generate successful timestamps even if controller TCS causes
the SDK to report success. No reset bypass, new allocation/task, capacity cut
or buffer movement. Target descriptor pool remains1224bytes.

Four added production-source SDK-boundary cases pass (14 driver cases total),
with clock/core/driver group3/3 on SIM and UBSan and all3 ESP builds passing.
The preceding complete cooperative SIM suite104/104 belongs to the prior
completion-driver checkpoint; this later change is ESP-only plus SDK tests.
Images0x15a8e0/0x64d80/0x1594f0. See CAN_DRIVER.md for primary TRM/SDK evidence.

This closes the missing pending-controller abort mechanism, not the physical
or end-to-end D36 audit: an already transmitted frame cannot be recalled and
actual worker/cache/interrupt delays are unmeasured. TimeSync7168 binding,
running-network epoch inheritance and all other mandatory audits remain open.
Count102/106; physical tests remain deferred. No flash/eFuse/commit/push.


## Operational CAN clock binding (15 December 2026)

Production subject7168 now uses physical Flow authority, actual TX completion
and original RX timestamps; common Value/Event times are translated without
changing HAL/local timeout clocks. New service203 ClockWitness allows a rebooted
gateway to inherit a surviving observed peer clock. Standard510 remains metadata
only. Pending samples retain their origin and bounded deadlines avoid16-bit
ambiguity; old queued packets cannot enter a rebound source lifetime.

Full cooperative SIM106/106 passes (143.03s); scoped UBSan9/9 passes (15.21s),
including17 binding cases and a real three-board process reboot/holdover model.
ESP board/bench/demo pass:0x15ca00/0x64d80/0x15b5f0. Combined2MiB model peak
2088834 leaves8318B,126 beyond unchanged8192 reserve. Clock state184B PSRAM;
256x4B TX sessions save512 static bytes without reducing capacity.

This does not close the clock audit: independently initialized/unseen isolated
components lack epoch identity/merge fencing. Physical timing, D34/D36 delivery,
native/ASan, maximum graph diversity plus all histories/RF and other mandatory
audits remain open. See CLOCK.md and MEMORY.md for exact boundaries. Whole-ticket
count102/106 remains;106 tests are not106 completed tickets. No hardware run,
flash/eFuse/commit/push.


## Isolated gateway clock reconciliation (15 December 2026)

Mapped receivers now reject a backward phase replacement larger than100ms while
retaining holdover. Physical authorities continue ClockWitness discovery after
mapping and can advance to a validated greater common-time snapshot. A large
forward change cancels old completion correlation, purges encoded Canard items
and fences local old HAL/RX lifetimes for1.1s without retiming pending origins.
No wire format, capacity or local timeout clock changes. Clock state192B PSRAM.

The reproduced7.3001s rewind now passes its actual three-process acceptance
case; a second case joins two independently initialized USB authorities. Current
full SIM108/108 (136.21s), scoped UBSan11/11 (30.06s),17 core/20 binding cases
and3 ESP builds pass:0x15cc00/0x64d80/0x15b830. Combined peak2088842 leaves8310B,
118 above unchanged8192 reserve. First full run's eight TCP failures came from
denied local sockets; the complete authorized rerun is the evidence above.

Per-source domain compatibility before/during merge and future RX timestamp
bounds remain open:16-bit times alone can alias phases65536ms apart. The local
fence does not prove that broader invariant. Other mandatory audits and all
physical gates remain open. Whole-ticket count102/106, no flash/eFuse/commit/push.


## Received-time bounds and recorder metadata (15 December 2026)

CAN ingress now rejects an origin more than100ms beyond original RX; processing
delay cannot make it valid. Bounded uncertainty retains its origin and becomes
STALE, including Events. Four added binding cases first failed, then passed.
Per-source mixed-domain16-bit aliasing remains a separate required audit.

Recorder now uses the existing64-bit observation cursor and full32-bit program
epoch. It no longer rejects new observations after a2^31 gap or admits low16
epoch aliases. The cut remains fixed so out-of-order new callbacks are retained.
Five added recorder cases cover these boundaries, exact start cut and automatic
duration stop across low32 timestamp wrap. No12B record,24B Event,512KiB trace,
wire or capacity change. RecorderState remains192B static target control.

Current full SIM108/108 (149.09s), scoped UBSan13/13 (28.64s), existing native
recorder_threads1/1 (0.34s), three ESP builds pass:0x15cbf0/0x64d80/0x15b820.
Clock cases17core+24binding; recorder13cases. Large callback serials/generations
are injected at the actual production callback boundary, not billions of real
Bus publications. Download ordinal wrap still needs explicit coverage. Target
model peak2088842,8310B remaining and8192 reserve unchanged. See CLOCK.md,
middleware/meter/RECORDER.md and platform/radio_core/MEMORY.md for exact limits.
Whole-ticket count102/106 remains; other audits/physical tests remain open.
No flash/eFuse/commit/push.


## Per-source clock-domain leases (15 December 2026)

Added subject2000 ClockDomain1.0 (8B common56+stable, priority1,1Hz,100ms TX
lifetime), preserving TimeSync/Value/Event/ClockWitness formats. Incoming data
requires a <3s matching full-time source lease; missing/unstable/mismatched proof
cannot replace valid cache. New proof invalidates old Bus/Canard RX lifetimes;
compact lease stamps cannot revive after65536ms. Boot DATA and phase/address
changes use3.2s quarantine; probe-active data pauses and cumulative>100ms phase
corrections cannot bypass the fence. No new task, buffer/capacity/reserve cut.

Full SIM108/108139.82s, UBSan14/1427.70s, native can_threads1/116.65s and3ESP
builds pass (0x15d540/0x64d80/0x15c110). Core17+binding33 cases. Native fixture
now actually supplies standard clock pairs and full-time proofs, warms3.4s then
retains original10s counters/rate assertions, silence and clock recovery.
Initial full run exposed one old positive topology fixture lacking proof; its
peer encoder now announces matching time after identity confirmation.

Target ClockCore72/ClockNetwork176/CanSource16/ReceiverState9728B; model peak
2088954 leaves8198B, SIX beyond unchanged8192 reserve. Existing192 app topics,
256 TX sessions and17 internal descriptors preserved. Legacy senders lacking
proof are unproved; update all participants. CAN is not authenticated.

The concrete65.536s fresh-alias defect is covered, not every mixed-data/
asymmetric-partition process case. Physical precision/deadlines/ACK, native
intermittents/ASan, maximum graph diversity plus all workload, recorder download
ordinal and all other mandatory audits remain open. Wholecount102/106; hardware
at end only. No flash/eFuse/commit/push. See CLOCK.md and MEMORY.md.


## Maximum type diversity with active CAN and radio (15 December 2026)

The full65,535-byte graph with301 distinct type states now also runs after
actual192 CAN receive sessions, command/tunnel/reply/management histories and
paired WiFi/BLE are active. The original standalone8/4/0KiB budget sweep remains.
Both long-prefix and long-extended-ID-run layouts pass; an incompatible join
still fails. Scratch returns to the persistent baseline and all192 receivers
deliver new values after pressure; both radios remain listening.

The new combined test first reproduced SYS_OUT_OF_MEMORY. Call-free verification
now frees its two structural traversal maps before allocating type state. CALL
is detected only at validated instruction starts; graphs containing CALL retain
the maps for exact return summaries. Malformed targets, full-state joins, nested
work limits and the20M work budget remain checked. CAN subscription metadata
unites request-only replay and message-only port callbacks; generic monitors
remain independent, and dispatch reads the union only for its actual kind.

Raw SIM persistent2028351B,301-state combined peak2082545B, structural maximum
peak2083042B out of2097152B: at least14110B free, with8192B reserve unchanged.
This remains a conservative host allocation model, not SDK heap/stack evidence.
The fixed16KiB Canard arena,192 application subscriptions,256 TX sessions,
17 driver descriptors and all data buffers retain their capacity.

Full SIM108/108 passes140.78s; focused UBSan5/5 passes1.51s, including entry,
entry_health, program_verify, can_bridge and can_clock_core. Physical acceptance
and the other listed audits remain open. Ticket count stays102/106.
Three ESP32 builds pass: board0x15d5c0, bench0x64d80, demo0x15c190. Target
CanSubscription is64B (was72B); all other audited control type sizes unchanged.
No flash/eFuse/commit/push or physical tests performed.


## Simultaneous CAN identity contention (15 December 2026)

Reproduced two real firmware processes remaining on the same auto address after
10s when their equal heartbeats coalesced. Adding only CRC-based startup/probe
jitter was insufficient: two different64-bit UIDs with identical complete CRC32
remained locked. The final implementation uses a full-UID-seeded Xorshift64*
sequence and varies every heartbeat as well as probes. First heartbeat1..100ms;
subsequent scheduled intervals901..1000ms. Three queued probe attempts wait
501..600ms apart; their actual TX lifetime remains500ms. No crypto entropy or
RF activation, new task, buffer or PSRAM allocation;8B added internal control.

The temporary source address is rechecked after backoff; full queue delays
without spending a queued attempt. Pre-attempt, expired-window and wrong-TID
responses cannot change identity. Actual UID comparison, Comm-only durable
settings and retry,3s absence,100ms D36 and clock quarantine remain unchanged.

Five whole-process scenarios pass: two/three simultaneous peers, first probe
lost, identical full CRC32, and initially coalesced first heartbeats. Tested
peers have distinct nodes within3s; after10s each real USB Client reads the
matching roster and durable setting. Reboot preserves identities. Unit tests
check bounded varying intervals, three unanswered attempts without changing
settings, stale pre-attempt replies, and an address occupied during backoff.

Full SIM109/109141.83s, focused UBSan6/64.56s, native can_threads1/116.76s,
ESP32 board0x15d750/bench0x64d80/demo0x15c320 all pass. Target control type
sizes unchanged; BSS+8B. Combined301-state/max-structural PSRAM peak remains
2083042/2097152B,14110B free, same8192 reserve. See IDENTITY.md.

The1ms-slot process model coalesces equal bytes and drops different equal-ID
bytes after SIM capture completion; it does not model physical ACK, automatic
error retransmission, bus-off or worst-case convergence for all UIDs. Physical
simultaneous boot/loss acceptance remains at the end. Other audits and full
native/ASan acceptance remain open. Ticket count102/106; no flash/eFuse/commit/push.


## Generator failed-stop deadline (15 December 2026)

A stop returning HAL_BUSY/HAL_IO indefinitely could retain an active output
while Runtime continued sending healthy heartbeats. No caller imposed a bound
on all paths (including a failed square start and ordinary stop/cancel), so
the generic context watchdog could not detect this cleanup failure.

Failed shutdown now retains ownership and retries for at most500ms from its
first request, using the existing64-bit sampling timestamp while stopping.
Repeated cancellations/stops cannot extend it. At the first Runtime poll at
or beyond that boundary, an unconfirmed stop calls the real health supervisor
with HAL_TIMEOUT/PART_RUNTIME once. If restart returns, a sticky local flag
blocks new generation and result consumption; unsafe ownership is not released.
Recovery before the boundary completes normally. ADC HAL_BUSY/error still
requests zero immediately, without500ms of unmonitored generation. Existing
5ms settle,10ms load checks/current limits and admission capacities remain.

Unit cases cover repeated stop, permanent DC busy, failed square start/cleanup,
recovery at499999us and clock32 wrap. A real entry-health integration runs all
five contexts with a configured output/PWM and a selected-pin SIM HAL stop
fault: no restart at499ms, then HAL_TIMEOUT/PART_RUNTIME, actual inhibition,
input pin modes, unconfirmed isolation and refused restart of the generator.
The SIM fault is locked and reset at power-on/restart; no health/generator
state is poked. The unit stub alone is not claimed as shutdown evidence.

Full SIM109/109153.16s; UBSan6/62.80s (generator/entry_health/health_supervisor/
scheduler/program_manager/entry); native entry_watchdog_threads1/13.54s pass.
ESP32 board0x15d7f0/bench0x64d80/demo0x15c3e0 pass. Target BSS and audited
control sizes unchanged; no new PSRAM allocation/task/buffer. Combined model
peak2083042/2097152B and8192 reserve unchanged. See generator/SHUTDOWN.md.

This bounds observed Runtime cleanup in the model, not physical end-to-end
shutdown/restart latency. Whole-native/ASan acceptance, other audits and all
physical checks remain open. Ticket count102/106; no flash/eFuse/commit/push.


## Factory row ADC gain consumers (15 December 2026)

Setting0x0063 was persisted/validated but unused by row readings. Shared row_adc
now snapshots the actual f32 gain0.9..1.1 from the settings cache, applies it
once after platform mV conversion, and propagates invalid snapshot errors.
Scalar IO, meter means/cache/publications, generator shared-load/readback, row
power/ground verification and analog capture trigger/payload now use it. A
capture snapshots gain at begin; mid-acquisition factory changes affect only
the next capture. Requested GEN output and digital samples remain unchanged.

Consumer range policies remain:3100mV for meter/generator/capture, existing
uint16 representation/supply checks for IO/row verification. No clipping or
capacity cut. Initial overbroad shared3100 limit broke existing3.3V power tests;
the final helper preserves each original policy, with those assertions intact.
The physical3.1V/3.3V usable-range question remains open.

Actual settings/default/corruption/factory-reset tests, calibrated scalar IO and
VM/Bus measurement/reference paths pass. A real USB capture verifies calibrated
trigger/payload, snapshot stability across a factory write and new gain in the
next acquisition. Full SIM110/110 (140.62s), UBSan8/8 (2.88s) and native capture_threads
1/1 (0.61s) pass; not whole-native acceptance. ESP32 board0x15ddc0/bench0x64d80/
demo0x15c9b0 pass. IDF static cycle needed fourth scan for the new leaf; local
component multiplicity4 resolves it. Target BSS+8B for capture gain/padding;
other audited control sizes and modeled PSRAM2083042 peak/reserve8192 unchanged.

See row_adc/CALIBRATION.md. GPIO restoration is identified but NOT implemented:
SDK adc_oneshot_config_channel calls gpio_config_as_analog, disabling digital
input/pulls; platform configuration cache never restores them. ADC2/DMA, GPIO
lifecycle, physical accuracy/range/throughput and other audits remain open.
Ticket count102/106; hardware at end, no flash/eFuse/commit/push.


## ADC GPIO restoration and row pin leases (15 December 2026)

Fixed the SDK ADC configuration lifecycle: each one-shot configures its channel
for analog, then restores the latest HAL input request before committing a
value. Cached channel bits are removed. A per-row atomic word coordinates ADC,
GPIO accesses, PWM, RMT, MCPWM and digital sampler ownership; active outputs/
peripherals are never silently repurposed for ADC. Mode changes cancel a lease
with a sticky bit, including ABA, without a wrapping generation counter.

INPUT admission records the latest mode and attempts an immediate direction
cut without waiting across another owner's SDK call. Late cleanup does not
restore old output/pulls. GPIO restoration errors latch a pin fault; new reads,
outputs and hardware claims fail until successful input reconfiguration. DMA
keeps its row until stop/deinit confirmation; actual uniform/finite workers
preserve GPIO cleanup errors in completions. Partial PWM/capture setup and
failed peripheral cleanup retain claims; failed admissions roll them back.

Twenty-one tests compile actual GPIO/ADC/sampler/PWM/MCPWM ESP sources against
modeled SDK effects/interleavings. Full SIM111/111 (153.74s), UBSan9/9 (3.54s),
native capture_threads1/1 (0.65s) and three ESP builds pass: board0x15e660,
bench0x65650, demo0x15d280. These are scoped native/boundary checks. RMT/LCD_CAM
bindings are target-compiled, not executed as physical hardware in this fixture.

GPIO metadata64B internal, net BSS+56B after removing8B channel cache. Other
audited control sizes unchanged. No task, PSRAM/data buffer, rate or capacity
cut; full model peak2083042/2097152B and8192 reserve unchanged. See ADC_GPIO.md.
Electrical pulls/levels, MCU SMP/IRQ/cache timing, DMA/ADC2/WiFi, maximum rate,
physical range/accuracy and broken-driver stop behavior remain board gates.
Pre-existing passive cleanup BUSY loops are not claimed as finitely bounded.
Other audits/full native/ASan acceptance remain open. Ticket count102/106;
no flash/eFuse/commit/push or physical tests performed.

## CAN source-proof expiry and directed-loss audit, 2026-12-15

The new actual3-process proof-only delivery fault reproduced a cached GOOD
Value/active LED surviving expired clock proof. Expiry now retires the normal
source lifetime at the next CAN round: cached values become UNREACHABLE, old
Bus scopes and listener history are fenced, and newer proofs/rebinds win by
generation. No callback under receiver lock and no persistent allocation.
CanSource16B and ReceiverState9728B unchanged in the actual target ELF.

New process scenarios cover source-proof-only loss, reverse-only loss (which
also invalidates full-topology proof), and bidirectional partition, retaining
the live third clock witness and recovering the application without reboot.
Two focused unit cases cover cache/scope retirement and recovery before expiry
maintenance. The heartbeat-only exact3s case preserves its original assertions
and renews the independent clock lease without publishing new samples.
See middleware/can_bridge/CLOCK.md for evidence and remaining scope.

Mixed Value/Event independent-authority combinations, broader native/ASan and
all physical acceptance remain open. Ticket count102/106 remains unchanged.

Verification: three new process scenarios plus clock unit group4/4 (33.19s);
UBSan can_bridge/clock_network/topology_discovery3/3 (0.32s:32/35/22 cases);
native can_threads1/1 (16.62s), scoped concurrency evidence only. Full SIM run
completed113/114 (184.69s), failing solely the old heartbeat fixture that let
its independent clock proof expire. After the fixture renewal above, the rebuilt
can_bridge group passes1/1 (0.29s), with all32 original cases/assertions retained.
Production source was unchanged between that full run and targeted rerun. This
is combined regression evidence, not a claimed single-run114/114 green result.
All three ESP builds pass: board0x15e770, bench0x65650, demo0x15d360. Audit
work/firmware-can-expiry-memory-audit.json hashes the actual board ELF/config;
all audited sizes and static section sizes match the preceding GPIO baseline.
No physical tests, flash/eFuse writes, commit or push.

## Independent clock domains with real mixed data programs, 2026-12-15

Added two actual3-process scenarios: independent physical USB authorities,
initially partitioned A vs B/C, real topology/load/start, then Value/Event and
identity/topology traffic delivered while clock reconciliation alone is cut.
The two domains remain >100ms apart; real data frames arrive but no GOOD value
or event delivery is accepted. On reconnect the greater epoch is retained,
new GOOD Value commits require matching/fresh clock, and all three converge.
A fresh sensor change drives the actual LED and a separate event-consuming
protothread after recovery. C is a clock witness, not a second data consumer.
Only test fixtures/programs/docs changed; production memory/behavior unchanged.
See middleware/can_bridge/CLOCK.md for precise scope and remaining combinations.
Whole-ticket checkpoint102/106 remains; physical tests remain last.

Final verification: full cooperative SIM116/116 (187.44s), single terminal
exit0 run /tmp/independent-mixed-full-tests.log. New independent Value/mixed
Value+Event cases also pass UBSan2/2 (30.94s), with153 actual cross-domain
Value frames and153 Event frames in the mixed case rejected as unusable, and
59 subsequent GOOD Value observations checked against matching/fresh clocks.
Evidence captured in work/firmware-independent-data-process-evidence.json.
Production sources/allocation unchanged; prior three ESP binaries/builds and
memory audit remain the production evidence, not newly rerun hardware tests.
No physical tests, flash/eFuse writes, commit or push.

## Mixed events across source isolation and lifetime changes, 2026-12-15

Extended three actual3-process directed-loss cases to real scalar Event and
Value consumers, added isolated source firmware reboot with persisted program
resume and surviving epoch retention, and added five two-frame byte-Event wire
cases (including positive control). Original Value-only regressions remain.
Old fragments/old original RX cannot cross proof expiry, revocation or a
mismatching full domain into the new receive lifetime; a fresh transfer works.
The real event consumer stops advancing during loss and recovers on fresh data.

The finite clock/data software acceptance matrix is now exercised for the
listed boot/partition/convergence/lifetime contracts; details/limits are in
middleware/can_bridge/CLOCK.md. No production code, target binary or allocation
changed. Physical CAN timing/cache/IRQ, broader native/ASan, BLE multiboard and
other radio/physical acceptance gates remain open. Checkpoint102/106 remains.

Verification: original Value cases + three mixed-loss cases +40-case unit group
pass SIM7/7 (74.78s) and UBSan7/7 (68.77s). Added source-reboot case passes SIM1/1
(13.20s); final UBSan source-reboot+40-case unit rerun2/2 (11.79s). These are
scoped results, not a claimed full120-group run. Prior full116/116 remains
regression evidence for unchanged production. Logs /tmp/mixed-partial-final-*
and /tmp/mixed-reboot-tests2.log, /tmp/mixed-reboot-final-ubsan-tests.log.
No physical tests, flash/eFuse writes, commit or push.

## BLE client through actual CAN application and OTA, 2026-12-15

Added ble_can_application and five ble_can_firmware_{normal,cut,corrupt,hang,
disconnect} cases using production Client.connect_ble/BleTransport, actual
USB-only BLE start/PAIR followed by unplug, mutual proofs/session keys/MAC,
actual radio HAL bytes, gateway/remote Flow, discovery/routes/topology, loaders,
VM/GPIO and update writer/boot proof across three independent firmware processes.
The same application positive/negative security controls and OTA containment
assertions as TCP are retained. The Bluetooth disconnect cuts the BLE HAL peer.

Only Bleak OS GATT and simulated physical BLE are boundaries; pipe access is
serialized for the PC event-loop thread, not claimed as native MCU concurrency.
MTU247/244-byte writes/notifications carry unchanged production protocol bytes.
No alternate dispatcher, injected key/owner/route/proof/result. No production
firmware behavior, binary or allocation change. See test/radio_stream/RADIO_CAN.md.
Whole-ticket checkpoint102/106 remains; physical BLE/SMP/RF, heap/CPU/ADC2,
mandatory native/ASan and final physical gates remain open.

Final verification: full cooperative SIM126/126 (394.82s), terminal0, including
all original USB/TCP cases and new BLE application/OTA cases. Logs
/tmp/ble-can-final-full-{build,tests}.log; preserved LastTest in
work/firmware-ble-can-final-full-lasttest.log. New BLE six-case UBSan6/6
(126.51s), /tmp/ble-can-ubsan-tests.log and
work/firmware-ble-can-ubsan-lasttest.log. Initial scoped SIM application1/1
35.40s plus OTA5/5111.54s also passed. All changes are test/documentation only;
production source comparison against the prior immutable baseline is exact.
Prior ESP builds/memory audit still correspond to unchanged production; no new
physical or SDK runtime evidence is claimed. Whole-ticket count102/106 remains.

## Working ASan runtime, native fixtures and byte-addressable pulses, 2026-12-15

A fresh minimal Xcode AppleClang17 probe reproduced a pre-main ASan runtime
self-deadlock with an actual live stack sample. Installed CLT AppleClang21 plus
its explicit MacOSX26.5 SDK runs safely and detects a deliberate heap overflow;
no machine/toolchain default change or sanitizer suppression. Reproducible
commands and the upstream issue link are in tools/SANITIZERS.md.

Full ASan/UBSan found a real pulse middleware alignment defect: unaligned VM
buffers crossed a word-pointer interface before memcpy. IO pulse send/receive
now accept byte-addressable void pointers; the interpreter no longer promises
word alignment. HAL still receives the identical aligned count*4 staging.
PulseJob32B/16jobs512B and all other audited target sizes stay unchanged; no
buffer/capacity/rate/format/cancellation/deadline reduction. New unit cases cover
TX/RX offsets1/2/3 with guards, snapshot semantics and no RX write until terminal
completion; the existing actual unaligned VM pulse program stays unchanged.

Additional test corrections retain the original behavior assertions: bounded
604-byte CAN wire reassembly before copying a602-byte payload; fresh health
initialization after a partial simulated reboot; native quota gateway boundary;
native meter settings initialization; independent native reader TimeSync/Domain
proofs and matching wire time; CLI sequence/snapshot tests admit only legitimate
local-gateway keepalive PINGs while preserving all application/page checks.

The new native i2c_shutdown_threads observes actual simulated INA226 loss while
row2 is powered and VPORT enabled, requires PWR_READING_FAILED/inhibit/VPORT cut,
then resets immediately without a cleanup-complete wait. It exercises fault
shutdown, not just successful steady state. Historical intermittent episodes
without a captured cause are not automatically explained by these fixes.
Physical ESP memory/CPU/ADC2/RF/stack/cache/IRQ/ACK/power-loss/rollback gates remain
open and scheduled last. Whole-ticket count102/106 remains; no flash/eFuse,
commit or push.

Final verification: full cooperative ASan+UBSan126/126 (553.60s), normal native
26/26 (97.66s), ASan+UBSan native26/26 (98.77s), plus changed ordinary SIM
regressions5/5 (5.33s). All final process handles terminated0. Native groups
include the added I2C-fault reset; every traced context/engine join completed.
These are all registered *_threads cases, not a claim that every generic
cooperative unit is meaningful under wall-clock native HAL, or that every race
or historical failure has been explained. No checks were suppressed; ASan
runtime options were unset and UBSan halted on first error. LSan/TSan/physical
coverage is not claimed. Logs /tmp/asan-clt21-final-full-tests.log,
/tmp/causality-final26-native-tests.log, /tmp/asan-native-clt21-final26-tests.log.
Three ESP builds pass with unchanged image sizes15e770/65650/15d360; target
PulseJob32B/16jobs512B and other audited control sizes unchanged. No flash/eFuse,
commit or push. Host evidence and exact limits are in tools/SANITIZERS.md.


## Active-capture I2C and Safety scheduling audit — 2026-12-15

Eight native CAN cases use actual firmware contexts, a real wire peer and the
existing capture program: missing/delayed INA226 during analog/digital capture,
immediate reset after the public Safety fault (four cases), terminal CAN abort
before reset (two cases), and a controlled Safety-context gap (two cases).
The last pair pauses only Safety until its current snapshot is at least5ms old;
an actual HAL I2C read still returns the expected sensor bytes while paused.
After resume, the public PWR_READING_FAILED fault inhibits the row, removes
VPORT, and produces actual CAN MEAS_ROW_NOT_READY (0x0401), without samples.
Every case verifies all contexts are gone after real reset. Firmware3ms snapshot
freshness,50ms watchdog and existing native clock ratio remain unchanged.

This establishes a causal stale-snapshot route matching the historical error
signature, including an old run with only996us maximum HAL-engine sleep. It
does not identify the exact scheduling gap in every historical run, prove an
old teardown timeout's cause, or certify physical ESP scheduling. No speculative
shutdown-order patch or relaxed firmware deadline was introduced.

Final native verification:34/34 normal (199.75s) and34/34 ASan+UBSan
(201.31s), including all eight added capture-fault cases. No sanitizer errors.
Production source is unchanged from the prior sanitizer checkpoint; its three
ESP builds and target memory audit remain applicable, with no new hardware
claim. This finite audit adds causal evidence; ticket count remains102/106.


## Finite106-ticket acceptance reconciliation — 2026-12-15

Captured all106 authoritative original specifications and acceptance tables,
with source hashes/lines, in tools/acceptance_audit.json. The inventory explicitly
marks individual reviews still pending and never converts pointers or the102/106
sequence checkpoint into physical acceptance. Focused source/call-path reviews
cover FND-03 and RAD-01..04; see tools/ACCEPTANCE_AUDIT.md for evidence and limits.

Corrected FND-03: the old native CI fixed list selected23 of34 current groups,
omitting eight capture-fault cases plus firmware_boot,remote,i2c_shutdown. CI
now builds the entire native tree and selects *_threads$ with no-tests=error.
Local full build succeeds; actual workflow YAML parses and lists all34. Existing
normal34/34 and ASan/UB34/34 results cover unchanged executables. No hosted CI
execution/artifact upload is claimed, and no push was performed.

Updated four current radio references that still described the actual production
Flow/pairing/BLE entropy path as unimplemented. No production C/protocol change;
previous cooperative/native/ESP build and memory evidence remains applicable.
Count102/106, physical gates remain open at the end. Remaining individual
requirements/common acceptance criteria still require finite reconciliation.


## Foundation/HAL entry and bench ownership audit — 2026-12-15

The actual untagged backbone_sim executable printed diagnostics_init/contexts_start
HAL_IO yet returned0: main never established the modeled reset state, leaving
health memory totals zero. It now resets before common entry, checks the contexts
required by the actual mode, joins/clears at exit and returns failure on an
incomplete startup. The empty model intentionally has no expanders and enters
Recovery (Safety/Comm/System only); no healthy hardware or five-context normal
startup is fabricated. New sim_entry/sim_entry_threads exercise that real main.

Actual bench HAL-04 stream leaked its PSRAM buffer after every capture. A test
against the old source reproduced the missing free. It now reuses one completion
queue, retains the buffer through actual completion, frees after success/start
refusal/terminal failure, validates length before reading and prints no successful
mean on errors. HAL-06 onewire_reset could iterate an uninitialized completion
when send admission failed; it now returns before reading error results and
rejects lengths beyond64. No physical/rate/capacity/deadline change.
Six actual-command HAL-boundary cases cover allocation/queue errors, three repeated
10000sample acquisitions, admission/terminal failures and exact/oversized RX.

Final targeted verification:7/7 SIM (0.43s),7/7 ASan+UBSan (1.93s), new native
entry1/1 (0.31s), ASan/UB native entry1/1 (0.38s). Native entry traces join the
three Recovery contexts and engine. This is scoped verification, not a new full
128/128 cooperative or35/35 native run. Prior full suites cover unchanged core;
current native CI selector automatically includes the35th entry case.
SDK board/bench/demo build terminal0:15e770/656a0/15d360 bytes. Only bench grows;
ordinary production board/demo sizes unchanged. No hardware run/flash/eFuse.

Other finite checks:6 app/12 HAL directories,18 middleware (includes the shared
factory gain row_adc service); actual module CMake graph has no app/middleware
strongly connected group, excluding intentional HAL/platform implementation
bindings. All BSP definitions are const tables. Actual include checker rejects
isolated middleware esp_log/HAL driver headers with file:line and permits the
platform fixture; current tree passes. Untagged real executable prints0.0.0.
Tagged runtime not fabricated. Generator/headers/BSP/SIM error cases passed in
those7 targeted groups. Original17-module scaffold and current18-module layout
are distinguished; Vault structure now names row_adc and its four consumers.

Remaining finite findings for subsequent work, not silently closed: bench timer
allocates a new never-stopped timer/queue on each command; USB echo helper still
requires a temporary entry-code edit; CAN bench setup/count concurrency and
other original HAL functions/physical gates need individual review. All remaining
inventory entries stay explicit. Checkpoint102/106; hardware remains at the end.


## Reusable bench timer and explicit USB diagnostic —2026-12-15

HAL-03 bench_timer now retains one queue/timer across commands, drains at most64
stale ticks and validates duration without overflow. Queue/start failures can be
retried without allocating another queue; queue errors propagate rather than
spinning. The actual ESP timer source deletes its fresh inactive handle when
periodic start fails. SDK-boundary tests compile that real source and assert
create-failure ownership, failed-start deletion and actual timer completion.
They also reproduced a full-u32 queue timeout collapsing to one tick. Conversion
now uses a64-bit product/round-up; UINT32_MAX us correctly becomes4294968 ticks
at1kHz. Short timeout/zero semantics, hardware tick rate and deadlines unchanged.

HAL-08 has a separate usb_echo preset/image, with outputs inhibited, UART console,
no Flow/radio, and no temporary source edit. Actual USB HAL feeds a256-byte bounded
accumulator/16event queue; accepted prefixes are never repeated, zero progress
has a2s pending deadline, errors/disconnect/overflow retire the run. The PC helper
checks10KiB with <=256bytes in flight, exact partial I/O, a whole-run deadline and
no reconnect/replay after ambiguous writes. The actual ESP USB source uses an
atomic receiver pointer and uninstalls the driver if task creation fails.
It remains a single-owner startup API; no concurrent-start/multi-owner claim.

Four bench-timer cases, six actual echo-source HAL-boundary cases, three actual
USB-source SDK-boundary cases, four actual platform-service cases and four Python
client cases pass in five registered groups:5/5 ordinary (0.38s),5/5 ASan+UBSan
(0.56s). The timeout regression first failed with expected4294968 vs actual1.
Primary and secondary USB-console profiles are each rejected by preprocessing
the actual diagnostic with its real SDK compile command; UART-only succeeds.
Default profile/markers checked in binaries. These are models/builds, not cable,
RTOS scheduling, transfer throughput or physical reconnect certification.

SDK builds board/bench/demo/usb_echo pass; sizes15e7b0/65760/15d3b0/36cc0.
The diagnostic marker exists only in usb_echo; bench-ready is absent from board.
CI now also compiles the explicit diagnostic after board. Hosted CI not executed
or published. Instructions: tools/USB_ECHO.md; default app behavior remains Flow.
No physical tests, flash, eFuse writes or trial confirmation were performed.
Checkpoint102/106 remains; other original HAL/CAN/common gates still open.


## CAN bench receiver and confirmed bounded sends —2026-12-15

The bench previously shared an unsynchronized received counter, ignored task
creation failure, skipped initialization retry once its queue existed, waited
forever on TX queue-full, and treated admission as transmission success.
It now starts receiver initialization in a background core0 task before bench
ready, uses atomic readiness/error/count publication, preserves the one queue
on task-creation failure and reports receiver errors without blocking console
initialization. A driver/receiver failure remains visible until reset.

can_send uses the existing tracked deadline/result HAL API. It validates count,
confirms every terminal result and returns failures. Admission/result waits are
bounded200ms per frame and5s per command; these are diagnostic limits only,
not changed firmware deadlines/capacities. Private token1 remains owned across
an unresolved timeout, and cannot be reused until its old result is consumed.
The receiver counts frames before a first can_count query; startup can report
HAL_BUSY until ready. CAN state is range-checked before indexing its label.

Eight actual-bench-source HAL/RTOS-boundary cases pass in two groups:2/2 normal
(0.39s),2/2 ASan+UBSan (0.41s). They inspect printed1000-frame count, every one
of1000 counter payloads/terminal results, failure/retry/readiness, full-queue and
whole-command bounds, unresolved-token retention, bus/state errors and sticky
receiver failure. They do not execute a physical cable, real controller ACKs,
console parser or real scheduling; no hardware acceptance is inferred.

SDK builds board/bench/demo/usb_echo pass; sizes15e7b0/65a80/15d3b0/36cc0.
Instructions and exact boundaries: tools/BENCH_CAN.md. Prior independent actual
CAN HAL SDK tests cover descriptor/ACK/abort semantics separately; that source
was unchanged. No capacities were reduced, no deadline increased, no flash,
eFuse write, commit or push. Checkpoint102/106 remains; other original HAL and
common acceptance criteria, then all physical gates, remain to reconcile.


## Bus bench bounded waits and retained TX/RX ownership —2026-12-15

The actual target BusRequest retains both pointers; there is no cancel/quiescence
HAL API. Bench I2C formerly used stack RX/register data and waited forever;
bus_return_time unconditionally returned success even on terminal failure.
The bench now uses two persistent32-byte RX/register descriptors, correlated
operation IDs and one4-entry queue. A1s diagnostic wait returns while preserving
pending ownership; subsequent commands drain late notices or return busy until
both jobs retire. Unknown notices/queue errors never release another owner.
NACK/admission/terminal errors propagate; success requires exact read length.
Strict arguments reject truncation/overflow instead of silently narrowing them.
The existing32-byte diagnostic capacity and all actual HAL capacities remain.

The timing probe now submits two actual32-byte reads before waiting, prints cold
and queued-admission time separately and consumes both results. A refused second
admission still retains the first. Host timing is not the physical <50us gate;
physical wire activity at the second admission is not asserted by the probe.
HAL bus pointer-lifetime requirements are now explicit in its header; no API
shape, SDK backend code or firmware timeout/rate was changed this checkpoint.

Eight boundary cases pass: normal1/1 (0.38s), ASan+UBSan1/1 (0.36s). Actual native
SIM/engine integration also passes1/1 (1.91s), ASan/UB1/1 (1.83s): model ID22/60,
real NACK, two reads and real delayed RX/notice beyond timeout, then safe reuse.
No injected completion/clock shortcut. Native SIM TX consumption can precede the
ESP worker's read; the boundary test verifies the stricter late TX lifetime.
These are scoped tests, not fresh full suites or physical I2C/SPI/UART proof.
Native CI now discovers36 *_threads cases automatically, including this one.

Four SDK builds pass: board15e7b0,bench65cf0,demo15d3b0,usb_echo36cc0. UART/SPI
pin ambiguity is real: the Vault lists SPI on GPIO43/44 but no expansion UART;
BSP still marks its UART43/44 assignment provisional. An asynchronous question
requested actual pins/schema while independent work continues. Do not silently
certify that wiring. Target bus initialization also leaves its queue published
if task creation fails; that backend lifecycle is a subsequent concrete audit
item, not fixed or certified by these bench tests. Instructions: BENCH_BUS.md.
Checkpoint102/106 remains; no flash/eFuse/commit/push/physical test performed.


## Target bus worker publication and UART terminal lengths —2026-12-15

The original actual ESP source reproduced a request accepted without a worker
after task creation failed (expected second creation, actual one). Startup now
uses per-bus atomic reservation, persistent private BusWorker{bus,queue} and
publishes the queue only after successful task creation. Queue allocation failure
releases the reservation; failed task creation deletes its unpublished queue
before release. The successful reservation remains held so a stale NULL reader
cannot create another worker after publication. An immediately preempting child
uses its already-valid private queue, not an unpublished global or stack object.
Other first callers return busy; SDK allocation/task creation holds no lock.

UART now deletes only its freshly installed driver after config/pin setup fails.
Install failure never deletes an unacquired driver. All early failures report
zero received bytes; short/negative writes are errors without replay; negative
or oversized read counts are errors, short valid reads retain actual length with
timeout. This fixes previous false success and requested-length metadata on
failure. No pin change or physical UART acceptance is inferred.

Seven actual-source SDK-boundary cases pass: normal1/1 (0.36s), ASan+UBSan1/1
(0.35s). Cases include creation failure/retry, reentrant init/immediate preemption,
all four slots and completion backpressure, actual worker I2C statuses, SPI
padding/DMA/transfer errors with cleanup, UART setup/partial/error results and
invalid inputs. Four SDK builds pass:15e860/65da0/15d460/36cc0. This is modeled
SDK execution plus real compilation, not a new full suite or RTOS/hardware proof.

Actual target ELF: BusRequest28B unchanged, requests16B unchanged; private
workers32B and reservation4B add36B internal static state. Existing four-slot
queues, task4096B/priority4/core0 and data/rate/timeout limits unchanged. No
PSRAM capacity reduction or runtime heap/stack/physical margin claim. Details:
tools/BUS_HAL.md. UART pin/schema question remains pending; independent work
continues. Checkpoint102/106 remains; no flash/eFuse/commit/push/physical test.


## I2C logical capacity and bounded handle reuse —2026-12-15

The actual target cache's sixteen permanent addresses contradicted the32-entry
registry and HAL7-bit address domain: a seventeenth address returnedHAL_BUSY.
The original target source reproduced it. The16-entry cache is now reused by
its sole synchronous worker: remove an idle victim only after prior I/O/notice,
preserve it on SDK refusal, clear it only after successful removal, and publish
a replacement only after successful creation. A failed replacement leaves a
reusable empty slot. Internal/user caches remain independent; no extra live
SDK handles, new queue/task or reduced registry/data/rate/timeout capacity.

The SIM had a separate eight-device model cap, also reproduced. Its bounded
external-device table now covers128 model addresses per bus; I2C address/range
and empty-transfer rejection match the target. This host hardware model is not
MCU memory or a larger firmware registry. Tests route all128 unique I2C model
addresses; real native bench/SIM/engine integration reads32 distinct user models
and retains delayed-RX retirement checks. No injected completion/time shortcut.

The actual SDK-source model now has10 distinct cases plus a cold-process cache
run. New cases cover32 addresses twice, exact routing/reopen, unchanged16handle
peak, failed removal retaining a valid hit, failed create leaving a reusable
slot,32NACK probes and address boundaries. Existing startup/SPI/UART checks stay.
Full cooperative SIM138/138 (423.96s), full ASan+UBSan138/138 (568.69s) pass.
The native32-device integration passes1/1 (1.92s), ASan/UB1/1 (1.86s), not a new
full native36-case execution. Models/builds do not certify physical chips/RF/I/O.

Four SDK builds pass:15e890/65dc0/15d490/36cc0. Actual target ELF keeps cache256B,
I2cDevice8B, BusRequest28B and previous worker state unchanged; cursor2B added.
No runtime heap/stack/fragmentation or physical margin is inferred. Details:
tools/I2C_CACHE.md. UART pins/schema question remains pending; no arbitrary pin
change. Checkpoint102/106 remains; no flash/eFuse/commit/push/physical test.


## SPI/UART simulator parity — 2026-12-15

Corrected UART address handling/single configured peer, SPI CS0 selection,
asynchronous invalid-CS completion, absent-SPI modeled idle-high bytes and
absent-UART receive timeout/TX-only success. Only I2C returns address NACKs.
Two pre-fix platform tests reproduced failures; platform_sim/io_access now2/2
normal0.62s and ASan/UBSan0.65s. Native bench integration includes actual-engine
SPI/UART status, length, correlation and borrowed-buffer guard assertions.

Fresh full native runs launched concurrently:34/36 normal199.64s and33/36
ASan/UB194.70s. CAN tunnel / capture positive baseline suffered Safety sensor
freshness faults; these failures remain in saved logs. All three affected cases
then ran serially:3/3 normal74.38s, followed by3/3 ASan/UB74.74s. No code,
firmware limit, test assertion, clock divisor or timeout changed between runs.
This supports host-load sensitivity; it does not prove a specific scheduler
cause or make the original full runs green. There was no sanitizer diagnostic.

Target code/images unchanged: no SDK rebuild needed for SIM-only semantics.
No physical SPI/UART presence/wiring, target scheduling or timing certified.
Configured peer remains a register abstraction; setup/removal are quiescent
controls. UART physical pin mapping still pending. Checkpoint stays102/106;
full per-ticket/common acceptance and final board tests remain unproven.


## PWM/capture and IRQ diagnostics — 2026-12-16

Strict complete input validation prevents row/duty/reference narrowing and
capture-duration multiplication overflow. Capture retains its1024-edge buffer
and two-notice queue; diagnostic wait is requested window plus1s. Timeout or
queue/unrelated-notice errors keep ownership until the correlated terminal;
new admission is refused while pending. Valid completion length/status checked.
IRQ setup/errors detach notifications on exit,64-item draining bounds each
round, lost-statistics errors propagate. Interrupt registration is not disabled
by notification detachment (no unregister API). LED body/target HAL unchanged;
its completion/backpressure/startup audit remains open.

Actual archived previous handlers reproduce two failures: invalid-row acceptance
and masked lost-statistics error. Nine new command-body/HAL-boundary cases pass,
plus previous6benchHAL/4timer cases:3/3 groups,19cases normal0.37s and ASan/UB0.42s.
No full cooperative or native suite rerun claimed for bench-only edits.
SDK 5.5.4 builds all4 pass: board0x15e890,bench0x66050,demo0x15d490,usb_echo0x36cc0.
Bench marker is present only in bench; hashes saved in image evidence. Actual
bench ELF: existing Edge buffer8192B, queuepointer4B; pending1B and serial2B
added. No new task/queue/buffer count or target HAL capacity changed. These
object sizes do not prove net padding/heap/stack/physical memory margin.
Physical PWM/capture/reference/IRQ timing and LED gates remain at the end;
UART mapping still pending. Checkpoint102/106 remains an implementation marker,
not per-ticket physical acceptance. Details:tools/BENCH_DIAGNOSTICS.md.


## LED driver and diagnostics — 2026-12-16

Reproduced old target loss of terminal notice/full queue followed by new
admission. Atomic snapshot admission and one persistent3072B priority2/core0
worker now own RMT setup, two transactions, checked drain/cleanup and notice
retry. Partial reset refusal never replays data or emits a refusal plus late
unsolicited completion.50ms recovery guard is checked after bounded SDK waits;
cleanup failures retain handles/job until safe retirement, not false completion.
The existing16-pixel/10MHz/GRB waveform,300us reset and four SDK slots remain.
Bench LED arguments and frame multiplication are checked. Correlated pending
operations survive diagnostic timeout; old notices cannot release new commands.
The rainbow model verifies50updates/1s and500/10s; CPU-load errors propagate.

Seven actual ESP-source/SDK-boundary cases +7benchLED +9diagnostics +10LED-manager
cases pass:4/4 groups,33cases normal0.37s and ASan/UB0.49s. These are models,
not physical waveform/RTOS/SMP proof. No full simulator/native rerun claim.
All4SDK builds pass:15eb10/664d0/15d720/36cc0. Actual target driver state sums88B
before padding; new worker stack3072B plus TCB/runtime SDK heap must be included
in final physical memory/stack checks. No target heap margin is inferred.
Details:tools/LED_DRIVER.md; exact images and symbol evidence saved. Physical
flicker/<5% CPU/electrical/heap gates remain; checkpoint102/106 remains historical
implementation sequence. No flash/eFuse/commit/push/physical test performed.


## Storage diagnostic ranges — 2026-12-16

Strict KV/partition/offset input,64-bit rounded erase ranges and a preflight
read prevent invalid requests erasing a valid prefix. Cross-sector text erases
all touched sectors. This remains a destructive, non-atomic diagnostic, not
preservation of neighboring bytes within an erased sector. Retained pointer,
size and250-byte prefix bounds are checked; invalid lengths and HAL errors
propagate.64-byte reads reject excess instead of clamping. Generic0x70 remains
HAL_NOT_SUPPORTED; no new allowed-key policy or secret-store access is added.

Archived previous handlers reproduce key narrowing and missing cross-sector
erase.9new HAL-boundary cases +2actual handler/SIM-storage integration cases
pass, including exact42/abc/ciao output after sim_restart and invalid-tail
preservation. Plus10firmware-boot/8settings cases:4/4 groups29cases normal0.68s
and ASan/UB0.78s. Initial new fixture expected wrong secret-key error code;
actual target and SIM both specify HAL_NOT_SUPPORTED; fixture corrected without
production change or weaker assertion. Initial fixture counter name conflicted
with libc gets; renamed before testing. No old binary after failed build tested.
All4SDK builds pass:15eb10/66600/15d720/36cc0, exact image hashes saved. Only
bench source changed; target/SIM storage HAL, partitions, bootloader policy and
4096B retained region unchanged. Physical power-cycle/watchdog/ESP rollback
remain final gates. Details:tools/STORAGE_DIAGNOSTICS.md. No full suite claim.


## SDK/SIM boot verification policy — 2026-12-16

Local SDK 5.5.4 OTA source and all4rollback-enabled configs confirm every selected
other OTA image is NEW. Target already follows this; SIM trial=0 incorrectly
skipped verification. SIM now verifies every image switch. Header documents
zero is not confirmation; writer fixture explicitly selects/restarts/confirms
its valid initial slot instead of using that shortcut. Original rollback-slot
protection assertions remain. Two new boot cases reproduce failure with old SIM
and pass corrected; existing ten boot cases still pass against the old baseline.

Nine scoped groups80cases pass normal1.96s/ASanUB3.61s. Native boot now checks
zero-hint pending state before its original independent timer/rollback and
concurrent startup proof:1/1 normal0.68s and1/1 ASanUB0.68s. Run serially after
compilation, no synthetic timing/notice injection. All4SDK builds pass at same
sizes15eb10/66600/15d720/36cc0. Target bodies/configs/capacities unchanged.
Model does not prove same-slot reselection, complete SDK metadata journal, valid
ESP-image boot, physical power-loss/rollback/heap behavior. No full suite claim.
Details:tools/BOOT_POLICY.md. No flash/eFuse/commit/push/physical test performed.


## Diagnostic console complete-line dispatch — 2026-12-16

Actual SDK USB VFS can return available prefixes or EWOULDBLOCK. Bench now
accumulates until CR/LF, retaining partial input across stdio gaps and yielding
one RTOS tick on EOF/error.127-byte payload and8-word bounds unchanged; overlong
or NUL lines are discarded through delimiter with one parameter error, excess
words reject instead of truncating. No incomplete prefix can dispatch a handler.
Actual hello/table/help/error paths preserved; no new task/heap buffer/protocol.

Same actual table/main fixture reproduces3old failures (partial prefix, overlong
prefix, dropped excess words).10new console cases +9diagnostics+7LED+9storage:
4/4 groups35cases pass normal0.86s and ASanUB1.36s. Character I/O/idle/HAL handlers
modeled; actual hello/lookup/table/help/dispatch executed. Initial test CMake used
a relative helper path; configuration failed before build/tests, corrected to
absolute list-relative path. No stale binary run. All4SDK builds pass at sizes
15eb10/66630/15d720/36cc0; bench-ready marker only in bench, USB console config
verified. Physical USB/stdin buffering/latency/idle CPU/stack remain final gates.
No full suite rerun claim. Details:tools/BENCH_CONSOLE.md. No flash/eFuse writes.


## Compiled ESP artifact through actual Flow/SIM — 2026-12-16

Added explicit host firmware_image_artifact runner and independent Python hash/
evidence wrapper. Actual SDK build/board/backbone.bin1436432B passes esptool4.14.0 read-only
image_info checksum/internal hash. Actual Flow/Comm/Runtime/writer/SIM path
transfers2806chunks (last272B),2809requests; stored readback SHA matches Python
683013c83ca006bb3bc038f359e2f329a0829d186e5bac8f8663f58e02989be5. Three cases
cover full transfer/readback/deferred simulated trial, wrong hardware manifest
without erase, disconnect halfway preserving original boot. No per-chunk reply
array, whole-image MCU allocation or injected HAL response. Version label empty;
actual ESP binary not executed.3/3 artifact cases normal+ASanUB pass; existing
38USB/boot/writer cases3/3groups normal0.34s/ASanUB0.54s. Initial audit compile
missed decisions.h hardware macro, fixed before running; no stale binary run.

CI board job now runs read-only esptool plus host artifact audit after its image
build, publishes JSON separately and preserves original firmware artifact path.
Workflow parses; local equivalent commands pass, not hostedCI execution proof.
No host-only CTest depends on an unavailable SDK image. No production/target
source, SDK config, partition, task, buffer capacity or binary changed here.
Physical firmware boot/new-version/flash/power-loss and this artifact's remote
CAN distribution not proved. Details:tools/FIRMWARE_IMAGE_AUDIT.md; JSON binds
input/runner hash and explicitly denies physical execution proof. Goal active.

The artifact wrapper's --validate-image now explicitly requires valid checksum
AND appended hash from SDK image_info (informational exit alone is insufficient).
A bit-corrupted copy was rejected before the Flow runner; original image stayed
unchanged. Normal/ASan reports both include performed=true SDK validation. CI
uses this strict option; no physical operation or production code change.


## Row-level LOG/BUS acceptance audit — 2026-12-16

Six authoritative ticket sources rechecked against current Vault hashes. Added
explicit software_acceptance_review mappings for19original LOG01/BUS01..05 rows,
actual test assertions and immutable reviewed-source hashes. Full/common/physical
completion flags unchanged. Source review confirms sizes/constants, leaf logger,
callbacks outside lock, IRQ-before-protothreads and intended100ms quality cadence.
Obsolete CAN/Flow-not-implemented comment corrected; runtime behavior unchanged.

32cooperative cases in2groups pass normal0.41s/ASanUB0.45s. New quota/filter tests
cover48subscribers/256pairs/full allocation refusal+unchanged existing delivery,
NaN filter/unknown topic refusal retaining valid filter. New actual POSIX native
integration passes normal1/1 and ASanUB1/1: reentrant publication from system
action,4x250 log producers=1000 unique time-ordered records,2event producers=200
commits,last8FIFO/publications193..200,dropped192. NativeCIregex nowselects37
cases; no full37-run claim. Discovery overwrote normal temporary log, so one
normalcase rerun verbose to preserve output. No assertion/deadline relaxation.
No new production capacity/task/buffer or SDK body change. Target100us callback,
IRQ cadence/PSRAM/cache/stack/worst-load/common criteria remain unproven by these
row checks. Details:tools/ACCEPTANCE_LOG_BUS.md. Goal active, not complete.


## VM/Scheduler row review — 16 December 2026

VM-00..07 and SCH-01..04:37 original rows individually mapped;36 software rows
pass, VM-07 physical PC/board10s comparison remains pending. Fresh7/7 normal
(1.94s) and ASan/UBSan(2.41s),53 C cases+6 assembler+2 twin integrations.
Four added C checks use exact10counter/topic400/50ms/pt2trap examples. Original
cases preserved, no production body/SDK change. Source snapshots retained in
acceptance_audit.json; prior LOG/BUS snapshots not refreshed. Common/physical
criteria remain open. Details:tools/ACCEPTANCE_VM_SCHEDULER.md. Goal active.


## Program acceptance review — 16 December 2026

PRG-01..05:15 original rows mapped,13 software pass;70KB rejection contradicts
the same ticket128KB total and remains unresolved. Direct observation of every
old/new swap boundary is not supplied here, despite reviewed detach/load/start
ordering.49 C cases/2groups pass normal2.10s and ASanUB2.73s; actual native
program_threads1/1 normal5.76s and sanitized5.83s, sequential runs. New verified
inactive-slot test proves old counter continues. Delete checks all16HiZ and
entire262144B erased; corrupt boot checks Idle/PRG_INTEGRITY log. No production
behavior/capacity change, new SDK build or physical evidence. Details:
tools/ACCEPTANCE_PROGRAMS.md. Original backlog preserved. Goal active.


## Direct swap-boundary observation — 16 December 2026

PRG-03/3 now has direct cooperative observations: old1 frozen while isolation
BUSY, no ack; pre-start binding sees exactlynew2 zeroed contexts, stopped/HiZ,
and delegates the real topology action. New10/100 sentinels then run alone and
commit slot1 after trial.50 C cases/2groups pass normal1.82s/ASanUB2.91s. Original
row tests rerun before deliberate PRG snapshots update; other18 review snapshots
unchanged.14/15PRG software rows pass;70KBvs128KB contradiction stays open.
Prior statement that direct observation is missing is superseded by this block.
No productionbody/SDK/hardware change. Details:tools/ACCEPTANCE_PROGRAMS.md.


## Communication acceptance rows — 16 December 2026

COM-01..06:12 original rows individually mapped, all software-pass.41Ccases in
2groups normal0.30s/ASanUB0.43s; nativeflow_threads1/1 normal0.30s/sanitized0.37s
delivers400 concurrent unique replies with5B HAL writes. New pressure test
observes actualreplyfirst/exactly1oldest eviction/63survivors without resetting.
Reconnectwithoutresubscribe proves old subscriptions removed. Duplicate12
replies encodebyte-identically. Codec now covers all56 currentbodytags10..65:
original159variants plus30extensionvariants (topology4armsx5actions,radio6actions,
handshake4stages). These encodefixtures do not certify authenticated requests.
No productionbody/capacity/deadline/SDK/hardware change.29immutable ticket-review
snapshots checked. Details:tools/ACCEPTANCE_COMMUNICATION.md. Goal active.


## Exact Safety/Idle examples — 16 December 2026

New original SAF-01 example uses350mA/default300: WARNING and enabled at5ms,
TRIPPED/disabled by12ms. Existing400mA cases preserved. Idle animation now
checks all16adjacent pairs,16phases/4s, every RGB channel min0/max25 and full
4s repeat.91Ccases/4groups pass normal0.67s/ASanUB1.49s. Test-only changes,
no production threshold or SDKbody change. Broader11-ticket/27-row review is
in progress; no extra matrix review/completion flag is set by this block.
Physical meter/gate/source/current/short timing remain pending. Details:
tools/SAFETY_ACCEPTANCE_EXAMPLES.md. Goal active.


## Power/Safety/row/LED original rows — 16 December 2026

11tickets/27originalrows individually mapped:21software pass,6explicit physical
measurements pending (100mA/multimeter±2mA, A0voltage/floating, P/Noscilloscope,
VPORT3.3V, LEDmeasuredcurrent, realshort~1ms).92Ccases/4groups normal0.80s/
ASanUB0.88s; native row_threads1/1 normal0.46s/sanitized0.53s with actual host
Safety/Runtime and modeled sensor/IRQ. New disconnected-sensor case proves
PowerReadFail->Safetytrip/outputoff/history+event. FaultLED checks exact orange
25/12/0, dark, orange. No physicalrow is certified from simulation/source.
40immutable ticket review snapshots checked; wholecompletionflags unchanged.
No productionbody/deadline/capacity/SDK change. Details:
tools/ACCEPTANCE_SAFETY_ROWS.md. Goal active.


## I/O/device original rows — 16 December 2026

8tickets/19originalrows individually mapped:15softwarepass,4physicalpending
(2V±30mV,100realQwiicreads,actualDS18ROM,actualTMP102/PC interval display).
98Ccases/6groups normal3.51s/ASanUB4.37s; native registry/health2/2normal3.59s/
sanitized6.13s sequential. New realFlow/bytecode LED-on fixture configuresdeclared
row2OUTPUT, writeshigh, returnsvalue1/statusOK; command99reject, other15rows
input/HiZ. Row5actualpin_read undeclared and fourth-errorstate explicit. DEV03
algorithmat3/D35 preserved despite beyond3 diagram; literal4throwholds. FivePRG
source snapshots deliberately updated afterall originalnamedassertions rerun;
other35unchanged,48total snapshots verified. No production/deadline/capacity/
SDK/hardware change. Details:tools/ACCEPTANCE_IO_DEVICES.md. Goalactive.


## Measurement/generator original rows — 16 December 2026

5tickets/10originalrows mapped:6softwarepass,4physicalpending(1.2V±30mV,
1kHz±0.1%,reference1V±50mV,10kHz30%oscilloscope). Existingexactcases cover
10ms/1MHz/row2pre20%10000samples/trigger2000/40chunks, secondCaptureBUSY,
100Hz1s100pubs,15mAmodelbound,5MHzreject.40Ccases/4groups normal1.44s/ASanUB
1.54s; meter/sampler/capture native3/3normal1.26s/sanitized1.43s sequential.
NativeCapture30ms1kHz/trigger6 is concurrentmodel evidence,notESP1MHzbenchmark.
Existing tests already cover originalexamples: no duplicate test or production
change.53immutable ticketreview snapshots verified; prior48unchanged,whole
completionflagsfalse. Details:tools/ACCEPTANCE_SIGNALS.md. Goalactive.


## Safe exit correction and System original rows — 16 December 2026

Real SYS03 mismatch fixed: confirmed ExitSafeMode now reaches canonicalSTANDBY,
notIdle. Saved code attaches through Runtime STOPPED/no instructions untillater
explicitStart. Durable next-safe fence protects partial counter/flag writes;
failedfinalcommit rolls backSafe and actualsimrestartkeepsSafe despitecount0.
WrongHiZ/NVSfailures preserveSafe/slot/stoppedstate. Emptyconfirmation alsoholds
canonicalwaitingstate. Requestreplyisepochscoped; pendingmutatorsblocked.
16rows/9SET-SYS-HLT-LOGticketsmapped.13affectedPRG/IO/DEV/DRVsource snapshots
deliberatelyrevalidated;40othersunchanged,62reviewedtotal/wholeflagsfalse.
Fullapp144/144normal431.78s/ASan553.17s;laterhostfaultcontrol/extraassertions
coveredby87currentcases/5groupsnormal2.49s/san3.28s. Core5hashesidentical.
Fullnative37/37normal210.13s/san212.21s sequential; realdemo0xFFF0test1/1pass.
All4SDKbuildsrollbackenabled; board1437072B(+640), demo1432016B(+688), bench/echo
byteidentical. Selectedtargetsymbols: manager280->288,+16Bsafe_exit+2x1Bflags,
26Bselectedstaticdelta only,notfreeheap/stackproof. NewactualboardimageSHA
77f4a62ea63f5731ec08c1c6a849bd88ba404f436c1daf7097c22b4a50d546d6 passesstrict
esptool andFlowSIMcopy/readback2807chunks/2810requests/3casesnormal+san. NoESP
imageexecution/newversion/physicalproof. Initialthirdcommitfaulttestwaslate
(deferredsettingsnotification); correctedSIMscheduledprewritefaultandownunit
casepass. FactoryresetnowcheckedafteractualSIMrestart/firmwarerecreate; Safe
RGBbreathcheckedthroughSystemall16LEDs. Details:tools/SAFE_EXIT.md and
tools/ACCEPTANCE_SYSTEM.md. Goalactive; noflash/eFuse/commitpush.


## Debug original rows — 16 December 2026

Five tickets/eight rows reviewed: seven software passes, DBG-01 million-
instruction <1% timing measurement remains open. Added exact zero-based PT2
one-byte Step and two independent running PTs;39cases/3groups normal0.57s/
ASan0.81s and existing native integration normal1.76s/san1.80s. No production
source change, no ESP rebuild/flash.67 immutable ticket reviews; whole flags
still false. Details:tools/ACCEPTANCE_DEBUG.md.


## Original CAN/topology/remote-device/quota rows — 16 December2026

17rows/10tickets mapped to actual tests.12groups/143Ccases normal13.38s/san15.77s;
newtwo-process remoteLEDVM->service201->realBbytecode/pin and targetedReadRows
normal4.51s/san5.20s;4nativeCAN/tunnel/discovery/quota groups/profile pass.
77immutableticketreviews, previous67unchanged; all106wholeflagsfalse.
New3testfiles+testCMake only, noapplication/SDKchange. Physical2boardCAN,
GPIO/sensor/current/timing/common gates deferred. See tools/ACCEPTANCE_CAN.md.


## Firmware/radio original rows — 16 December2026

8tickets/11rows reviewed:7softwarepass,4physicalnewimage/spike gates remain.
42groups/profile and2nativegroups/profile pass. Exact BLEStatusmatchesUSB;
TCP/BLEprogramloading,3processOTAorder/cut/corrupt/hang/disconnect and
actualsecurepairing/replaychecks covered. Modelnewslot is not ESPnewimage
execution; RADIOspikephysicalmemory/CPU/ADC2measurements unperformed.
85immutableticketreviews, previous77unchanged; all106wholeflagsfalse.
Noexecutablechange/newSDKbuild/flash. See tools/ACCEPTANCE_FW_RADIO.md.


## DBG01 million-instruction follow-up —16December2026

The original disabled-debug timing gap above is now covered by explicit host
measurements:21alternating paired1millioninstruction samples/path/profile,
absolute median delta<1percent normal and ASan/UBSan. All rawsamples retained;
defaultCTest checks identicalwork/state without a noisy timing gate. Isolated
test includes unchanged productionTU solely to expose staticrun_fast baseline;
noapplication/ESPproductionchange. OnlyDBG01review deliberately updated; other
84reviews current/unchanged. This is not deployedELF or physicalESPtiming proof.
Details:tools/DEBUG_COST.md.


## Original foundation and HAL rows — 16 December 2026

Reviewed 21 tickets and 65 original rows: 30 software/stage/build passes,
33 physical rows pending and 2 hosted CI rows pending. All 106 ticket reviews
are now current; the previous 85 are unchanged. Whole completion remains false.
Historical Git revisions prove the initial scaffold and the 22-test FND-04
stage. Separate current checks verify tagged/untagged banners, exact SDK include
rejections through presets, platform SDK configuration and compilation of an
added C file without a CMake edit. The 27 component groups (172 C cases) pass
normally and with ASan/UBSan; later strengthened entry/generator checks pass
in both profiles, with all 10 Python generator cases. Added full comparison of
16 BSP rows and 80 catalogue entries. No application or ESP production change.
UART expansion pins remain unconfirmed; GPIO43/44 overlap SPI and the console.
See tools/ACCEPTANCE_FOUNDATION_HAL.md. No hardware run, flash, eFuse or push.
