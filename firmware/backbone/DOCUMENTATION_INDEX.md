# Documentation index and reading order

[← README](README.md) · [Technical file map](FILE_MAP.md) ·
Roadmap

This is the single entry point for the Spaghetti LAB firmware documentation. You do
not need to read every Markdown file before starting: choose the path that matches your
current work and follow its links in order.

## First reading: understanding the project

For a complete introduction, use this order:

1. [Firmware README](README.md) — prepare the environment, build, flash, and console.
2. [Architecture](ARCHITECTURE.md) — understand owners, boundaries, and the flow
   Port → Module → Runtime → Communication.
3. [Protocol V1 freeze](PROTOCOL_V1.md) — machine contract for Node-RED / SDK / CLI.
4. [Connectivity and resource contract](CONNECTIVITY_AND_RESOURCE_CONTRACT.md) — learn
   about RAM profiles, BLE, on-demand Wi-Fi, TLS, and service lifecycles.
   Core V1 radio images and SRAM lessons:
   Diary — ESP32-C3 SRAM.
4. [Update hardware contract](UPDATE_HARDWARE_CONTRACT.md) — separate the Maintenance
   Link, board pins, MCUboot, OTA, and recovery.
5. V1 platform closure — shows the
   result necessary before the main work in Node-RED.
6. [Practical extension guide](EXTENDING_SPAGHETTI_LAB.md) — learn how to add Modules,
   Cores, and configurations without breaking the architecture.
7. [Firmware implementation guide](FIRMWARE_IMPLEMENTATION_GUIDE.md) — follow the
   required API, ownership, lifetime, memory, threading, error, logging, and C-style rules.
8. [Technical file map](FILE_MAP.md) — indicates the subset of files to be opened for
   a concrete change.
9. Roadmap index — see status, dependencies, and the next task.

If you are starting to program, after step 9 just open the task as indicated
as next by the roadmap. Do not read all future tasks as if they already described the
current code: every checklist distinguishes implemented work from planned work.

## Daily path: implement a task

For each task always use this reduced order:

1. the current `roadmap/<phase>/TASK-*.md` file;
2. [Architecture](ARCHITECTURE.md), to identify the correct owner;
3. [Implementation Guide](FIRMWARE_IMPLEMENTATION_GUIDE.md), to write the
   contract correctly;
4. the README of the component listed below in this index;
5. its header under `include/spaghetti/`;
6. `.c` implementation only when the task requires you to change it;
7. [Validator](VALIDATOR.md), if it reports a finding;
8. Problem and decision journal, if builds,
   consoles, networking, TLS, memory, or updates behave unexpectedly.

For a new API, worker, queue, or shared object, also use the
[firmware templates](templates/firmware/README.md) and complete the change contract first.

## Route: add a Module

Read in this order:

1. [Extension Guide](EXTENDING_SPAGHETTI_LAB.md), Module path.
2. [Common Module Driver rules](spaghetti_modules/README.md).
3. [Public APIs](include/spaghetti/README.md), then `port.h`, `module.h`, and
   `module_driver.h` indicated by the guide.
4. [Port](subsys/port/README.md).
5. [Driver Registry](subsys/driver_registry/README.md).
6. [Module Manager](subsys/module_manager/README.md).
7. [Config](subsys/config/README.md).
8. [Data](subsys/data/README.md) and [Runtime](subsys/runtime/README.md).
9. The concrete examples available: INA219 and
   [Relay](spaghetti_modules/relay/README.md).
10. [Firmware templates](templates/firmware/README.md).

A Port can contain multiple runtime Modules. Do not add a removable sensor to
Devicetree: Devicetree describes the controller and physical Port present on the Core;
Config describes the connected Module and its endpoint.

## Route: Add a Core or a board

Read in this order:

1. [Extension Guide](EXTENDING_SPAGHETTI_LAB.md), Core path.
2. [Board support](boards/spaghettilab/README.md).
3. [Spaghetti Devicetree bindings](dts/bindings/spaghetti/README.md).
4. [Port](subsys/port/README.md).
5. [Connectivity and Resource Contract](CONNECTIVITY_AND_RESOURCE_CONTRACT.md).
6. [Update hardware contract](UPDATE_HARDWARE_CONTRACT.md).
7. [Firmware templates](templates/firmware/README.md), particularly board YAML, DTS, and
   defconfig.
8. Hardware reminder, before declaring pins,
   rails, flash, radios, or watchdogs verified.

Devicetree contains only schematic and datasheet derivatives. Always check the
result generated in `build/app/zephyr/zephyr.dts`; do not change it directly.

## Route: Node-RED and host applications

Before creating Node-RED flows or nodes, read:

1. V1 platform closure.
2. Machine Protocol V1.
3. MQTT for Node-RED.
4. Gateway BLE.
5. Host SDK and Node-RED contract.
6. Developer tools.
7. Platform finalization.

The `spaghetti-core` node has connection, credentials and catalog. One Config
Coordinator performs read/merge/validate/apply; Module nodes produce fragments and do
not send competing snapshots. Hardware, real-time, safe-state, and offline behavior
remain in Zephyr firmware and are exposed as cataloged operations.

## References of architecture in order of dependence

Open these documents when the task enters its component:

1. [Core](subsys/core/README.md) — order of boot and composition of the engine.
2. [Port](subsys/port/README.md) — static hardware and board-independent access.
3. [Driver Registry](subsys/driver_registry/README.md) — lookup of Module types.
4. [Module Manager](subsys/module_manager/README.md) — instances and lifecycle runtime.
5. [Config](subsys/config/README.md) — desired state, validation, apply, and rollback.
6. [Storage](subsys/services/storage/README.md) — bounded and versioned persistence.
7. [Data](subsys/data/README.md) — copyable records and distribution.
8. [Runtime](subsys/runtime/README.md) — schedule, worker and local rules.
9. [Discovery](subsys/discovery/README.md) — candidates; Discovery proposes, Config decides.
10. [Communication](subsys/communication/README.md) — requests independent of
    transport (USB Protocol V1 on Serial/JTAG; Safari uses
    [host tools](tools/README.md) `make usb-bridge`).
11. [Power](subsys/power/README.md) — physically controllable electrical resources.
12. [Optional services](subsys/services/README.md) — common backend rules.

Service references:

- [Timer](subsys/services/timer/README.md)
- [Wi-Fi profiles](subsys/services/wifi_profiles/README.md)
- [MQTT](subsys/services/mqtt/README.md)
- [Update](subsys/services/update/README.md)
- [OTA](subsys/services/ota/README.md)
- [SLUP field update](subsys/services/ota/SLUP.md)
- [Maintenance Link](subsys/services/maintenance_link/README.md)

## Complete roadmap in order

Each link opens a phase README; from there, open its task. The authoritative status
remains in the roadmap index.

### Foundation and current engine

1. 000 — Baseline
2. 010 — Core
3. 020 — Board and I2C
4. 030 — Port
5. 040 — Vertical slice INA219
6. 050 — Module and Module Driver
7. 060 — Driver Registry
8. 070 — Module Manager
9. 080 — INA219 runtime
10. 090 — Config
11. 100 — Storage
12. 110 — Data and zbus
13. 120 — Runtime V0
14. 130 — Relay and Runtime V1
15. 140 — Communication Shell
16. 150 — CBOR
17. 160 — Initial MQTT
18. 165 — Secure Wi-Fi
19. 170 — Discovery
20. 180 — Multiple Cores
21. 190 — Power
22. 200 — Engine
23. 210 — Cleaning and qualification

### Boot, maintenance and update

1. 220 — Maintenance Link contract
2. 230 — MCUboot and A/B
3. 240 — Update Coordinator
4. 250 — Safe boot
5. 260 — Maintenance UART
6. 270 — OTA Wi-Fi
7. 280 — Remote console
8. 290 — Update qualification

For the reasoning behind these phases, also read the
OTA and maintenance plan. Tests and results
are in [verification/update](verification/update/README.md) and its
[Qualification Report](verification/update/QUALIFICATION_REPORT.md).

### V1 platform closure

1. 291 — Resource profiles
2. 292 — Connectivity Manager
3. 293 — Workspace TLS
4. 294 — Service lifecycle
5. 295 — Low-energy power
6. 296 — Health supervisor and watchdog
7. 300 — Port and transport V1
8. 310 — Schemes and values V1
9. 320 — Module Driver V2
10. 325 — Declarative device profiles
11. 330 — Config and wire V2
12. 340 — Data, Runtime and V2 rules
13. 342 — Declarative processing blocks
14. 345 — Record delivery
15. 348 — Capability Packs and resources
16. 350 — Discovery multi-provider
17. 355 — Identity, security and reset
18. 360 — Communication Protocol V1
19. 365 — BLE protocol
20. 366 — OTA BLE
21. 367 — Handover BLE/Wi-Fi
22. 370 — MQTT and Node-RED
23. 375 — Gateway BLE Node-RED
24. 378 — Host SDK and Node-RED contract
25. 380 — Developer tools
26. 385 — Developer handbook
27. 390 — V1 platform finalization
28. 391 — Device Profile remote validation
29. 392 — Flash/RAM on GET_RESOURCES
30. 393 — Device Profile Port transports (1-Wire)

Phases 210 and 290 remain partially open when they require unavailable hardware. Phase
390 distinguishes the software platform freeze from the production hardware release.

## Migration, decisions and historical documents

Read them when you need to understand why there is a choice, not as the first tutorial:

- 1:N Port-to-Module migration — replaces the
  obsolete “one Port, one Module” assumption.
- Secure Wi-Fi change contract
- Change contract Engine
- Change contract MCUboot
- Change contract Update Coordinator
- Safe-boot change contract
- Change contract Maintenance UART
- Change contract OTA Wi-Fi
- Remote-console change contract
- [Retired implementation roadmap](IMPLEMENTATION_ROADMAP.md) — historical document;
  do not use it to implement current firmware.

## Diagnosis, hardware and release

Use this order when something does not work or before a release:

1. Diary problems, solutions and decisions.
2. [Validator](VALIDATOR.md).
3. [File map](FILE_MAP.md), if the responsible owner is unclear.
4. Hardware reminder and finalization.
5. [Update qualification](verification/update/README.md).
6. [Third-party notices](THIRD_PARTY_NOTICES.md), before distribution.

Files under `build/` are generated. Inspect them only to answer a precise diagnostic
question, using the table in [FILE_MAP.md](FILE_MAP.md); do not modify them or treat
them as authoritative documentation.

## Rule to maintain this index

When you add a Markdown introducing a new contract, component or route:

1. link it from its owner's README;
2. add it to [FILE_MAP.md](FILE_MAP.md) if you change what a developer needs to open;
3. add it here if the general order of reading changes;
4. add a phase to roadmap/README.md if it is executable work;
5. verify links and conventions with `./validator`.
