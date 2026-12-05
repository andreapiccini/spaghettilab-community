# View modes, Scenes and Visual Packs

[Architecture](../DASHBOARD_ARCHITECTURE.md) ·
[Theming](THEMING.md) ·
[Host API](../HOST_API.md)

## Why they exist

The dashboard is not a second Node-RED: it is a **pluggable graphics engine** that
connects `ExposurePoint`s to views that can be downloaded or written by developers.

```text
Developers / marketplace
  └── Visual Pack (theme + scenes + renderer + assets + animations)
            │
            ▼
Flutter runtime
  └── active ViewMode → Renderer → binding to live ExposurePoints
```

## Concepts

### ViewMode (kind of view)

How you look at the system. Built-in kinds (extensible):

| `kind` | Description | Complexity |
|---|---|---|
| `cards` | Icons, gauges, grid (default) | Low |
| `schematic` | Machine / turbine / stylised P&ID schematic | Medium |
| `top_down` | Top-down plan (greenhouse, pots, positions) | Medium |
| `first_person` | Stylised immersive view "inside" the scene | High |
| `custom` | Renderer provided by a Visual Pack | Variable |

### Scene

An abstract space, independent of the view:

```text
Scene
  sceneId, name
  nodes[]
    nodeId, assetRef, label?
    transform { x, y, z?, rotation?, scale? }
    bindPointId?          ← ExposurePoint
    hotspots[]?           ← tap zones (first_person / top_down)
  edges[]?                ← for schematic (pipes, links)
  cameras[]?              ← for first_person
```

The same Scene can be shown as `top_down` and `first_person` if the pack supports it.

### Renderer (plugin)

Runtime interface (conceptual):

```text
ViewRenderer
  kind: ViewModeKind
  build(context, scene, appearance, pointValues) → Widget
  hitTest? / onCommand?
```

- **Built-in**: `CardsRenderer` in the core app.
- **Pack**: Dart code declared in the Visual Pack, loaded according to the sandbox
  policy (precompiled AOT plugins or asset-driven packs, no arbitrary dynamic
  code; see Security).

### Visual Pack (marketplace / developer unit)

Replaces and extends the plain `ThemePack`:

```text
VisualPack
  packId, name, author, version, license
  previewImages[]
  appearance?: DashboardAppearance
  scenes[]?: Scene
  defaultViewMode: ViewModeKind
  supportedViewModes[]
  assets[]                 ← images, SVG, Rive, Lottie, mesh refs
  renderer:
    type: builtin | asset_driven | dart_plugin
    entry?: "package:my_greenhouse_view/greenhouse_renderer.dart"
  requiredCapabilities[]   ← animations, immersive3d, schematic, …
  minHostApiVersion
```

**Two ways to create packs:**

| Channel | Who | How |
|---|---|---|
| **Marketplace** | Anyone | Download and apply curated or community packs |
| **Developer** | Programmers | Write a Visual Pack (manifest + assets ± Dart plugin) and publish it or install it locally |

Non-programmers choose a view, apply a pack and place widgets on the scene (limited
editor). Programmers create new views and animations.

## Safe data binding

A pack never talks to MQTT or Node-RED. It only declares:

```text
bind: node.pot_3 → pointId "greenhouse.pot_3.humidity"
visualStateMap: { dry → "asset/wilt", ok → "asset/happy" }
```

The runtime resolves live values from the host. If a `pointId` is not exposed, the
node shows empty/offline; it never invents data.

## Pack security and loading

Flutter cannot safely run arbitrary Dart downloaded at runtime on every platform.
Policy:

1. **Asset-driven** packs (Scene JSON + Rive/Lottie/SVG) with a **built-in**
   renderer selected by `kind`: safe and installable from the marketplace.
2. Dart plugins as **signed packages** installed with the app or through an update
   channel (store / edge sideload), never remote eval.
3. **Never**: Node-RED code or host scripts executed by the UI.

## Examples

| Pack | ViewModes | Effect |
|---|---|---|
| `cards-minimal` | cards | Tiles and icons |
| `greenhouse-plan` | top_down | Top-down greenhouse with movable pots |
| `greenhouse-walk` | first_person | Stylised walk among the pots |
| `turbine-schematic` | schematic | Turbine schematic with values on the nodes |
| `brand-acme-kiosk` | cards + schematic | Custom theme + logo |

## Relation with appearance

Appearance is the global skin (colours, brand). A Visual Pack defines **how** and
**where** points are drawn. They combine: Greenhouse pack + ACME brand.
