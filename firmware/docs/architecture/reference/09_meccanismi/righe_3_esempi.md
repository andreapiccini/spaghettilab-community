---
tipo: architettura
livello: 9
area: [righe]
aggiornato: 2026-12-11
tags: [architettura, area/righe, firmware, meccanismi, righe, esempio]
---

# 9.6.3 · Righe e matrice · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[righe_2_cambio]] · Avanti: [[sicurezza_1_modello]]

## 1 · Avvio di un programma con le sue righe

```mermaid
sequenceDiagram
    participant L as Caricatore
    participant GR as Gestore righe
    participant S as Supervisore
    participant LED as LED
    L->>GR: righe dichiarate: 1 alimentazione, 2 massa, 3 ingresso
    loop per ogni riga
        GR->>S: posso?
        S-->>GR: sì
        GR->>GR: libera, attendi, applica, rileggi
    end
    GR->>LED: colori
    GR-->>L: righe pronte
```

## 2 · Due piloti sulla stessa rete

```mermaid
sequenceDiagram
    participant P as Programma
    participant GR as Gestore righe
    P->>GR: riga 4 in rete con la linea A
    Note over GR: sulla linea A c'è già la riga 1 in alimentazione
    P->>GR: riga 4 in uscita
    GR-->>P: errore: rete con due piloti
```

## 3 · Riga che non si comporta come atteso

```mermaid
sequenceDiagram
    participant GR as Gestore righe
    participant LED as LED
    participant F as Flow
    GR->>GR: riga 6 a massa, rileggo: tensione alta
    GR->>GR: libera, stato guasto
    GR->>LED: arancio lampeggiante
    GR-->>F: Guasto: riga 6, valore letto
```

## Collegamenti
- Comportamento atteso: flussi (cap. 5) — prima, per ripassare: [[flussi_1_righe]]
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_1_righe]]

