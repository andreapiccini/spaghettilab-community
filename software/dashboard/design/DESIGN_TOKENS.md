# Dashboard design tokens

Living document: values can still be refined. Screens must reference **only** the
tokens listed here.

## Principles

- Light studio style (host editor / Flow); dark for kiosk and packs.
- Few semantic colours; glass, shadow and a uniform radius (`radius.lg` on every corner).
- Readable from a distance.

## Colours

| Token | Use | Dark | Light |
|---|---|---|---|
| `color.bg.app` | App background | `#0F1114` | `#F5F6F7` |
| `color.bg.surface` | Cards, panels | `#1A1D23` | `#FFFFFF` |
| `color.bg.elevated` | Modals, sheets | `#242830` | `#F8F9FC` |
| `color.text.primary` | Titles, values | `#F4F5F7` | `#14171F` |
| `color.text.secondary` | Labels, hints | `#9AA3B2` | `#4B4F58` |
| `color.accent` | Actions, nodes | `#3F77DA` | `#3F77DA` |
| `color.ok` | Normal state | `#1F9D55` | `#1F9D55` |
| `color.warn` | Warning | `#B36B00` | `#B36B00` |
| `color.error` | Error, alarm | `#D6373D` | `#D6373D` |
| `color.offline` | Disconnected | `#8A8F99` | `#8A8F99` |
| `color.border` | Separators | `#2E3440` | `#E1E4EB` |

## Typography

| Token | Use | Spec |
|---|---|---|
| `type.display` | Large widget value | 48sp, w600 |
| `type.heading` | Screen title | 22sp, w600 |
| `type.title` | Card title | 16sp, w600 |
| `type.body` | Body text | 14sp, w400 |
| `type.caption` | Timestamp, unit | 12sp, w400 |

Font: Flutter system default (`Roboto` / `SF Pro`); no custom font.

## Spacing and radius

| Token | Value |
|---|---|
| `space.xs` | 4 |
| `space.sm` | 8 |
| `space.md` | 16 |
| `space.lg` | 24 |
| `space.xl` | 32 |
| `radius.sm` | 8 |
| `radius.md` | 12 |
| `radius.lg` | 28 | cards, chips, buttons |
| `radius.mark` | 28 | alias of `radius.lg` |

## Layout

| Token | Value | Use |
|---|---|---|
| `layout.maxContentWidth` | 1200 | Desktop/web |
| `layout.grid.gutter` | 16 | Canvas widgets |
| `layout.touch.min` | 48 | Minimum tap target (kiosk) |
| `layout.appBar.height` | 56 | Top bar |

## Motion

| Token | Value | Use |
|---|---|---|
| `motion.fast` | 150ms | Hover, toggle |
| `motion.normal` | 250ms | Page transitions |
| `motion.curve` | `easeOutCubic` | Default |

## Widget types

| `visualHint` | UI control |
|---|---|
| `gauge` | Arc or bar + animated numeric value |
| `value` | Number + unit, transition on change |
| `switch` | On/off toggle with motion |
| `button` | Single command |
| `status` | Colour pill + label; pulses on alarm |
| `animated` | Visual state (e.g. pump idle/running), see `THEMING.md` |
| `sparkline` | Mini chart (host data) |

Per-system overrides: see [THEMING.md](THEMING.md).
