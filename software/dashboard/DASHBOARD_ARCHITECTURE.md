# Dashboard architecture

[Theming](design/THEMING.md) ·
[View modes & Visual Packs](design/VIEW_MODES.md) ·
[Host API](HOST_API.md)

## Purpose

The Dashboard is the graphical face of Spaghetti LAB. What runs underneath
(firmware, Protocol V1, Flow, Node-RED) does the technical work; the Dashboard is a
clean, organised and **extensible** interface on top of it: themes, animations and
views (cards, machine schematic, top-down plan, first person, …) from the
marketplace or written by developers.

It does not create logic, run automations or configure modules. It **presents**
data and allows manual commands on points that are already exposed.

| Where the logic lives | Examples |
|---|---|
| **Firmware / Config** (Flow → deploy) | bounded processing, rules on the Core |
| **Node-RED** (edge or cloud) | Telegram, integrations, "on message → start pump" |
| **Dashboard** | temperature, spinning pump, top-down greenhouse, turbine schematic, custom theme |

It does not add Protocol V1 operations to the firmware.

Roles (viewer, operator, site_admin) and authentication are described in
[`HOST_IDENTITY_API.md`](HOST_IDENTITY_API.md).

## System boundaries

```text
Flow
  └── engineering: modules, processing, exposure

Node-RED (+ host)
  └── automations and integrations → update ExposurePoints

Dashboard Host
  └── points, commands, appearance, layout, visual packs
  └── does NOT run rules for the UI

Dashboard (Flutter)
  └── presentation engine: ViewMode + Renderer + Appearance
  └── Visual Pack marketplace
  └── no MQTT, CBOR, Node-RED or Telegram

Core firmware
  └── generic Protocol V1, no dashboard-specific API
```

### Example (Telegram + greenhouse)

1. Node-RED handles Telegram and the pump/irrigation commands.
2. The host exposes points (`livingroom.temperature`, `greenhouse.pot_3.humidity`,
   `garden.pump`).
3. The user applies the **Greenhouse** pack (top_down) or stays on **cards**; the pump
   animates when `visualState=running`. The dashboard knows nothing about Telegram.

## Principles

1. **Graphics first**: the dashboard is about presentation and views.
2. **Show, don't automate**: logic lives elsewhere; the UI only renders and sends taps.
3. **Open views**: ViewMode/Scene/Visual Pack are extensible (marketplace + developers).
4. **System view**: human-readable `ExposurePoint`s, not the raw catalog.
5. **UI first, integration later**: cards + appearance + fake host first.
6. **One client**: a single Flutter app; edge/cloud/mobile differ only by host.

## Data model (UI-neutral)

```text
System
  systemId, name, connectionState, lastSeen

ExposurePoint
  pointId, label, kind, valueType, unit
  visualHint, visualStates[], writable?, commandPointId?

DashboardLayout                 ← used by the cards ViewMode
  pages[] { widgets[], … }

Scene                           ← used by schematic / top_down / first_person
  nodes[], edges?, cameras?     ← see VIEW_MODES.md

ViewPreset
  viewId, kind (cards|schematic|top_down|first_person|custom)
  sceneRef?, layoutRef?, packRef?

DashboardAppearance
  colors, background, animationProfile, brand, menuStyle, …

VisualPackRef
  packId, version, source (marketplace|local|org|developer)

DisplayMode
  normal | kiosk | compact
```

The domain does **not** contain automation rules, MQTT, Node-RED or Protocol V1 IDs.

## Screens

| Screen | Slug | Role |
|---|---|---|
| Connection | `connect` | Host/system |
| Overview | `overview` | Status + quick access |
| Canvas | `canvas` | `cards` ViewMode + animations |
| Widget picker | `widget-picker` | Point → widget |
| Point detail | `point-detail` | Value + command |
| Appearance | `appearance` | Theme / background / motion |
| Marketplace | `marketplace` | Browse/apply Visual Packs |
| Settings | `settings` | Kiosk, about |
| States | `states` | Empty / offline / error |

## Design

- `design/DESIGN_TOKENS.md`: base tokens
- `design/THEMING.md`: appearance and brand
- `design/VIEW_MODES.md`: views, scenes, Visual Packs, pack security
