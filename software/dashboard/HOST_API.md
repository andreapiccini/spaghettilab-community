# Host API V1

**Status:** frozen 2026-08-16  
**Version:** `Host API V1` (additive extensions V1.1–V1.10)  
**Changelog:** [HOST_API_CHANGELOG.md](HOST_API_CHANGELOG.md)

The Flutter app consumes **only** this contract (through `HostPort`). Automations
live in Node-RED / Config. Views and graphics arrive as **Visual Packs** +
appearance + layout/scenes.

Base runtime: ViewMode `cards`.  
**Additive** extension (V1.1): Scenes + `schematic` / `top_down` views.  
**Additive** extension (V1.2): `first_person` view + `installLocalPack`.  
**Additive** extension (V1.3): downloadable card styles (`styleId` on the widget, marketplace catalog).  
**Additive** extension (V1.4): point history (`getPointHistory`).  
**Additive** extension (V1.5): signed pack store (`installStorePack`).  
**Additive** extension (V1.6): identity (`login` / `logout` / `currentSession` / `selectSite`).  
**Additive** extension (V1.7): card style recipe (`putCardStyle` + `recipe`).  
**Additive** extension (V1.8): site users (`listSiteUsers` / `inviteSiteUser` / `revokeSiteUser` / `listSiteSessions`).  
**Additive** extension (V1.9): Support Grant (`listSupportGrants` / `requestSupportGrant` / `approveSupportGrant` / `revokeSupportGrant`).  
**Additive** extension (V1.10): partner console (`listPartnerSites` / `requestPartnerSiteAccess` / `applyPartnerBrand` / `queueSitePackageUpdate`).  
Product runtime: `cards` and `schematic`. `top_down` / `first_person` stay on the wire and are mapped to `cards`.  
`custom` stays reserved.

JSON: **camelCase**. Errors: `offline` | `unauthorized` | `internal`.

---

## Concepts

| Concept | Role |
|---|---|
| **System** | Selected host/system (`name`, opaque `address`, `connectionState`) |
| **ExposurePoint** | Human-readable signal already exposed; never the firmware/MQTT catalog |
| **Layout** | Cards grid (pages + widgets) |
| **Appearance** | Theme / brand / motion / displayMode |
| **ViewPreset** | Active view: product `cards` \| `schematic` (`top_down` / `first_person` → `cards`) |
| **VisualPack** | Marketplace unit (theme ± scene) |
| **CardStyle** | Downloadable style for a card (effect + hint) |
| **Scene** | Nodes + `pointId` binding + edges (schematic) |
| **HistorySample** | Time sample for a point's history |

---

## Mapping `HostPort` ↔ REST

Only these methods exist in the Flutter client. No other endpoint is used.

| `HostPort` | REST / WS |
|---|---|
| `login` | `POST /v1/auth/login` |
| `logout` | `POST /v1/auth/logout` |
| `currentSession` | `GET /v1/me` |
| `selectSite` | `POST /v1/auth/select-site` |
| `listSiteUsers` | `GET /v1/sites/{siteId}/users` |
| `inviteSiteUser` | `POST /v1/sites/{siteId}/invites` |
| `revokeSiteUser` | `POST /v1/sites/{siteId}/users/{userId}/revoke` |
| `listSiteSessions` | `GET /v1/sites/{siteId}/sessions` |
| `listSupportGrants` | `GET /v1/sites/{siteId}/support-grants` |
| `requestSupportGrant` | `POST /v1/sites/{siteId}/support-grants` |
| `approveSupportGrant` | `POST /v1/sites/{siteId}/support-grants/{grantId}/approve` |
| `revokeSupportGrant` | `POST /v1/sites/{siteId}/support-grants/{grantId}/revoke` |
| `listSystems` | `GET /v1/systems` |
| `getSystem` | `GET /v1/systems/{id}` |
| `createSystem` | `POST /v1/systems` |
| `getPoints` | `GET /v1/systems/{id}/points` |
| `getPointHistory` | `GET /v1/systems/{id}/history/{pointId}` |
| `getLayout` / `putLayout` | `GET` / `PUT /v1/systems/{id}/layout` |
| `getAppearance` / `putAppearance` | `GET` / `PUT /v1/systems/{id}/appearance` |
| `applyPack` | `POST /v1/systems/{id}/appearance/apply-pack` |
| `getView` / `putView` | `GET` / `PUT /v1/systems/{id}/view` |
| `listScenes` | `GET /v1/systems/{id}/scenes` |
| `getScene` / `putScene` | `GET` / `PUT /v1/systems/{id}/scenes/{sceneId}` |
| `listVisualPacks` | `GET /v1/marketplace/visual-packs` |
| `installLocalPack` | `POST /v1/marketplace/visual-packs/install-local` |
| `installStorePack` | `POST /v1/marketplace/visual-packs/{packId}/install` |
| `listCardStyles` | `GET /v1/marketplace/card-styles` |
| `installCardStyle` | `POST /v1/marketplace/card-styles/{styleId}/install` |
| `putCardStyle` | `POST /v1/marketplace/card-styles` |
| `getCapabilities` | `GET /v1/systems/{id}/capabilities` |
| `sendCommand` | `POST /v1/systems/{id}/commands/{pointId}` |
| `watch` | `WS /v1/systems/{id}/stream` |

### Reserved

`DELETE /v1/systems/{id}`, `GET …/points/{pointId}`,
`GET …/visual-packs/{packId}`, stream events `alarm` and `view_updated`,
`custom` views. `CustomerOrg` / `Site` CRUD. Production Support Grant tunnel.

Future extensions = **additive** fields/endpoints. Breaking change = V2.

---

## REST: JSON bodies

### `POST /v1/systems`

```json
{ "name": "North greenhouse", "address": "https://host.local" }
```

`address` is opaque (no MQTT/PLC in the UI). Response: System object.

### System

```json
{
  "systemId": "casa-demo",
  "name": "Demo home",
  "connectionState": "connected",
  "hostAddress": "fake://local",
  "lastSeen": "2026-08-16T14:00:00Z"
}
```

`connectionState`: `disconnected` | `connecting` | `connected` | `error`.

### ExposurePoint (`GET …/points`)

```json
{
  "pointId": "garden.pump",
  "label": "Garden pump",
  "kind": "actuator",
  "valueType": "boolean",
  "unit": null,
  "visualHint": "animated",
  "visualStates": ["idle", "running"],
  "writable": true,
  "commandPointId": null,
  "value": false,
  "visualState": "idle",
  "updatedAt": "2026-08-16T14:00:00Z"
}
```

`visualHint` wire: `gauge` | `value` | `switch` | `button` | `status` | `animated` | `sparkline`.  
In the Dart domain `switch` → enum `toggle`.

### Layout

```json
{
  "pages": [
    {
      "pageId": "home",
      "title": "Home",
      "widgets": [
        {
          "widgetId": "w-0",
          "pointId": "livingroom.temperature",
          "visualHint": "gauge",
          "styleId": "style.gauge-arc",
          "column": 0,
          "row": 0,
          "width": 1,
          "height": 1
        }
      ]
    }
  ]
}
```

`styleId` is additive (V1.3). When missing, the card uses the built-in `visualHint`.

### History — `GET …/history/{pointId}`

```json
{
  "pointId": "livingroom.temperature",
  "samples": [
    { "at": "2026-08-17T12:00:00Z", "value": 21.1 },
    { "at": "2026-08-17T12:03:00Z", "value": 21.4 }
  ]
}
```

Additive V1.4. Non-numeric points → `samples: []`.

### CardStyle — `GET /v1/marketplace/card-styles`

```json
{
  "styleId": "style.light-bulb",
  "name": "Lampadina",
  "blurb": "Lampadina e azioni accesa / spenta.",
  "hint": "toggle",
  "effect": "lightBulb",
  "installed": true,
  "source": "marketplace"
}
```

`POST /v1/marketplace/card-styles/{styleId}/install` marca `installed: true`.  
`POST /v1/marketplace/card-styles` creates or updates a style (`putCardStyle`), with an optional `recipe` (layout, `labelX` / `valueX` / `unitX` / `bodyX`, formats, radius, state texts, thresholds).  
Installed styles appear in the widget picker; each widget on the canvas points to a `styleId`.

### Appearance — `GET` / `PUT /v1/systems/{id}/appearance`

```json
{
  "colors": { "accent": "#22C55E", "ok": "#4ADE80" },
  "background": {
    "kind": "gradient",
    "colors": ["#052e16", "#0F1114"],
    "imageRef": null
  },
  "animationProfile": "standard",
  "brand": { "name": "Garden", "logoRef": null },
  "menuStyle": "bottomBar",
  "displayMode": "normal",
  "typeDisplayScale": 1,
  "radiusScale": 1
}
```

| Campo | Valori |
|---|---|
| `background.kind` | `solid` \| `gradient` \| `image` |
| `animationProfile` | `subtle` \| `standard` \| `rich` |
| `menuStyle` | `bottomBar` \| `rail` |
| `displayMode` | `normal` \| `kiosk` \| `compact` |
| `colors` | override token (`accent`, `ok`, `bg.app`, …); mappa vuota = default |

### Apply pack — `POST …/appearance/apply-pack`

```json
{ "packId": "garden" }
```

Effect: updates appearance and can change `view` + `sceneRef`
(Industrial → `schematic` / machine; other packs stay on `cards`).
Pack installati in locale usano `defaultViewMode` (`top_down` / `first_person` → `cards`).
Stream: `appearance_updated` (the client also reloads the view).

### View — `GET` / `PUT …/view`

```json
{
  "viewId": "default-cards",
  "kind": "cards",
  "sceneRef": null,
  "layoutRef": "home",
  "packRef": null
}
```

`kind` wire: `cards` | `schematic` | `top_down` | `first_person` | `custom`.  
PUT `custom` → error (`internal` / not supported).  
PUT `top_down` / `first_person` → saved as `cards` (views retired from the product).

### Scene: `GET` / `PUT …/scenes/{sceneId}`

Node coordinates: percent 0–100.

```json
{
  "sceneId": "greenhouse",
  "name": "Serra",
  "kindHint": "top_down",
  "cameras": [{ "cameraId": "path", "x": 50, "z": 4, "yaw": 0 }],
  "nodes": [
    {
      "nodeId": "pompa",
      "pointId": "garden.pump",
      "label": "Pump",
      "assetRef": "pump",
      "kind": "asset",
      "transform": { "x": 50, "y": 78, "z": 0, "rotation": 0, "scale": 1 }
    }
  ],
  "edges": [{ "from": "in", "to": "pump", "shape": "horizontal" }]
}
```

### Visual pack summary

```json
{
  "packId": "garden",
  "name": "Garden",
  "version": "0.2.0",
  "author": "SpaghettiLAB",
  "source": "marketplace",
  "teaserViewMode": "cards",
  "blurb": "Tema serra verde sulle cards.",
  "installed": true,
  "signed": false
}
```

`installed` / `signed` / `keyId` are additive V1.5. Store packs: `installed: false` until `installStorePack` succeeds (Ed25519 check).

### Install pack locale — `POST /v1/marketplace/visual-packs/install-local`

Body: full Visual Pack (same schema as `sdk/examples/local-walk.json`).
Summary fields can sit at the root. No Dart is executed: JSON + built-in renderers only.

```json
{
  "packId": "sdk-example",
  "name": "Esempio SDK",
  "version": "0.1.0",
  "source": "local",
  "teaserViewMode": "cards",
  "defaultViewMode": "cards",
  "supportedViewModes": ["cards"],
  "appearance": { "colors": { "accent": "#A78BFA" } },
  "scenes": []
}
```

Canale developer: **nessuna firma obbligatoria**. Non esegue Dart.

### Install pack store — `POST /v1/marketplace/visual-packs/{packId}/install`

V1.5. The host verifies the Ed25519 signature of the store catalog (known `keyId`) and only then sets `installed: true`. No Dart plugins, no payments.

### Capabilities

```json
{
  "customThemes": true,
  "marketplace": true,
  "whiteLabel": false,
  "animations": true,
  "kioskLock": false,
  "customViews": false,
  "appearanceLocked": false,
  "rbac": true
}
```

### Command: `POST …/commands/{pointId}`

```json
{ "value": true }
```

`value`: number | boolean | string. No rule fields.

---

## Streaming: `WS /v1/systems/{id}/stream`

V1 events used by the client: `point_updated`, `system_status`, `appearance_updated`.

### `point_updated`

```json
{
  "type": "point_updated",
  "pointId": "garden.pump",
  "value": true,
  "visualState": "running",
  "timestamp": "2026-08-16T14:00:00Z"
}
```

The UI does **not** compute `running`: it shows the received `visualState`.

### `system_status`

```json
{ "type": "system_status", "systemId": "casa-demo", "online": true }
```

### `appearance_updated`

```json
{ "type": "appearance_updated" }
```

Reserved: `alarm`, `view_updated`.

---

## What is not there (V1 constraint)

No endpoint, field or event for:

- rules / automations / Telegram / Node-RED Admin
- MQTT, CBOR, Protocol V1 IDs, firmware catalog
- remote Dart eval, marketplace payments

Automations remain the responsibility of **host / Node-RED / Config**. They update
`ExposurePoint`s below the UI; the dashboard does not define them.

Identity: [HOST_IDENTITY_API.md](HOST_IDENTITY_API.md). Support Grant: V1.9.

---

## Implementations

| Impl | V1 role |
|---|---|
| `FakeHost` | In-process demo home |
| `ProtocolV1Adapter` | Decoded Protocol V1 records → `ExposurePoint` |
| `EdgeHost` | Live `HostPort` over MQTT (loopback or `mqtt://` / `ws://`) |
| `MqttCoreTransport` | MQTT Protocol V1 (`v1/cores/{id}/modules/+/records` + `requests`) |
| `LoopbackMqttBroker` / `SimulatedCore` | Core in-process (default **Core live**) |
| `NetworkMqttBroker` | Mosquitto TCP 1883 o WebSocket 9001 (Flutter web) |
| `CloudHost` | D130: HOST_API JSON via HTTP (`https://…/v1`) o `cloud://loopback` |
| `CompositeHost` | Demo home + live Core + added MQTT/cloud Cores |
