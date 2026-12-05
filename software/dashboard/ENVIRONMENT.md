# Dashboard development environment (reproducible)

[README](README.md)

## Problem

After a clone, `flutter run` can fail because of a different SDK version, missing
dependencies or a mismatched toolchain. The environment must be **repeatable**, like
`software/node-red/` and `software/micro-flow-editor/`.

## Approach (two tracks)

| Track | Purpose | Required to contribute |
|---|---|---|
| **Docker + Compose** | `analyze`, `test`, `build web`, **web** dev with hot reload | Yes (CI gate) |
| **FVM** (Flutter Version Management) | Same Flutter SDK version outside Docker | Recommended for native mobile/desktop |

There is no official Google Docker image for Flutter; the de facto CI standard is the
**[Cirrus Labs `flutter` Docker images](https://github.com/cirruslabs/docker-images-flutter)**
(pinned tags, e.g. `3.32.8`). **FVM** is the most common community tool to pin the
SDK in the repository (`.fvm/fvm_config.json` + `.fvmrc`).

## What runs in Docker

```text
software/dashboard/
  Dockerfile              # pinned SDK, flutter pub get, CI target
  compose.yaml            # dev-web + ci services
  Makefile                # make ci | make dev-web | make shell
  .fvm/fvm_config.json    # same SDK version as the Dockerfile
  .tool-versions          # optional: mise/asdf flutter
```

### Compose services

| Service | Command | Use |
|---|---|---|
| `dashboard-ci` | `flutter analyze && flutter test` (+ web build) | Local and remote CI |
| `dashboard-dev-web` | `flutter run -d web-server` + restart on Dart file changes | Browser at `http://127.0.0.1:8080`. A page refresh is **not** enough if Flutter has not recompiled: wait for the `restarting flutter` log or run `make dev-web` again. |
| `mosquitto` | MQTT broker 1883 + WebSocket 9001 | Optional (`make broker`). Not used by `make ci`. |

The source is bind-mounted (as in micro-flow-editor); `pub-cache` lives in a named
volume so packages are not downloaded every time.

### Gate

From a clean checkout, **with Docker only**:

```sh
cd software/dashboard
docker compose run --rm dashboard-ci
```

must pass. Pinned SDK: **3.32.8** in `.fvmrc`, `.fvm/fvm_config.json` and
`FROM ghcr.io/cirruslabs/flutter:3.32.8`.

## What does not work (well) in Docker

| Target | Why |
|---|---|
| **iOS / Simulator** | Needs Xcode on macOS; cannot be built in a Linux container |
| **macOS desktop** | Needs a macOS host |
| **Android emulator** | Possible but fragile; not required |
| **Raspberry Pi kiosk** | ARM build on a CI host or a dedicated cross-compile |

For native iOS/Android, use the same SDK version via **FVM** and install the
prerequisites (Xcode, Android SDK). The **shared minimum gate** is still Docker
(analyze/test/web).

## Common alternatives

| Tool | Role |
|---|---|
| **FVM** | SDK pin in the repo: `fvm install && fvm flutter …` |
| **Dev Containers** (`.devcontainer/`) | Cursor/VS Code opens the repo with Flutter ready (optional) |
| **GitHub Actions `subosito/flutter-action`** | Cloud CI with pinned channel/version |
| **Melos** | `packages/*` monorepo with unified scripts (if it grows beyond `app/`) |

Dev Containers and Docker CI can share the same base Dockerfile.

## Consistency with the rest of the repository

| Project | Pattern |
|---|---|
| `node-red/` | `compose.yaml` + pinned image |
| `micro-flow-editor/` | `Dockerfile` + `compose.yaml` + `node_modules` volume |
| `dashboard/` | `Dockerfile` (Cirrus Flutter pin) + `compose.yaml` + FVM + `make ci` |

## Developer workflow

**UI / web only (recommended to start):**

```sh
docker compose up dashboard-dev-web
# browser → http://127.0.0.1:8080
```

**Native (phone / desktop OS)**, not run in the Docker gate:

```sh
cd software/dashboard/app
fvm flutter pub get
fvm flutter run -d macos   # or chrome / android if configured
```

iOS needs Xcode on the host; Android needs the Android SDK. Same **3.32.8** pin.

**Before pushing:**

```sh
make ci    # same as docker compose run dashboard-ci
```
