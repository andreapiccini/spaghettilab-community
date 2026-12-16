# ADC pin restoration and row ownership

A row's GPIO is shared by ADC, normal digital IO, LEDC PWM, RMT pulse IO,
MCPWM edge capture and LCD_CAM digital sampling. The SDK's ADC channel setup
switches the pad to analog: it disables digital input/output and pulls. Caching
that setup without restoring GPIO made later digital reads incorrect; simply
restoring an old snapshot could also overwrite a newer input/safety request.

Each row now has one internal atomic control word: requested HAL input/output
mode, a nonblocking GPIO configuration/access flag, ADC/digital ownership,
a sticky acquisition-canceled bit and a GPIO fault bit. Sixteen rows use64B
internal BSS. There is no new mutex, task, data buffer or PSRAM allocation.
Different rows remain independently available.

## ADC lifecycle

- An ADC claim rejects another hardware owner, driven output, active GPIO
  configuration/fault, or an unexpected physical output/peripheral mux. It
  never disables an active PWM just to obtain a sample.
- One-shot channel setup runs for every read, including after a prior GPIO
  restoration. A temporary sample is committed to the caller only after read
  and restoration both succeed. ADC2 timeout and SDK errors restore GPIO too.
- Cleanup applies the latest accepted HAL INPUT/INPUT_PULLUP request, not an
  old output snapshot. An input request during acquisition marks cancellation
  permanently for that lease, even for an INPUT/PU/INPUT mode ABA sequence.
  The sample is rejected; no generation counter can wrap back to valid.
- An output request cannot acquire a pin while ADC/peripheral ownership is
  live. GPIO reads/writes acquire a brief access flag, closing the check/use
  gap with ADC setup. A read interrupted by a mode change returns no value.
- An INPUT request never waits for a GPIO owner inside an SDK call: it records
  the newer request, attempts input direction immediately and returns BUSY if
  configuration is still owned. This must not be reported as verified cleanup.
  A late ADC cleanup cannot re-enable an old output or pull after that request.
- Failed GPIO restoration returns an error and latches a pin fault. Reads,
  output configurations and new hardware claims fail until an explicit input
  configuration succeeds. A best-effort input cut is not claimed as success.

ADC1 DMA owns its row until both continuous stop and deinit are acknowledged.
A newer input request invalidates buffered samples. GPIO cleanup errors remain
errors in the actual sampler worker's terminal notice, even when a following
stop poll finds no active ADC handle. The finite-stream worker preserves the
same error rather than publishing a successful completion.

## Other owners

PWM claims a row before channel configuration; a partially failed channel
setup keeps ownership until explicit successful stop/timer pause. MCPWM capture
claims before queue admission and releases only after channel/timer deletion;
a worker-creation failure rolls the claim back. RMT jobs claim before preparing
and retain ownership through failed cleanup. LCD_CAM claims its full row mask,
rolls partial admissions back and releases after confirmed hardware cleanup.
Existing completion/buffer lifetime barriers remain separate from pin ownership.
Signal GEN_PWM is not an ADC row and retains its existing safety controls.

These are platform contracts, not capacity reductions: callers receive HAL_BUSY
instead of destructively repurposing another active peripheral. Input mode
changes are still possible for isolation. Existing ADC1/ADC2 restrictions,
calibration0x0063, rates, FIFO sizes and application resource limits are unchanged.

## Evidence and limits

`test/adc_gpio` compiles the actual ESP GPIO, analog, sampler and PWM/capture
sources against a deterministic SDK boundary. Twenty-one cases model analog
pad side effects and cover repeated reads/pulls, errors, real mode ABA, output
exclusion, digital-read/ADC interleaving, safety requests during conversion and
restoration, fault repair, row-mask rollback, DMA stop/deinit failures, partial
LEDC setup/stop, MCPWM cleanup/worker failure, and both actual worker completion
paths. SDK task entry functions are stepped directly; these are not native
interrupt/SMP scheduling or electrical tests. The mocked memory predicate does
not certify placement or cache safety.

RMT/LCD_CAM reservation bindings compile in all three ESP builds; their physical
backend register behavior is not executed by this boundary fixture. PC pulse/
sampling integration remains covered by the existing simulator suites. Actual
pin levels/pulls, peripheral interoperation, ADC2/WiFi, DMA throughput, cleanup
latency, failed hardware recovery and cache/IRQ timing still require the final
board session. Pre-existing passive-backend BUSY cleanup loops retain resources;
this change does not claim that every broken-driver stop has a finite bound.
