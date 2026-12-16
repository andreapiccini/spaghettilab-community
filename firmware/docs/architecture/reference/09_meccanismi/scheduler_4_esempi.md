---
tipo: architettura
livello: 9
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, meccanismi, scheduler, esempio]
---

# 9.2.4 · Scheduler · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[scheduler_3_attese]] · Avanti: [[registro_1_modello]]

Tre casi che mostrano scheduler, attese e cessione insieme.

## 1 · LED che lampeggia + lettura di un sensore

Protothread A: LED ogni 500 ms. Protothread B: legge un sensore su bus ogni secondo.

```mermaid
sequenceDiagram
    participant SC as Scheduler
    participant A as Protothread A
    participant B as Protothread B
    participant HAL as HAL bus
    SC->>A: turno
    A->>A: cambia LED, svegliami a T+500 ms
    A-->>SC: in attesa (ora)
    SC->>B: turno
    B->>HAL: avvia transazione
    B-->>SC: in attesa (operazione, timeout)
    Note over SC: nessuno pronto: dorme
    HAL-->>SC: transazione finita
    SC->>B: risveglio con esito
    B->>B: converte, pubblica temperatura, svegliami a T+1 s
    B-->>SC: in attesa (ora)
```

## 2 · Sensore che non risponde

```mermaid
sequenceDiagram
    participant SC as Scheduler
    participant B as Protothread B
    participant HAL as HAL bus
    B->>HAL: avvia transazione
    B-->>SC: in attesa (timeout)
    Note over HAL: nessuna risposta
    SC->>HAL: timeout: annulla
    SC->>B: risveglio con esito timeout
    B->>B: segnala errore al Registro dispositivi
```

## 3 · Ciclo infinito senza attese

```mermaid
sequenceDiagram
    participant SC as Scheduler
    participant C as Protothread C
    participant A as Protothread A
    SC->>C: turno
    Note over C: calcola senza fermarsi
    C-->>SC: N istruzioni: ceduto, resta pronto
    SC->>A: turno
    A-->>SC: in attesa
    SC->>C: turno
```

## Collegamenti
- Blocchi: chi lo fa (cap. 4) — prima, per ripassare: [[esempio_temperatura_led]]
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_5_esecuzione]]

