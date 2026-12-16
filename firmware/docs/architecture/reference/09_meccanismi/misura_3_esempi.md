---
tipo: architettura
livello: 9
area: [misura]
aggiornato: 2026-12-11
tags: [architettura, area/misura, firmware, meccanismi, misura, esempio]
---

# 9.8.3 · Misura e generatore · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[misura_2_cattura]] · Avanti: [[avvio_1_modalita]]

## 1 · Oscilloscopio in Flow

```mermaid
sequenceDiagram
    participant F as Flow
    participant M as Misuratore
    participant HAL as HAL
    F->>M: Cattura riga 3, trigger fronte di salita
    M->>HAL: campiona in anello
    HAL-->>M: trigger
    M->>HAL: ferma dopo la quota
    M-->>F: Campioni a blocchi
```

## 2 · Programma che legge una tensione

```mermaid
sequenceDiagram
    participant P as Programma
    participant M as Misuratore
    P->>M: tensione riga 5
    M->>M: prenota, leggi, libera
    M-->>P: 1,82 V
```

## 3 · Risorsa occupata

```mermaid
sequenceDiagram
    participant F as Flow
    participant P as Programma
    participant M as Misuratore
    F->>M: Cattura (risorsa prenotata)
    P->>M: frequenza riga 2
    M-->>P: errore: occupata
    Note over P: il programma riprova più tardi
```

## Collegamenti
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_3_misura]]

