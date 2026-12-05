# Spaghetti LAB software

```text
Firmware  ←  Protocol V1  →  Flow (configure, program and deploy)
```

## Components

| Component | Path |
|---|---|
| **Flow**: block editor, Core configuration, deploy, device profiles | [`flow/`](flow/) |

## Quick start

```sh
# Flow + USB bridge for Safari (Docker)
cd software/flow && make up-d   # then open http://127.0.0.1:5173
```

See [`flow/README.md`](flow/README.md) for the workspace layout and checks.
