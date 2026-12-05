# Host API changelog

## 2026-08-22: V1.10 additive (multi-site partner)

Partner console: per-`PartnerOrg` portfolio, tenant isolation, brand and Site
Package queue.

- `GET /v1/partner/sites` (`listPartnerSites`)
- `POST /v1/partner/sites/{siteId}/access-request` · `/brand` · `/package-update`
- Site access: `permanent` | `grant_required` | `grant_pending` | `grant_active`
- FakeHost: `partner@demo.local` (green) vs `partner-b@demo.local` (blue)
- UI: partner console instead of the plain site selector
- Document: [HOST_IDENTITY_API.md](HOST_IDENTITY_API.md)

## 2026-08-20: V1.9 additive (Support Grant)

Support access only with an approved, time-limited, audited grant.

- `GET` / `POST /v1/sites/{siteId}/support-grants`
- `POST …/support-grants/{grantId}/approve` · `POST …/revoke`
- Without an unexpired `approved` grant, `spaghetti_support` cannot enter the site
- Demo channel `demo://loopback` (no permanent port)
- UI: Settings → Support; waiting screen when the grant is missing
- Document: [HOST_IDENTITY_API.md](HOST_IDENTITY_API.md)

## 2026-08-19: V1.8 additive (site users)

`site_admin` invites viewers/operators, revokes access and sees sessions.

- `GET /v1/sites/{siteId}/users` · `POST /v1/sites/{siteId}/invites`
- `POST /v1/sites/{siteId}/users/{userId}/revoke` · `GET /v1/sites/{siteId}/sessions`
- Inviting an `integrator` → `unauthorized`. Host audit on invite/revoke
- UI: Settings → Users tab (scope `host.user.manage`)
- Document: [HOST_IDENTITY_API.md](HOST_IDENTITY_API.md)

## 2026-08-17: V1.7 additive (card style editor)

JSON recipe for layout/formats/radius/thresholds. No Dart eval.

- `POST /v1/marketplace/card-styles` (`HostPort.putCardStyle`) creates or updates
- Additive `CardStyle.recipe` (label, `labelX` / `valueX` / `unitX` / `bodyX`, value, radius, state texts, thresholds)
- UI: New style / Edit in the marketplace; style icon while editing the canvas
- Additive Scene `edges[].shape`: `horizontal` \| `vertical` \| `rounded` (omitted = auto)

## 2026-08-17: V1.6 additive (login / RBAC)

Identity on `HostPort`. Enforcement on the host; the UI hides tabs and commands.

- `POST /v1/auth/login` · `POST /v1/auth/logout` · `GET /v1/me` · `POST /v1/auth/select-site`
- Scopes from the session (`dashboard.view` / `.command` / `.appearance.edit` / `.layout.edit` / `.marketplace`)
- FakeHost: demo viewer / operator / admin / partner accounts; `requireLogin` in production
- Document: [HOST_IDENTITY_API.md](HOST_IDENTITY_API.md)

## 2026-08-17: V1.5 additive (signed store)

Ed25519-signed marketplace packs. No Dart eval, no payments.

- `POST /v1/marketplace/visual-packs/{packId}/install` (`HostPort.installStorePack`)
- Pack summary: `installed`, `signed`, `keyId` (additive)
- Demo catalog: **Night** pack (download/verify, then Apply)
- `install-local` remains the unsigned SDK channel

## 2026-08-17: V1.4 additive (history + product views)

Point history; Plan/Inside views retired from the product (non-breaking).

- `GET /v1/systems/{id}/history/{pointId}` (`HostPort.getPointHistory`)
- PUT `top_down` / `first_person` → `cards`
- Product runtime: **Cards** / **Schematic** switcher
- Layout: persisted widget order (drag while editing)
- Host: `ProtocolV1Adapter` + MQTT `EdgeHost` (`packages/dashboard_host`); Flutter stays on `HostPort`
- `POST /v1/systems` opaque `address`: `mqtt://` / `ws://` / `wss://` opens an MQTT Core (TCP 1883 or WebSocket 9001 on the web); `https://` / `cloud://loopback` opens a HOST_API `CloudHost`

## 2026-08-16: V1.3 additive (card styles)

Downloadable style catalog for cards (non-breaking).

- `GET /v1/marketplace/card-styles` (`HostPort.listCardStyles`)
- `POST /v1/marketplace/card-styles/{styleId}/install` (`HostPort.installCardStyle`)
- Widget layout: optional `styleId` field
- Picker: chooses an installed style (or downloads it in place)
- Marketplace: **Card styles** section with Download / In library
- `visualHint` remains the fallback when `styleId` is missing

## 2026-08-16: V1.2 additive

`first_person` view + local pack install (non-breaking).

- PUT view accepts `first_person` with `sceneRef` (`walk` scene in FakeHost)
- `Scene.cameras[]` (`cameraId`, `x`, `z`, `yaw`)
- `POST /v1/marketplace/visual-packs/install-local` (`HostPort.installLocalPack`)
- Body: Visual Pack JSON (summary + appearance + scenes)
- `custom` stays reserved; no remote Dart eval

## 2026-08-16: V1.1 additive

Scenes + `schematic` / `top_down` views (non-breaking).

- `GET/PUT /v1/systems/{id}/scenes[/{sceneId}]`
- PUT view accepts `schematic` and `top_down` with `sceneRef`
- apply-pack Garden/Industrial changes the view (not only appearance)
- `first_person` / `custom` stay reserved

## 2026-08-16: V1 frozen

Presentation-only contract frozen.

- Version: **Host API V1**.
- Full `HostPort` ↔ REST/WS mapping.
- Documented JSON: System, ExposurePoint, Layout, Appearance, apply-pack,
  ViewPreset, VisualPack summary, Capabilities, commands, streams
  `point_updated` (with `visualState`), `system_status`, `appearance_updated`.
- No endpoints for rules / MQTT / Protocol V1 / Telegram.
- Reserved additive View/Scene fields; runtime = `cards`.
- Later breaking changes = V2.
