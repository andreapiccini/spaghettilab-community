---
tipo: architettura
livello: 9
area: [sicurezza, righe]
aggiornato: 2026-12-11
tags: [architettura, area/sicurezza, area/righe, firmware, meccanismi, sicurezza, esempio]
---

# 9.7.3 · Supervisore di sicurezza · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[sicurezza_2_intervento]] · Avanti: [[misura_1_modello]]

## 1 · Corto sulla breadboard

```mermaid
sequenceDiagram
    participant HW as Misura corrente
    participant BSP as BSP
    participant S as Supervisore
    participant GR as Gestore righe
    participant F as Flow
    HW->>BSP: allarme
    BSP->>BSP: stacca l'uscita
    BSP-->>S: allarme avvenuto
    S->>GR: righe bloccate
    S-->>F: Guasto (uscita, corrente misurata)
    F->>S: ripartenza (dopo aver tolto il corto)
    S->>S: corrente sotto la soglia
    S->>GR: sblocca
```

## 2 · Il programma chiede una combinazione vietata

```mermaid
sequenceDiagram
    participant P as Programma
    participant GR as Gestore righe
    participant S as Supervisore
    P->>GR: riga 3 a VCC
    GR->>S: posso?
    S-->>GR: no: riga 3 già a GND
    GR-->>P: errore "combinazione vietata"
```

## 3 · Sovraccarico lento

```mermaid
sequenceDiagram
    participant S as Supervisore
    participant B as Bus interno
    participant GR as Gestore righe
    Note over S: corrente sale piano
    S->>B: evento avviso
    Note over S: oltre l'intervento per il tempo minimo
    S->>GR: stacca e blocca
    S->>B: evento intervento
```

## Collegamenti
- Comportamento atteso: flussi (cap. 5) — prima, per ripassare: [[flussi_2_sicurezza]]
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_2_sicurezza]]

