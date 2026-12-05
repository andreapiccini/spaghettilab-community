# dashboard_domain

Pure Dart: exposed points, cards layout, appearance, ViewPreset, Visual Pack, `HostPort`.

**No automations**: no Rules, MQTT, Node-RED or Protocol V1.
**Extensible views**: `ViewModeKind` and `Scene` (product: cards / schematic).
Flutter renderers (`ViewRendererRegistry`) live in the app, not here: register a new
`ViewRenderer` in `createBuiltinRegistry()` without touching the domain.

Does not import `package:flutter`. HTTP contract: [`HOST_API.md`](../../HOST_API.md) **V1.9**.
Local pack SDK: [`sdk/README.md`](../../sdk/README.md). Store: Ed25519-signed packs (`installStorePack`).
