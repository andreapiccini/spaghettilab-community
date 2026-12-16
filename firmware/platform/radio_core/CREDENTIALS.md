# Radio credential boundary (RAD-04)

The production getter/setter store a single32-byte pairing PSK at logical
key0x0070 (`sbb/k0070`) in `radio_sec`, an NVS partition at0x374000,24KiB.
Existing partition offsets/sizes, including calibration/defaultNVS, are fixed.
The ordinary HAL KV API rejects0x0070 rather than accepting a plaintext copy.
No capacity change to the SIM64-byte generic KV store was needed.

This is an explicit encrypted-partition initialization; CONFIG_NVS_ENCRYPTION
remains off so existing defaultNVS is not silently converted or erased. The
ESP-IDF5.5.4 nvs_flash_secure_init_partition(label,&cfg) path uses its actual
AES-XTS partition backend even without that default-NVS configuration option.
The cfg is derived by esp_hmac_calculate from dedicated keyID3 (BLOCK_KEY3),
whose purpose must already be HMAC_UP. Read protection, key write protection and
purpose write protection are all required before HMAC or NVS initialization.
The application never generates/burns/protects eFuses. Physical factory
provisioning must verify this exact dedicated block and remains deferred.
A missing/unprotected root or old partition table returnsHAL_NOT_SUPPORTED;
normal USB/CAN boot continues with radio off. Never choose another occupied
HMAC block automatically. No default/UID/plain wrapping key exists.

The32-byte encryption and tweak keys are respectively hardware HMAC of exact
ASCII `SBB-RADIO-NVS-XTS-ENCRYPTION-v1` and
`SBB-RADIO-NVS-XTS-TWEAK-v1` (no NUL). These are partition-specific domain strings,
not the SDK provider's global NVS scheme seeds. The root never leaves eFuse;
transient cfg is wiped after initializing the encrypted partition. No plaintext
key partition is written. HMAC/NVS/open failures propagate without erasing any
partition. Missing blob isHAL_UNKNOWN_ID; invalid length/read failure isHAL_IO
and output is wiped. A write/commit error may have changed flash: the pairing
layer must wipe its candidate and revoke before admitting another radio peer.

Revocation closes the radio NVS handle and erases onlyradio_sec, even if root
is unavailable. Absent partition is an idempotent success, preserving old-OTA
USB/CAN compatibility. Both hal_kv_reset_settings and hal_kv_erase_all revoke
radio credentials first; an erase error stops further reset. The successful
settings reset preserves the entire0x0060..0x006F calibration range. Production
Flow pairing invalidates in-RAM sessions and queued radio bytes on re-pairing.
Reset quarantines the active owner for its signed final reply before retirement;
a revocation error prevents successful reset and unsafe credential admission.
See RADIO_FLOW.md for this lifecycle. The storage boundary alone does not prove
that middleware behavior or physical flash power-loss atomicity.

Randomness is bounded to1..64 bytes and uses esp_fill_random only during an
actual started Wi-Fi RF operation. Station modem sleep is explicitly disabled;
SAR ADC entropy is never enabled, so this code does not steal analog hardware.
Stopping invalidates entropy before esp_wifi_stop; SDK STOP events invalidate
it as well. A shared fence checks operation and desired operation both before
and after the read, wiping bytes if disable/stop/restart occurred. Operation
tokens cannot wrap/reuse. BLE-only entropy is supplied by the actual NimBLE controller backend under
the same operation/desired-operation fence. If neither RF lifetime is valid,
randomness fails closed. No SAR entropy source is initialized.

The SIM backend models provisioning, missing root/partition, reboot persistence,
read/write/erase errors and unknown commit outcomes. It is not host storage
encryption and its entropy is deliberately deterministic, distinct across
sim_restart within one simulated board lifetime. Do not use it as physical
security evidence. A narrow SDK harness compiles the ACTUAL ESP secret source
and verifies all provisioning gates, exact HMAC-derived cfg, encrypted label,
error propagation/zeroing and root-independent erase. It deliberately exposes
no eFuse write/defaultNVS/plain-init/key-generation APIs. A separate test uses
the actual RF lifetime fence with stop, logical disable and restart inside the
read callback. Real AES-XTS/eFuse/entropy quality and power-cut tests remain
physical acceptance gates.

Primary references checked against local SDK5.5.4 source:
- https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/storage/nvs_encryption.html
- https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/system/random.html
- components/nvs_flash/src/{nvs_api.cpp,nvs_partition_manager.cpp,nvs_encrypted_partition.cpp}
- components/efuse/include/esp_efuse.h and esp_hw_support/include/{esp_hmac.h,esp_random.h}

Validation environment: macOS maintenance sleep can suspend all simulator child
processes for about15minutes. Actual power logs on15December show902–904-second
intervals matching observed CTest timeout bursts. Idle/activity assertions did
not reliably prevent Maintenance Sleep on this battery/lid state; do not treat
them as proof the host stayed awake. Keep these timeout runs as failed evidence,
recheck affected tests in a sufficient awake window and never increase firmware
safety/time thresholds to accommodate host sleep. The TCP backpressure fixture
now waits boundedly for an actual pending suffix instead of assuming50 tight
pumps delivered all1400bytes. The byte-for-byte suffix and queue assertions are
unchanged. A separate native CAN endpoint/teardown failure remains open and
must not be dismissed as this sleep issue merely because sleep also occurred.
