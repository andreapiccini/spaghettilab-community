# Storage diagnostic range checks

HAL-10 bench commands validate complete unsigned input before narrowing KV keys,
values, partition IDs and offsets. Keys remain16-bit and values32-bit little
endian. Generic radio-secret key0x70 protection remains the HAL's responsibility
(HAL_NOT_SUPPORTED); commands do not redirect, truncate or bypass it. Partition
IDs are the existing six public partitions, not the private radio-secret store.

`part_write P OFF TEXT` is destructive. It erases every4096-byte sector touched
by the nonempty text, including neighboring bytes within those sectors. It does
not preserve the remainder of an erased sector or offer a transaction. The end
and rounded sector span are computed in64-bit arithmetic and checked before
narrowing. A one-byte HAL read at the end of the entire erase span preflights
its partition/range before any erase. Public partitions are contiguous ranges;
the actual partition table is sector aligned. No mapping is acquired/remapped,
so this check does not invalidate another mapping. Read/erase/write errors stop
the command without retry. A write failure after erase can still lose old data;
no power-loss atomicity is claimed. Empty or overflowing requests do not erase.

`part_read` has the existing64-byte maximum, now rejecting excess rather than
silently clamping the request. Text is still printed as a C string (binary zero
can terminate display). `kv_get` retains its existing first-four-byte numeric
view and reports stored length, but rejects impossible HAL lengths beyond its
64-byte buffer. Boot-info errors propagate and extra arguments are rejected.

Retained diagnostics retain the existing one-byte length prefix and250-byte text
maximum. They validate returned pointer/size before access and ensure payload
fits before writing; oversize input is rejected rather than silently truncated.
A corrupt stored length is HAL_IO, not a successful empty display. This is a
raw diagnostic view of the retained zone, not a change to the4096-byte target
RTC region, crash-record format or power-loss durability. The console has a
128-byte input line, so its normal text tokens were already below these limits.

Nine cases compile actual handlers with modeled NOR/retained HAL boundaries:
invalid input without side effects; exact KV bytes/errors; cross-sector text;
out-of-range preflight preserving a valid prefix; read/erase/write failures;
normal ciao/read limit; retained short/invalid views and guards;250-byte maximum
and corrupt prefix; boot-info/argument errors. Archived old handlers reproduce
both a truncated16-bit key and a cross-sector write needing a second erase.

Two additional cases link actual handlers to the actual SIM storage backend:
preprogrammed zero bits across sectors, exact ciao bytes with no third-sector
erase, retained/KV/text survival of sim_restart, exact console output
`42 (4 bytes)`, `abc`, `ciao`, rejected invalid tail writes preserving old bytes,
and actual SIM rejection of generic key0x70. No HAL result injection is used in
these integration cases. A SIM restart is not a physical power cycle.

Along with10 existing firmware-boot and8 settings cases,4/4 groups29cases pass
normal0.68s and ASan/UBSan0.78s. All four SDK builds pass:
board0x15eb10, bench0x66600, demo0x15d720, usb_echo0x36cc0. Bench marker remains
exclusive to bench. Only bench handlers and tests changed: no partition table,
bootloader policy, target/SIM storage HAL, capacity, new task or retained buffer.
Physical NVS power-cycle, watchdog-retained data and real ESP-image rollback
remain final board gates. No full simulator/native suite rerun is claimed here.
