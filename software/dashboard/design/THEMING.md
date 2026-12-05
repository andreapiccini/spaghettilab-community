# Dashboard theming and Visual Packs

[Design tokens](DESIGN_TOKENS.md) ·
[View modes](VIEW_MODES.md) ·
[Architecture](../DASHBOARD_ARCHITECTURE.md)

## Purpose

The dashboard is not a fixed template. Each installation can have its own look and
**kind of view**: maker cards, industrial schematic, greenhouse plan, branded kiosk.

## Customisation levels

| Level | Controls |
|---|---|
| **Theme / Appearance** | Colours, typography, background, brand |
| **Cards layout** | Widget grid, pages, menu |
| **Widget visuals + animations** | gauge, animated Rive/Lottie, states |
| **ViewMode** | cards / schematic / top_down / first_person / custom |
| **Scene** | Nodes, positions, edges, cameras, point binding |
| **Visual Pack** | Bundle of appearance + scenes + assets + renderer |
| **Marketplace** | Pack catalog |
| **Developer SDK** | Pack creation for programmers |

## Appearance

Overrides on `DESIGN_TOKENS.md`:

```text
colors.*, type.display.scale, radius.*
animationProfile (subtle | standard | rich)
background { solid | gradient | imageRef }
brand.logoRef?, menuStyle
```

Live preview: `PUT appearance` → `appearance_updated` stream.

## Widgets and animations (cards)

| `visualHint` | Behaviour |
|---|---|
| `gauge` / `value` / `switch` / `button` / `status` / `sparkline` | Built-in |
| `animated` | Lottie/Rive asset per `visualStates` (idle/running/fault) |

The dashboard does **not** decide when the pump runs: it reads `visualState` from the host.

## Visual Pack (extension unit)

A pack can contain only a theme **or** a theme + scenes + view modes:

```text
VisualPack
  packId, name, author, version
  appearance?
  scenes[]?
  defaultViewMode, supportedViewModes[]
  assets[]
  renderer: { type: builtin | asset_driven | dart_plugin, … }
  requiredCapabilities[]
```

### Two ways to create packs

1. **Marketplace**: download and apply (end users).
2. **Developer**: write a pack (manifest + assets ± plugin) and publish it or install
   it on an edge/org host. Contract and sandbox: `VIEW_MODES.md`, Security section.

## White label

Logo, locked palette (`capabilities.whiteLabel`), pack preinstalled on the edge host.
Appearance is read-only where `brandLocked: true`.

## What it does not do

- Automations, Telegram, Node-RED
- Hide points that are not exposed (security is the host's job)
- Run arbitrary code that is not signed by the marketplace/SDK
