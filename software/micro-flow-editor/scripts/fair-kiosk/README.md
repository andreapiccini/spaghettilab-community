# Maker Faire kiosk: survey and demo on the Raspberry Pi

The kiosk software lives on the `pi-demo` branch. Installing it does not change
commits, firmware, hardware configuration or projects. Chromium uses the existing
profile and opens the demo and a single survey in full screen; Italian is the
initial language.

## Commands from the Mac

From `software/micro-flow-editor`:

```sh
sh scripts/fair-kiosk/remote.sh italiano      # Italian survey
sh scripts/fair-kiosk/remote.sh inglese       # English survey
sh scripts/fair-kiosk/remote.sh demo
sh scripts/fair-kiosk/remote.sh questionario  # back to the survey
sh scripts/fair-kiosk/remote.sh stato         # status
```

`italiano` and `inglese` select the language. Changing language replaces the
current survey, so do it before the visitor starts answering. `demo` only switches
to the demo tab and does not start the hardware. `questionario` returns to the same
open page without changing its URL, answers or position. Commands confirm that the
tab was activated, not that the Google services loaded, which needs Internet.

## Demo baseline and next visitor

1. Show the demo, open the project you want and configure it.
2. Run `sh scripts/fair-kiosk/remote.sh salva-base` once, or whenever you want to
   change the baseline on purpose. It saves the open project and a separate initial
   copy, including blocks, wires, modules and settings.
3. Run `sh scripts/fair-kiosk/remote.sh ripristina` between two visitors. It first
   confirms Stop on the connected Backbones, then restores the project and opens a
   new survey in the selected language. If Stop fails, it neither restores the
   project nor replaces the survey. It also keeps a copy of the previous project in
   `spaghettilab.fair.previous.v1`.
4. Start and upload the program with the normal app controls.

`stop` uses the same Flow stop as the app and keeps the project on screen. Restoring
never reinstalls firmware or runs a Git pull or reset; to keep the approved version
during the fair, do not update the repository. At boot, `?fair=1` prepares an empty
canvas and shows the Italian survey. The baseline's modules and hardware settings
remain available, without loading blocks or wires. `ripristina` explicitly reopens
the saved baseline.

Use the Forms without a personal Google account signed in on the kiosk, and check
the draft-saving settings of both Forms before the fair. The controller never fills
in, reads or submits answers and never presses Submit. Closing the browser,
rebooting the Raspberry Pi or changing language while a visitor is answering can
lose the survey session.

## Installation

On the Raspberry Pi, with Chromium and the app already set up:

```sh
cd ~/spaghettilab-community/software/micro-flow-editor
sh scripts/fair-kiosk/install.sh
```

It installs a systemd **user** service, a Chromium extension and the
`~/.local/bin/spaghettilab-fiera` command. The controller only listens on
`127.0.0.1:8767`, uses a local token and does not take the Backbones' USB port. It
needs no new Python dependencies. The service must be reachable before you send
commands.

The installer does not restart the browser, so save open projects first. After the
restart the extension is loaded by the `microflow-kiosk` launcher. The previous
launcher is kept as `~/.local/bin/microflow-kiosk.before-fair`.

To disable it, restore that launcher and run:

```sh
systemctl --user disable --now spaghettilab-kiosk.service
```

## Showing the dashboard too

```sh
sh scripts/fair-kiosk/remote.sh dashboard
sh scripts/fair-kiosk/remote.sh demo
```

`dashboard` starts, on demand, a static server on `127.0.0.1:8080` inside the same
small Python kiosk process and opens a Chromium tab. It does not start Docker,
Flutter, MQTT or Backbone connections. It shows the existing dashboard with FakeHost
and simulated data, skipping login only in this presentation build.

`demo` returns to the canvas without reloading it, closes the dashboard tab and
stops the static server. Switching to a survey also releases the dashboard. If the
tab switch fails, the dashboard stays available; `stato` reports whether the server
is running. The dashboard restarts from demo data each time it is opened: changes
made during the presentation are not kept.

To prepare or update the build, **on the development computer**:

```sh
cd software/dashboard
sh scripts/build-fair-web.sh
```

Copy the contents of `app/build/web/` to
`~/.local/share/spaghettilab-kiosk/dashboard-web/` on the Raspberry Pi.
