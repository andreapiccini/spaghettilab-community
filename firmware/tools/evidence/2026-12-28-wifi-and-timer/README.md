# Wi-Fi recovery and fresh timer reference

No firmware change selected. Wi-Fi authentication succeeds with the earlier
user-provided credential for the exact2.4GHz SSID; credentials excluded.
Priority23 failed with the latest credential and was reverted. NormalR13,
priority3, connects with the successful credential. Fresh60s normal reference:
41,657 waits, mean6.996831µs, max32µs,376>10µs,zeroearly. Both radiosREADY,
arithmetic peer active, no ADC or actual radio data stream. Aggregate CPU is
busy across both cores under this fixture, not idle or per-core capacity.
This screening does not requalify all functions or meet strict max<10µs.

See architecture/WIFI_RECONNECT_2026-12-28.md and
architecture/TIMER_OVER10_DIAGNOSIS_PLAN.md for causal limits and next probe.

OTA receipt result.json files are readable projections: only repetitive ACK/PONG events are condensed. Each original is preserved losslessly as result.full.json.gz, with SHA256/byte size in archival_projection. Decompress and verify before treating a projection as the original raw capture. SDK confirmation, failures, image identity, startup/status/rows and non-routine events are retained.
