# Long I²C messages

A **Write** step accepts up to 2048 actual bytes, including the expansion of
variable references. It needs no transfer mode. The runtime sends a single
`i2c_msg`, with STOP only at the end; the FIFO is fed by the ESP32 controller. Two
steps remain two separate transactions. No address or prefix is added to the data.

Requires firmware 0.3.7 or later with opcode set 5 / wire profiles 3. Existing wire
1 and 2 profiles remain supported. Combined write-read keeps the 32-byte TX / 8-byte
RX limit for now; this change applies to the Write step.

The compiler keeps constant bytes in the profile and uses MESSAGE_LOAD, any
MESSAGE_PATCH from variables, and I2C_MESSAGE_WRITE. The usual eight temporaries
stay at 32 bytes. Identical templates are reused; the total distinct data of a
profile is limited to 3072 bytes, with a maximum CBOR size of 4096 bytes. These
limits are checked before execution and never cause truncation.

Memory is allocated on demand:

- A 2048-byte workspace, only while a plan with long messages runs; it is guarded
  by a lock with a bounded wait and released even after I²C errors.
- The CBOR of each installed profile, at its actual size, with a total quota of
  16384 bytes and allocator error checks. Template references point to the copy
  owned by the catalog, never to the temporary installation package.
- A temporary area for loading a profile, as large as the profile itself; released
  on completion, on an owner error or after 60 seconds of inactivity.

The communication protocol keeps its packet limit: the SDK client uploads large
profiles in 400-byte chunks using the optional offset, total and token fields of
VALIDATE/INSTALL_DEVICE_PROFILE. The Core checks owner, operation type, order and
size, and only validates or installs after all data has arrived. Chunking applies
to profile upload, not to the I²C transfer.

The message timeout has a minimum computed at 100 kHz with a margin and honours a
larger explicit timeout. It never retries writes automatically, which could
duplicate effects on the device. Reading and installing old profiles needs no
migration.
