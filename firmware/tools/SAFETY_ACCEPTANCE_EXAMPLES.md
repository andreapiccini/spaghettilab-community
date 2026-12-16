# Exact Safety and Idle LED acceptance examples

The ongoing original-row audit found that SAF-01 tests used400mA, while its
original example specifies350mA against the default300mA limit. A new case uses
real modeled INA226 acquisition and Safety module: healthy100mA startup,
350mA for5ms leaves WARNING and VPORT enabled, another7ms (12total) yields
TRIPPED and VPORT disabled. Existing400mA/threshold/sign/stale/sample tests stay.
This verifies modeled sampled response, not actual sensor precision or latency.

The LED-02 Idle test previously compared LED0 withLED4 once and checked4s repeat.
It now checks every adjacent pair (including15/0), samples16 phases spaced250ms
through4s and requires each RGB channel of each of16 LEDs to reach0 and the
configured maximum25. The final complete frame still equals the initial one
at+4s. The actual renderer runs against a row-state double and simulated LED
HAL. This proves byte-pattern motion and spatial offset, not physical color,
current, flicker, RMT waveform or target scheduling.

Four selected groups power/safety_supervisor/row_manager/led_manager pass all91
C cases normal0.67s and ASan/UBSan1.49s. No previous test/assertion/capacity or
threshold is removed or relaxed. The only executable-source edits are host tests;
production behavior and prior ESP images are unchanged. No fresh SDK build,
whole-suite pass, native rerun, hosted CI, flash/eFuse write, commit or push is
claimed. Logs/evidence use firmware-safety-exact.

The broader11-ticket/27-row power/safety/row/LED audit remains in progress;
this focused evidence does not set additional whole-ticket or row-review flags.
Multimeter100mA±2mA, actual5V/0V/floating gates with oscilloscope exclusion,
physical3.3V, LED current cap and real short isolation timing remain physical
requirements. They cannot be certified by the modeled samples or RGB bytes.
