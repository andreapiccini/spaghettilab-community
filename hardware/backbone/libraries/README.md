# Backbone project libraries

Project-local KiCad libraries used by the Backbone. They contain only the
symbols, footprints and 3D models that the board actually uses.

| Folder | Content |
|---|---|
| `symbols/` | Spaghetti LAB symbols and converted vendor symbols |
| `footprints/` | `SpaghettiLAB`, `LCSC_Ports`, `ESP32Module`, `ExpansionCAN` |
| `3dmodels/` | STEP/VRML models referenced by the footprints and the PCB |

Standard passives and connectors use the 3D models shipped with KiCad
(`${KICAD10_3DMODEL_DIR}`), which are not copied here.

## Origin and licences

- Original Spaghetti LAB symbols and footprints: CERN-OHL-S-2.0, like the rest
  of the hardware.
- Symbols, footprints and 3D models marked LCSC/EasyEDA were converted from the
  JLCEDA/EasyEDA official library (https://easyeda.com/) with `easyeda2kicad`.
- `ESP32Module:ESP32-S3-MINI-1_Backbone` is derived from the KiCad library land
  pattern `RF_Module:ESP32-S2-MINI-1`; other parts derived from the KiCad
  libraries follow [`LICENSE-KICAD-LIBRARIES.md`](LICENSE-KICAD-LIBRARIES.md)
  (CC-BY-SA 4.0 with the KiCad design exception).
