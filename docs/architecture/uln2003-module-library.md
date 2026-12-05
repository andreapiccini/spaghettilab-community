# ULN2003 / 28BYJ-48 modules and driver

## Modules

The Modules side panel groups the GPIO/I²C drivers supported by the runtime:
ULN2003, Relay, active Buzzer, and ready-made drivers saved by the user in the
project or in the NFC library. Snapshots of single installed units do not become
new catalog models.

Inserting a module proposes a pin mapping before changing the project. A single GPIO
uses the first channel, I²C SDA/SCL the first two, ULN2003 the four runtime channels.
Labels follow the recognised v1/v2 connector. A conflict shows the modules involved:
Keep existing cancels the import; Use the new module removes the incompatible modules
and their wires from the canvas and keeps the drivers in the library. The project
change can be undone through the normal history.

With a master connected, the runtime is stopped, the interval between Config writes
is respected and the pins are applied. NFC polling is paused meanwhile; an NFC write
already in progress prevents the import from starting. The topology is read again
before applying and, if the conflicts have changed, the proposal must be reviewed.
Offline, only the proposal is saved with `applied: false`: the Module Function must
be applied after connecting, before deploy. No hardware confirmation is simulated.

## Motor

Driver `uln2003-28byj48`, for the classic 5 V 28BYJ-48 and ULN2003 board. IN1–IN4
half-step sequence: 1,3,2,6,4,12,8,9. Four default outputs 0–3 of the Function
connector, driven low at initialisation.

- Start: continuous forward rotation.
- Stop: stops the sequence and keeps the coils energised for holding torque.
- Go to position: integer input 0–360°, shortest path from the current estimated
  position. 360° equals 0°. Out-of-range and non-integer values are rejected.
- General stop, removal and reconfiguration cancel the deferred work before
  releasing all coils.

The driver starts stopped. Zero is the position at driver activation, also after a
new deploy. There is no homing or absolute measurement: after power-off, manual
movement or lost steps the mechanical position can differ from the estimate. 4096
half-steps per turn and a 3 ms interval are nominal values; calibrate the actual
gear ratio for the precision you need.
[28BYJ-48 reference datasheet](https://download.mikroe.com/documents/datasheets/step-motor-5v-28byj48-datasheet.pdf).

Each module block keeps the usual single-action selection. Start/Stop default to the
Run trigger; Go to position uses the numeric input. Several blocks of the same module
share a single motor instance. Start and Stop do not need a position first.

## Firmware

Opcode STEPPER 34, opcode vocabulary 6 (firmware 0.5.5 or later). The command returns
immediately. One motor per MCU, with exclusive ownership of the port; the current GPIO
backend supports the first four signals. It is not a hard real-time motion generator.
Commands cannot change the pin map or steps per turn of an instance that is already
active.

Since firmware 0.5.7, motor phases run from a periodic kernel timer, using the ESP32
GPIO driver's non-blocking raw register writes, so they no longer share the system
work queue with NFC RF polling and synchronous CAN discovery. A spinlock serialises
phase updates and Stop/release; no extra worker stack is allocated.

## Tests and limits

Firmware `device_profiles` tests cover non-blocking movement, reaching the position,
Stop, release on removal and exclusive ownership of the four pins. A regression test
blocks the system work queue on purpose and checks that phases still advance and
that no writes happen after release. Wiring, direction and mechanical precision of a
real motor still need a bench test.
