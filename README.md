<p align="center"><img src="spaghetti-logo-blu.png" alt="Spaghetti LAB" width="320"></p>

# Spaghetti LAB

Spaghetti LAB is a programmable breadboard. Every row of the **Backbone** board can
be switched by software to power, to GND, to a pin of the ESP32-S3 or left floating,
so a circuit can be wired, checked and reconfigured from the computer.

## Repository

| Folder | Content |
|---|---|
| [`hardware/`](hardware/) | Backbone KiCad project (schematic, PCB, libraries) |
| [`firmware/`](firmware/) | Zephyr firmware for the Backbone, host tools, Python and TypeScript SDK |
| [`software/`](software/) | Flow (block editor), dashboard, Node-RED integration |
| [`contracts/`](contracts/) | Public API: Protocol V1 and extension manifests, with examples |
| [`docs/`](docs/) | Design notes |

## Quick start

**Hardware**: open `hardware/backbone/backbone.kicad_pro` with KiCad 10.

**Firmware** (Docker required):

```sh
cd firmware/backbone
make image          # build the toolchain image once
make signing-key    # create a local development key once
make build
make flash
make monitor
```

**Talk to a board** with the CLI (works without hardware using `--fake`):

```sh
cd firmware/backbone
make host-tools
make spaghetti ARGS='catalog --fake --json'
make spaghetti ARGS='--transport serial status'
```

**Flow editor**:

```sh
cd software/micro-flow-editor
make up-d           # then open http://127.0.0.1:5173
```

To write your own client, start from [`contracts/README.md`](contracts/README.md).

## Licences

| Folder | Licence |
|---|---|
| `hardware/` | CERN-OHL-S-2.0 |
| `firmware/` | GPL-3.0-or-later |
| `software/` | AGPL-3.0-or-later |
| `contracts/`, Protocol SDK, Dashboard domain package | Apache-2.0 |
| `docs/` | CC-BY-4.0 |

The licence file closest to a file applies. See [`LICENSE`](LICENSE). The
Spaghetti LAB name and logo are not covered by these licences: see
[`TRADEMARK.md`](TRADEMARK.md).

## Contributing

See [`CONTRIBUTING.md`](CONTRIBUTING.md).
