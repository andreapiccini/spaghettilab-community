---
tipo: architettura
livello: 9
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, meccanismi, log, esempio]
---

# 9.11.3 · Log e diagnostica · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[log_2_salute]] · Avanti: [[debug_1_modello]]

## 1 · Crash e lettura della scatola nera

```mermaid
sequenceDiagram
    participant SA as Supervisore salute
    participant SN as Scatola nera
    participant MOD as Gestore modalità
    participant F as Flow
    SA->>SN: canale CAN senza segno di vita
    SA->>SA: righe libere, riavvio
    MOD->>SN: crash: copia in memoria permanente
    F->>MOD: ReadBlackBox
    MOD-->>F: ultimi record + causa
```

## 2 · Log mentre Flow è collegato

```mermaid
sequenceDiagram
    participant P as Protothread
    participant LG as Log
    participant F as Flow
    P->>LG: info, id 120, valore 23
    LG->>LG: anello + scatola nera
    LG-->>F: Log (record compatti)
    F->>F: id 120 → "temperatura letta: 23"
```

## Collegamenti
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_7_sistema]]

