---
tipo: architettura
livello: 9
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, meccanismi, debug, esempio]
---

# 9.12.3 · Debug · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[debug_2_breakpoint]] · Avanti: [[moc_scheda_backbone]]

## 1 · Breakpoint con condizione

```mermaid
sequenceDiagram
    participant F as Flow
    participant D as Controllo debug
    participant VM as VM
    F->>D: Breakpoint pt 2, posizione 140, condizione temperatura > 30
    D-->>F: id 5
    VM->>D: posizione 140
    D->>D: condizione vera
    D-->>F: StoppedAt: pt 2, posizione 140, id 5
    F->>D: ReadVariables pt 2
    D-->>F: valori
    F->>D: Passo
    D-->>F: StoppedAt: posizione 141
    F->>D: Continua
```

## 2 · Watchpoint che avvia una cattura

```mermaid
sequenceDiagram
    participant B as Bus interno
    participant D as Controllo debug
    participant M as Misuratore
    participant F as Flow
    B->>D: corrente oltre 200 mA
    D->>M: trigger
    M-->>F: Campioni prima e dopo
    D-->>F: solo log: watchpoint scattato
```

## Collegamenti
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_5_esecuzione]]

