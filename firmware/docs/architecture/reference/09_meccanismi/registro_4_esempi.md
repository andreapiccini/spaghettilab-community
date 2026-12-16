---
tipo: architettura
livello: 9
area: [dispositivi]
aggiornato: 2026-12-11
tags: [architettura, area/dispositivi, firmware, meccanismi, registro, esempio]
---

# 9.3.4 · Registro dispositivi · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[registro_3_richieste]] · Avanti: [[canale_1_collegamento]]

## 1 · Aggiungere un sensore

```mermaid
sequenceDiagram
    participant F as Flow
    participant C as Canale Flow
    participant T as Scoperta e topologia
    participant R as Registro
    participant D as Driver
    F->>C: Topologia (nuovo sensore, id 12, su questa scheda)
    C->>T: applica
    T->>R: nuova voce locale
    R->>D: avvia driver
    D-->>R: prima lettura buona
    R->>R: stato pronto
    T-->>F: TopologyDiff: nessuna
```

## 2 · Scheda attesa ma assente all'avvio

```mermaid
sequenceDiagram
    participant T as Scoperta e topologia
    participant R as Registro
    participant P as Programma
    participant F as Flow
    T->>R: scheda B mancante
    R->>R: dispositivi di B non raggiungibili
    P->>R: leggi id 12 (su B)
    R-->>P: nessun valore, non raggiungibile
    T-->>F: TopologyDiff: B mancante
```

## 3 · Comando a un dispositivo remoto

```mermaid
sequenceDiagram
    participant P as Programma (A)
    participant RA as Registro A
    participant CAN as Ponte CAN
    participant RB as Registro B
    participant D as Driver (B)
    P->>RA: comando a id 7
    RA->>CAN: remoto, su B
    CAN->>RB: comando
    RB->>D: in coda
    D-->>RB: fatto
    RB-->>CAN: esito
    CAN-->>P: esito ok
```

## Collegamenti
- Blocchi: chi lo fa (cap. 4) — prima, per ripassare: [[esempio_temperatura_led]]
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_4_dispositivi]]

