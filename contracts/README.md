# Public API

Everything a program needs to talk to a Spaghetti LAB board or to extend the
firmware and the Flow editor.

| Folder | What it is |
|---|---|
| [`protocol-v1/`](protocol-v1/) | Protocol V1: the CBOR messages exchanged with the board over USB, BLE or MQTT. Start here. |
| [`firmware-extension-v1/`](firmware-extension-v1/) | How to add your own modules and blocks to the firmware build. |
| [`studio-extension-v1/`](studio-extension-v1/) | How to add screens and commands to the Flow editor. |

Each folder has a `manifest.json` (the machine-readable definition) and a
`verify_contract.py` that checks the implementations in this repository against it.

Ready-made clients:

- **Python CLI**: `firmware/backbone/tools/spaghetti.py` (`make spaghetti ARGS=...`)
- **Python library**: `firmware/backbone/tools/spaghetti_protocol.py`
- **TypeScript SDK**: `firmware/backbone/tools/sdk/typescript/`
- **Full protocol reference**: [`firmware/backbone/PROTOCOL_V1.md`](../firmware/backbone/PROTOCOL_V1.md)

Licence: Apache-2.0 ([`LICENSE`](LICENSE)).
