# Spaghetti LAB Backbone

The Backbone is a programmable breadboard. Each of its **16 rows (ports)** can be
connected by software to the port supply (VPORT), to GND, to a pin of the
ESP32-S3, or left floating (Hi-Z) like on a normal breadboard. The rows are split
into **SLOT A** and **SLOT B** on the two sides of the central channel, with four
2.54 mm holes per row.

| | |
|---|---|
| Size | 55 × 55 mm, 6 layers, 1.6 mm, ENIG, black solder mask |
| MCU | ESP32-S3-MINI-1-N4R2 (Wi-Fi, BLE, native USB-C) |
| Port supply | 3.3 V or 5 V, selected for all ports at once (3.3 V at power-up) |
| Port drivers | AO6604 per row, gates driven by TCA9555 I²C expanders |
| Protection | SY6280 current limiter, INA226 current monitor, series resistors and BAT54 clamps on MCU pins |
| Indicators | one WS2812 RGB LED per row showing its configuration |
| Expansion | magnetic side connectors with 5 V, GND and CAN, automatic CAN termination; Qwiic (I²C) |

The board is used from the **bottom side** (holes, silkscreen, LEDs); components
are on the top side.

## Files

```
backbone/
├── backbone.kicad_pro       project
├── backbone.kicad_sch       root schematic
├── port-protect.kicad_sch   port drivers and protection
├── port-rgb.kicad_sch       port RGB indicators
├── can-expansion.kicad_sch  CAN expansion
├── can-termination.kicad_sch automatic CAN termination
├── backbone.kicad_pcb       PCB layout
├── backbone.kicad_dru       design rules (JLCPCB 6-layer)
├── fp-lib-table / sym-lib-table   project library tables
└── libraries/
    ├── symbols/             project symbols (.kicad_sym)
    ├── footprints/          project footprints (.pretty)
    └── 3dmodels/            3D models used by the PCB
```

Open `backbone.kicad_pro` with **KiCad 10** or later.

## Revision

This is revision **v3.0**, the version sent to production in November 2026
(Git tag `v3.0.0`).

## Licence

CERN-OHL-S-2.0, see [`../LICENSE`](../LICENSE) and [`../NOTICE`](../NOTICE).
Third-party library material: see [`libraries/README.md`](libraries/README.md).
