# Spaghetti LAB software

```text
Firmware → Flow (configure and deploy) → Node-RED (automations)
                ↓                              ↓
         Dashboard Host (edge/cloud)  ←  exposure + auth
                ↓
         Dashboard (Flutter UI)
```

## Components

| Component | Path |
|---|---|
| **Flow**: block editor, Core configuration, deploy, device profiles | [`micro-flow-editor/`](micro-flow-editor/) |
| **Module Tag Studio**: program and verify SLM1 NFC tags | [`module-tag-studio/`](module-tag-studio/) |
| **Node-RED**: integrations and always-on logic | [`node-red/`](node-red/) |
| **Dashboard**: Flutter UI, themes, views | [`dashboard/`](dashboard/) |
| **Community Hub**: local server for catalog, projects and firmware | [`community-hub/`](community-hub/) |

Dashboard documentation: [architecture](dashboard/DASHBOARD_ARCHITECTURE.md),
[view modes](dashboard/design/VIEW_MODES.md), [theming](dashboard/design/THEMING.md),
[Host API](dashboard/HOST_API.md), [environment](dashboard/ENVIRONMENT.md).

## Quick start

```sh
# Flow + USB bridge for Safari (Docker)
cd software/micro-flow-editor && make up-d

# Module Tag Studio (simulated)
cd software/module-tag-studio && npm install && npm run dev

# Local Node-RED
cd software/node-red && docker compose up -d

# Dashboard checks (see ENVIRONMENT.md)
cd software/dashboard && make ci
```
