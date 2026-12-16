---
tipo: architettura
livello: 6
area: [righe]
aggiornato: 2026-12-11
tags: [architettura, area/righe, firmware, righe, sequenze]
---

# 6.1 · Sequenze · Righe

[[00_indice|Indice]] · [[moc_sequenze|Cap. 6 · Sequenze]] · Indietro: [[moc_sequenze]] · Avanti: [[sequenze_2_sicurezza]]

## Configurare una riga
Flow chiede un modo; il cambio passa da Sicurezza prima di toccare l'hardware.

```mermaid
sequenceDiagram
    participant F as Flow
    participant CF as Canale Flow
    participant GR as Gestore righe
    participant SUP as Supervisore sicurezza
    participant LED as Gestore LED
    participant HAL as HAL pin/bus
    participant BSP as BSP mappa righe
    F->>CF: comando riga + modo
    CF->>GR: configure_row(riga, modo)
    GR->>SUP: combinazione permessa?
    SUP-->>GR: sì
    GR->>HAL: riga in Hi-Z
    HAL->>BSP: quale interruttore/pin
    BSP-->>HAL: mappa
    Note over GR: attesa assestamento, 1 ms
    GR->>HAL: applica nuovo modo
    HAL-->>GR: fatto
    GR->>LED: colore del modo
    LED->>HAL: aggiorna LED
    GR-->>CF: esito
    CF-->>F: esito
```

## Configurare una riga dal programma
Stessa strada, ma parte da un protothread.

```mermaid
sequenceDiagram
    participant PT as Protothread
    participant INT as Interprete
    participant GR as Gestore righe
    participant HAL as HAL pin/bus
    PT->>INT: istruzione configura riga
    INT->>GR: configure_row(riga, modo)
    GR->>HAL: cambio modo sicuro
    HAL-->>GR: fatto
    GR-->>INT: esito
    INT-->>PT: riprende con l'esito
```

## Leggere una riga
Lettura su riga in ingresso, con timestamp.

```mermaid
sequenceDiagram
    participant PT as Protothread
    participant INT as Interprete
    participant IO as Accesso I/O
    participant GR as Gestore righe
    participant HAL as HAL pin/analogico
    PT->>INT: leggi riga
    INT->>IO: pin_read(riga)
    IO->>GR: riga in ingresso?
    GR-->>IO: sì
    IO->>HAL: leggi livello o tensione
    HAL-->>IO: valore
    IO-->>INT: valore + timestamp
    INT-->>PT: valore
```

## Combinazione vietata
Il cambio viene rifiutato prima di toccare l'hardware.

```mermaid
sequenceDiagram
    participant F as Flow
    participant GR as Gestore righe
    participant SUP as Supervisore sicurezza
    participant BUS as Bus interno
    participant LED as Gestore LED
    F->>GR: modo richiesto
    GR->>SUP: combinazione permessa?
    SUP-->>GR: no
    GR->>LED: lampeggio errore
    GR->>BUS: evento combinazione vietata
    BUS-->>F: errore
```

## LED di stato
Ogni cambio di stato o attività aggiorna il LED.

```mermaid
sequenceDiagram
    participant GR as Gestore righe
    participant LED as Gestore LED
    participant HAL as HAL pin/bus
    GR->>LED: stato riga cambiato
    LED->>LED: scegli colore e lampeggio
    LED->>HAL: scrivi LED
    HAL-->>LED: fatto
```

## Riportare stato ed errori a Flow
Gli eventi passano dal bus interno; se Flow manca restano nel log.

```mermaid
sequenceDiagram
    participant GR as Gestore righe
    participant BUS as Bus interno
    participant DIA as Diagnostica
    participant CF as Canale Flow
    participant F as Flow
    GR->>BUS: evento riga, stato, errore
    BUS->>DIA: copia nel log
    alt Flow collegato
        BUS->>CF: evento
        CF->>F: evento
    end
```

## Collegamenti
### Area 1 · Righe
- Funzionalità: [[funzionalita_blocchi#1 · Righe]]
- Componenti: [[blocchi_software#1 · Righe]]
- Flussi: [[flussi_1_righe]]
- Interno: [[interno_9_gestore_righe]] (→ cap. 8)
- Dati: [[dati_5_strutture_interne]] (→ cap. 7)
