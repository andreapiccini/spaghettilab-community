# CH446Q serial protocol — ROW-03

Manufacturer source: [WCH CH446DS1 v1D, sections 4.1, 5, 6.5, 7.2](https://bitsavers.trailing-edge.com/components/wch/_dataSheets/CH446DS1.PDF).
Board wiring: vault `10_scheda_backbone/mappa_hardware_backbone.md`, Matrice.
P/S is strapped low; X0..15 are rows, Y7 is the generator. AX/AY grounding
and electrical timing require board acceptance.

| Step | RST P00 | DAT P01 | CK P02 | STB P03 |
|---|---:|---|---:|---:|
| Preload expander output latch, pins still inputs | 1 | 0 | 0 | 0 |
| Configure P00..P03 as outputs, other pins inputs | 1 | 0 | 0 | 0 |
| Reset release | 0 | 0 | 0 | 0 |
| For each address bit 6 down to 0: setup | 0 | bit | 0 | 0 |
| Shift on rising edge | 0 | unchanged | 1 | 0 |
| Clock return | 0 | unchanged | 0 | 0 |
| Switch data setup | 0 | connect=1, detach=0 | 0 | 0 |
| Strobe asserted | 0 | unchanged | 0 | 1 |
| Strobe falling edge latches data | 0 | unchanged | 0 | 0 |

Address is `(Y << 4) | X`; Y7-X3 is 0x73. Seven rising clock edges,
then a separate data/strobe sequence. Output-port writes are serialized
through the existing internal-I2C task; their spacing exceeds nanosecond
setup/hold minima. A failed transfer invalidates matrix initialization.
The next matrix operation resets all switches before accepting connections.
No physical timing or analog-switch readback has been verified yet.
