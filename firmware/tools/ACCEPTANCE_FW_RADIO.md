# Firmware update and radio original acceptance — 16 December2026

Eight tickets/11 original rows:7software rows proven,4explicit physical gates.
All106 whole-ticket completion flags stay false.85immutableticket snapshots
are now reviewed; previous77unchanged. No application/ESP production source changed here. The isolated host-only
debug cost target is verified separately after these42groups.

Fresh normal and ASan/UBSan42groups cover USB/TCP/BLE firmware plans across
three complete firmware processes (normal, CANcut, corruptimage, hungstartup,
controllerdisconnect), local radio clients, secure credentials and replay.
Actual loopback TCP uses kernel sockets/shared production pump. BLE's OS GATT,
SMP/RF and hardware boundary are modeled; production client/framing/handlers
are real. Exact BLEStatus payload matches real USBStatus snapshot. Independent
native boot timer/whole concurrent startup and10000ordered radioRX/TX test
pass normal and sanitized. Source/runner/image hashes remain checked.

The current actual SDK image1437072B/SHA77f4a62ea63f5731ec08c1c6a849bd88ba404f436c1daf7097c22b4a50d546d6
has strict esptoolchecksum/appendedhash and full SIMFlow readback evidence.
The identical current runner hashes still match those reports. This proves
imagecopy/integrity/trialselection, not execution of a new version on ESP.
Host reboot reloads the same executable with modeled boot metadata. FW01new
version, FW02actual badimage rollback and FW04new versionconfirmation stay
explicitly unproven physically, even when modeled regression assertions pass.

RAD01note exists in Vault with proposal/risks/API/files and isolated compiled
probe, but measured ESPmemory/CPU/ADC2/RF results remain absent. That spike
is not closed. Its proposal authorized software development of RAD02..04 under
the user's instruction to defer board tests; no physicalmeasurement is invented.
The earlier spike note's dated TCP-only limitation is historical: current
three-process application/OTA suite now also covers modeled BLE. This still
proves neither physical BLE nor MCUresource margins. Secure radio requires a
protected HMACroot alreadyprovisioned; code never silently burns eFuses or
substitutes plaintext keys. No hardware ports/flash/eFuse/commit/push/hostedCI.

Fresh runtime evidence:
- sim: 42 groups, 158 C cases; 279.57s.
- asan: 42 groups, 158 C cases; 301.91s.

| Ticket/row | Actual assertion and limit | Result |
|---|---|---|
| FW-01/1 | Actual Flow transfer/slot readback and modeled reboot selects trial1 only after signed/result drain delay. Strict actual1437072BESP image audit proves full copy/hash/selection, explicitly no new image execution. | physical gate pending |
| FW-01/2 | Wrong hardware returns FW_HARDWARE_MISMATCH; >1536KiB returns FW_INVALID_IMAGE; inactive marker unchanged/noerase/noactiveupdate. Actual ESPartifact harness independently checks mismatch/noerase. | software pass |
| FW-01/3 | Actual modeled USB loss aborts transfer/releases isolation barrier and leaves old boot metadata; new session transfer can succeed. Actual ESPartifact harness disconnects halfway through realbin transfer and preserves old selectedboot. | software pass |
| FW-02/1 | Modeled exact30s guard cannot be extended; restart selects prior slot/failedflag, actual Flow reports FW_BOOT_FAILEDonce. Three-process hangcases independently verify rollback/no laterboard/masterupdate. Same host executable restarts; not a new ESP image stalled at firmware_start. | physical gate pending |
| FW-03/1 | Three actual firmware processes exchange USB/CAN bytes: remote200,then300,thenmaster100 despite inputplan[200,100,300]; each remote requires exact image SHAproof after modeled healthy reboot. All3slots confirmed in model; unequal reset clocks/2MiBrawlimit. | software pass |
| FW-04/1 | Exact3x500msfile.Read failures at sameoffset return FW_TRANSFER_INTERRUPTED with slot0/nontrial unchanged. Full three-process cablecut case reports0x0e03 and leaves current image/nextboard/master intact. | software pass |
| FW-04/2 | Model filechunks/fullSHA/saveproof/trialselection/actualsim_restart; confirmation request refused before bootconfirm and returns exact36Bhashproof after it. Fullprocesscomplete cases also prove modelconfirmation, not physicalnewimage execution. | physical gate pending |
| RAD-01/1 | Vault spike_hal_radio.md contains concrete HAL signatures, ADC2/WiFi risks, bounded queues/generations, ownership/security/fileproposal and isolated probe. Note explicitly says ESPmemory/CPU/ADC2/RF measurements NOTperformed; spike hardware remains open. | physical gate pending |
| RAD-02/1 | Actual PythonClient over kernel loopbackTCP through shared socketpump/fullfirmware loader accepts797B/twochunkpackage; reconnect usesfreshkeys. Radio/CANapplication separately topologyloads/starts actual programs on gateway/remote and readsrunningStatus. No WiFiRFclaim. | software pass |
| RAD-03/1 | Actual USBStatushandler snapshot compared byte-for-byte deterministicprotobuf to authenticated BLEStatus through productionClient/BleTransport and mocked OS GATTboundary/fullfirmware HAL. SameStatuspayload; no physical SMP/GATT/RFclaim. | software pass |
| RAD-04/1 | Exact recorded signedPing acceptedonce; replay at2.9s and badMAC never refreshkeepalive, original3s deadline disconnects. IndependentPython goldenframe replay COM_INTEGRITY; newcounter/samerequest usescachedreply without repeatedhandler; actualUSBpair/securestorage SDKpolicy tests pass. | software pass |


## DBG01 million-instruction follow-up —16December2026

The original disabled-debug timing gap above is now covered by explicit host
measurements:21alternating paired1millioninstruction samples/path/profile,
absolute median delta<1percent normal and ASan/UBSan. All rawsamples retained;
defaultCTest checks identicalwork/state without a noisy timing gate. Isolated
test includes unchanged productionTU solely to expose staticrun_fast baseline;
noapplication/ESPproductionchange. OnlyDBG01review deliberately updated; other
84reviews current/unchanged. This is not deployedELF or physicalESPtiming proof.
Details:tools/DEBUG_COST.md.
