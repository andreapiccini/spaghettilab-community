# Hardware

This folder contains the editable KiCad source of the **Spaghetti LAB Backbone**,
the main board of the system.

```
hardware/
├── LICENSE            CERN-OHL-S-2.0 (full text)
├── NOTICE             copyright and attribution notice
└── backbone/          KiCad project (see backbone/README.md)
```

Other boards (Core, display, modules) and older Backbone revisions were removed
from the main branch to keep the tree readable. They are still available in the
Git history and in the existing branches and tags.

## What is tracked

Only the sources needed to study, modify and build the board: project,
schematic sheets, PCB, design rules, project-local symbols, footprints and 3D
models.

Generated manufacturing outputs are intentionally **not** tracked: `production/`
folders, Gerber and drill files, pick-and-place, BOM exports, netlists and
fabrication ZIP archives. Generate them from the KiCad sources when needed;
official manufacturing releases are maintained separately. The ignore rules do
not make anything already in the Git history confidential.

## Library policy

The schematic embeds every symbol it uses and the PCB embeds every placed
footprint, so the board opens even without the project libraries. The libraries
in `backbone/libraries/` are project-local and referenced with `${KIPRJMOD}`:
no global KiCad configuration is needed. Do not add vendor 3D models or global
workstation libraries without recording their origin and licence.

## Licence

The hardware design is licensed under the CERN Open Hardware Licence Version 2 –
Strongly Reciprocal (CERN-OHL-S-2.0). See [`LICENSE`](LICENSE) and
[`NOTICE`](NOTICE). Third-party library material is described in
[`backbone/libraries/README.md`](backbone/libraries/README.md).
