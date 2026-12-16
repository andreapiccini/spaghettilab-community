# Uniform acquisition — MEAS-03 validation

The HAL, Capture/Flow bridge and `flow_cli.py capture` are implemented. No
commands below have been executed on the board; they belong to the final
hardware test stage. Use ESP-IDF 5.5.x (5.5.4 is the validated build version).

## Build evidence

Build the `bench` preset and run:

```sh
python tools/check_sampler_iram.py build/board/backbone.elf
```

This inspects the actual linked ADC overflow/GDMA descriptor-error callbacks,
their literals and shared flags. It rejects callback calls requiring a new
cache-safety audit. Ordinary firmware retains its separate check:

```sh
python tools/check_alert_iram.py build/board/backbone.elf
```

The raw bench profile does not link the ordinary safety supervisor's alert
handler; the alert check is therefore for the ordinary board image. ELF
placement does not prove electrical timing or behavior during a cache pause.

The hidden `SBB_SAMPLER_CACHE_SAFE` project setting selects the ADC continuous
ISR cache-safe option even when an existing sdkconfig previously disabled it.
The SDK's normal task stacks are internal RAM; sampler calls reject an
external-RAM task stack before entering a cross-core critical section. Caller
sample buffers may be in PSRAM: the FIFO is copied to bounded internal scratch
before writing caller memory outside the critical section.

## Final bench procedure

Use an isolated fixture with the selected row gates in Hi-Z and matrix links
open. The command checks gate readback before setting selected GPIOs to INPUT.
The internal digital acquisition clock uses IO41, documented as free by the
hardware map; firmware now reserves that pad as an internal output/input
loopback at 1 MHz. It needs no external PCLK wire. Do not assign the pad to
another function while this firmware is acquiring digital samples.

`sample MASK ANALOG HZ N` consumes true acquired samples, prints the first 16,
min/max/mean and (digitally) the estimated rising-edge frequency of the lowest
selected bit. `ANALOG` is 0 for row masks and 1 for millivolts. The command
always requests stop and awaits physical cleanup/terminal notification.

- For row-bit mapping, apply a known walking-one fixture to selected inputs;
  verify that logical row R appears as bit R, including rows above bit 7.
- For a calibrated 1 kHz square wave on row 2, use
  `sample 0x4 0 1000000 262144`. Check the expected 0x0000/0x0004 values,
  measured frequency, pad-clock rate and uninterrupted sample chronology.
- For a calibrated 1.2 V source on row 2, use
  `sample 0x4 1 10000 10000`. Verify the original ±30 mV acceptance target,
  first-sample behavior and DMA frame continuity against an external scope.
- Test lower rates to validate phase decimation over block boundaries.
- During a long run, deliberately pause flash/cache and delay the consumer;
  an overrun must yield an error, never a successful record with missing data.
- Test cancellation, immediate restart, full completion queue and allocation
  failure. Verify that DMA has stopped before another acquisition can start.

Current analog DMA capability is one ADC1 row (rows 0..9). ADC2 streaming
remains the previously documented silicon/SDK capability question; requests
return HAL_NOT_SUPPORTED. Digital capture accepts a mask of the 16 rows.
Nominal native clocks are 10 kS/s analog and 1 MS/s digital; configured lower
rates are phase-decimated. These are implementation settings, not measured
bandwidth or accuracy claims. Byte order, DMA owner behavior, GPIO41 loopback,
cache-pause behavior and sustained throughput remain physical validation gates.
