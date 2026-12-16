---
tipo: architettura
livello: 9
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, meccanismi, caricatore, esempio]
---

# 9.5.3 · Caricatore · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[caricatore_2_cambio]] · Avanti: [[righe_1_modello]]

## 1 · Caricamento riuscito

```mermaid
sequenceDiagram
    participant F as Flow
    participant L as Caricatore
    participant SC as Scheduler
    participant GR as Gestore righe
    F->>L: LoadBegin, pezzi, LoadEnd
    L->>L: verifica ok
    L-->>F: Esito ok (pronto)
    F->>L: Avvia
    L->>SC: ferma a fine turno
    L->>GR: righe sicure, poi righe del nuovo
    L->>SC: avvia nuovo
    Note over L: tempo di prova senza errori
    L-->>F: Stato: in esecuzione
```

## 2 · Il nuovo programma cade subito

```mermaid
sequenceDiagram
    participant L as Caricatore
    participant SC as Scheduler
    participant GR as Gestore righe
    participant F as Flow
    L->>SC: avvia nuovo
    SC-->>L: errore della VM nel tempo di prova
    L->>SC: ferma
    L->>GR: righe sicure
    L->>SC: avvia precedente
    L-->>F: Esito errore, posizione e motivo
```

## 3 · USB staccata a metà caricamento

```mermaid
sequenceDiagram
    participant F as Flow
    participant L as Caricatore
    F->>L: pezzi 1…20
    Note over F,L: USB staccata
    L->>L: annulla, slot nuovo scartato
    Note over L: il programma attivo continua
```

## 4 · Eliminare il programma

```mermaid
sequenceDiagram
    participant F as Flow
    participant L as Caricatore
    participant SC as Scheduler
    participant GR as Gestore righe
    participant MOD as Gestore modalità
    F->>L: Elimina (confermato)
    L->>SC: ferma a fine turno
    L->>GR: righe libere
    L->>L: togli segnali e registro, cancella i due slot
    L->>MOD: nessun programma
    MOD->>GR: LED arcobaleno
    L-->>F: Esito ok, modalità Idle
```

## Collegamenti
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_5_esecuzione]]

