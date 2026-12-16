# Factory row-ADC gain

Setting0x0063 stores a real IEEE754 f32 gain0.9..1.1, default1.0; its metadata
bounds900..1100 are milli-units, not the stored value. Only factory callers may
write it. The shared `row_adc_snapshot` reads one coherent settings-cache value,
decodes its little-endian bits and validates size, finiteness and bounds. It
never performs NVS IO in Runtime and allocates no state. Failed reads propagate;
invalid persistent settings use the existing validated startup default/log.

The platform HAL still returns its chip/eFuse-calibrated mV. Board gain is a
separate correction after that conversion, applied exactly once in consumers:

- IO voltage reads use a current snapshot per call.
- Meter averages eight raw mV samples, then corrects the mean before returning,
  publishing or updating the row voltage cache.
- Generator takes one gain for an entire shared-matrix load-check batch,
  corrects measured voltage before readback/current-limit calculations, and
  leaves the requested GEN output command unchanged.
- Row power/ground verification corrects readback before comparison with the
  separately calibrated supply voltage and before updating its voltage cache.
- Analog capture takes one gain at acquisition start, corrects and rounds mV
  before inserting samples into the ring. Trigger and payload therefore use
  the same units and snapshot. A factory change affects the next capture;
  it cannot rescale only part of an in-progress ring. Digital data is unchanged.

The pure conversion helper preserves each consumer's existing range policy.
Meter, generator and capture retain the conservative3100mV input/corrected
range; out-of-range data is rejected, never clipped into a plausible sample.
IO's scalar conversion and row power/ground verification retain their previous
uint16 mV representation bounds and their existing row/supply checks. These
bounds are not evidence that the physical ADC can measure65535mV,3.3V or5V.
No range/capacity is reduced to make calibration tests pass. Physical usable
range and3.1V-versus3.3V acceptance remain unresolved until bench validation.

Settings use a snapshot per read/batch rather than a notification-dependent
cached gain, so notification backpressure cannot leave scalar reads stale.
Factory reset continues preserving0x0060..0x006f, including0x0063.

## Evidence and remaining work

Tests cover actual factory writes/defaults/live snapshots, denied Flow writes,
corrupt NVS fallback, factory-reset preservation, no silent clipping, scalar IO,
eight-sample means/caches, shared load protection and VM/Bus measured/reference
results with real settings. Full capture uses real USB/Runtime/ring/Samples:
a gain change during acquisition does not change its trigger/payload, while a
second acquisition uses the new gain. Default-gain cases retain their original
assertions and row power tests retain their existing3.3V fixtures.

The module allocates no buffer/task/PSRAM. Capture retains one f32 snapshot;
current target BSS increases8B including padding. ESP-IDF's existing cyclic
Settings/Flow/meter link graph needs a fourth static-library scan to resolve
this new shared snapshot leaf; its component requests that rescan explicitly.

ADC GPIO restoration is implemented separately in the ESP platform's row-lease
logic; see platform/esp32s3/ADC_GPIO.md. It restores the latest input request,
rejects output/peripheral conflicts and invalidates canceled acquisitions.
That software evidence does not certify physical accuracy, usable range,
ADC2/WiFi, maximum-rate sampling, cache/IRQ timing or electrical cleanup.
