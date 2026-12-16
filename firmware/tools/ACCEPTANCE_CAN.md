# CAN/topology/remote-device/quota original row review — 16 December2026

Ten original tickets,17rows, all pass within modeled software scope. All106
whole-ticket completion flags remain false.77ticket review snapshots nowcurrent;
previous67unchanged. No application/ESP production change in this block.

Fresh12groups/143Ccases pass normal13.38s/sanitized15.77s, including collision
and temperature/LED multi-process scenarios. New DEV-04 integration sends actual
A VM command through CAN into actual B LED bytecode/row pin, then removing B
produces DEV_UNREACHABLE0x0602 in A without reset. Actual targeted ReadRows also
returns B's rows through the USB/CAN tunnel. New integration passes normal4.51s
and sanitized5.20s. Current native CAN/tunnel/discovery/quota4groups/profile
pass separately (see retained can-acceptance-native logs for timings).

Physical sensor conversion/thermal response, CAN arbitration/ACK/bus-off,
GPIO/current/electrical isolation and ESP timing remain unproven. CAN05 virtual
register->LEDmax26.7ms is not real TMP102 thermal->LED latency. Loss integration
advances3.1s, with separate heartbeat unit case proving exact3s expiry.
Quota is an announced sum, not distributed atomic simultaneous reservation;
measured/hardware/user current protections still apply. New tests do not
replace the final two-board bench. No hardware ports/flash/eFuse/commit/push.
Current SDK image is unchanged from Safe exit, board SHA77f4a62... .

| Ticket/row | Actual assertion |
|---|---|
| CAN-01/1 | Five actual multi-process boot cases including2/3new boards with CRC-address collisions, same fullCRC and same initial slot, dropped first probe: unique saved IDs, all peer rosters at modeled10s, actual whole firmware reboot reuses saved node IDs. |
| CAN-01/2 | After modeled3s assignment and7s more, each actual Flow Boards inventory equals all member UIDs/nodes. SIM CAN slots coalesce/drop; no real arbitration, ACK or physical10s proof. |
| CAN-02/1 | Actual bus local topic publishes with no CAN frame on its subject; only explicit PUBLISHED mapping forwards, RECEIVED mapping has no echo. |
| CAN-02/2 | 1000actual publications at modeled1ms spacing produce exactly100 Value transfers/frames over1s, priority3, correct integer values/quality/origin timestamp. |
| CAN-03/1 | Independent expected peer Value31 arrives via actual CAN reassembly and internal_bus_read returns31/GOOD, timestamp100000us; subscriber delivery and no echo verified. |
| CAN-03/2 | Heartbeat age2999999us remains reachable; exact3000000us marks retained31 UNREACHABLE, one reader wake, no new watch action; new data alone cannot restore source, confirmed presence/clock+fresh sample can. |
| TOP-01/1 | Actual Boards request yields3rows(local+twoconfirmedremote), exact UID/sourceindex, firmware2.3/ISA/API/topology fields. |
| TOP-01/2 | Modeled silence1s emitsSILENT, total3s LOST exact8byte canonical event with remoteUID; confirmed return becomesPRESENT. |
| TOP-02/1 | A/B role fixture gives A PUBLISHED/channel44/realdriverowner; B receives same topology as RECEIVED/OWNER_CAN and rejects unknown source authority. Separate actual TMP102-A/LED-B network scenario validates original device fixture end to end. |
| TOP-02/2 | Actual sim_restart/recreate firmware preserves topology257, reestablishes PUBLISHED role and correct localclass5binding. Storage commit-last/failure/corruption cases independently pass. |
| TOP-03/1 | ExpectedUID0x444444 absent: exact TopologyDiff missing_total1/UID/version257 and registry device12DEVICE_UNREACHABLE; no duplicate notification. |
| DEV-04/1 | Actual A VM sends device_command13/on over service201; independent B firmware dispatches real LED bytecode driver, row2 pinHIGH, LEDstate1, allVPORT gates0. A own pin remains HiZ; no handler stubs. |
| DEV-04/2 | Remove B from modeled network while A continues requests; actual A VM publishes DEV_UNREACHABLE0x0602 within500ms, no watchdog/restart. Separate unit verifies original100msdeadline, retries, source lifecycle fencing. |
| CAN-04/1 | Actual PC client sends ReadRows(targetUIDB) via A USB/Flow/Cyphal200 and receives16Brows; row2OUTPUT/error0 while A own corresponding pin remains HiZ. Peer endpoint USB remains disconnected/no response leakage. |
| PWR-02/1 | Actual independent CAN PowerQuota800mA/1000mAtotal:500mA request PWR_QUOTA_DENIED;200mA reservation and100mA release produce correct own wire announcements. Normative purequota case also tests exactsum/1mAover/release. |
| CAN-05/1 | Two complete firmware processes, actual Flow topology/upload/start, TMP102driverA and LEDdriverB;5register changes: publication->LED600us, modeled register->LED<=26700us (<50ms). Physical conversion/thermal/MCU timing not validated. |
| CAN-05/2 | Remove A CAN source and advance modeled3.1s: B temperature/sourcequalityUNREACHABLE, actual LEDpinOFF/LEDtopic0/GOOD, B continues with localLEDdeviceREADY/gates0. Exact3s presence expiry separately unit-tested; physical loss reaction pending. |
