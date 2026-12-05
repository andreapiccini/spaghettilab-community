# Spaghetti LAB Dashboard

The graphical face of the product: it presents what already works underneath
(firmware, Flow, Node-RED). Themes, animations and **extensible views** (cards,
schematic, custom packs) from the marketplace or from developers.

## Scope

| Does | Does not |
|---|---|
| Flutter presentation engine | Automations / Telegram / rules |
| Appearance, brand, animations | Processing / Config deploy |
| Pluggable ViewMode (cards, schematic) | Dashboard API in the firmware |
| Signed Visual Pack store + local SDK | Remote Dart eval / marketplace payments |
| Manual commands on exposed points | |

## Documentation

| Doc | Content |
|---|---|
| [DASHBOARD_ARCHITECTURE.md](DASHBOARD_ARCHITECTURE.md) | Boundaries and product |
| [design/VIEW_MODES.md](design/VIEW_MODES.md) | Views, Scenes, Visual Packs |
| [design/THEMING.md](design/THEMING.md) | Appearance and packs |
| [HOST_API.md](HOST_API.md) | Host contract |
| [sdk/](sdk/README.md) | Local Visual Pack JSON |

## Reproducible environment

After cloning, do **not** rely on the Flutter installed on your computer:

```sh
cd software/dashboard
make ci          # analyze + test + web build in Docker
make dev-web     # UI hot reload in the browser → http://127.0.0.1:8080
make broker      # local Mosquitto 1883 + WebSocket 9001 (optional)
```

SDK pin: **Flutter 3.32.8** via FVM (`.fvmrc`) and the image
`ghcr.io/cirruslabs/flutter:3.32.8`. Details, iOS/macOS limits in containers and Dev
Containers: [ENVIRONMENT.md](ENVIRONMENT.md).

## 5-minute demo

1. `make dev-web` → http://127.0.0.1:8080
2. Canvas: temperature gauge, pump stopped → toggle **Running**
3. Tap a card → detail + host history
4. **Appearance**: swatch / background / motion, live preview
5. **Packs** → apply **Garden** (confirm) → green accent
6. **Edit** → add the **Brightness** widget

MQTT Core (optional): `make broker`, then Host → Add system with
`mqtt://127.0.0.1:1883/v1/cores/<id>` (on the web: WebSocket `127.0.0.1:9001`).
Cloud host: `cloud://loopback` (in-process HOST_API JSON) or `https://…/v1`.
**Live Core** is still the loopback MQTT simulator.

## Lightweight presentation on the Raspberry Pi

`sh scripts/build-fair-web.sh` builds `lib/main_fair.dart` in release mode with the
same UI and `FakeHost`, without login or a live host. Web assets are local and no
PWA cache is enabled. The normal `lib/main.dart` app is unchanged. On the Raspberry
Pi only the files generated in `app/build/web` are served, using the kiosk
[`dashboard` and `demo` commands](../micro-flow-editor/scripts/fair-kiosk/README.md).
