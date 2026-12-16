---
tipo: architettura
livello: 6
area: [dispositivi]
aggiornato: 2026-12-11
tags: [architettura, area/dispositivi, dispositivi, firmware, sequenze]
---

# 6.4 · Sequenze · Dispositivi

[[00_indice|Indice]] · [[moc_sequenze|Cap. 6 · Sequenze]] · Indietro: [[sequenze_3_misura]] · Avanti: [[sequenze_5_esecuzione]]

## Lettura di un sensore locale
Scenario trasversale: il driver in bytecode usa il bus della scheda.

```mermaid
sequenceDiagram
    participant PT as Protothread
    participant INT as Interprete
    participant REG as Registro dispositivi
    participant DRV as Driver bytecode
    participant IO as Accesso I/O
    participant HAL as HAL bus
    participant BSP as BSP
    PT->>INT: leggi sensore X
    INT->>REG: dove sta X?
    REG-->>INT: qui
    INT->>DRV: esegui lettura
    DRV->>IO: transazione bus
    IO->>HAL: manda e ricevi byte
    HAL->>BSP: pin e periferica
    Note over PT: cede il turno durante l'attesa
    HAL-->>IO: byte
    IO-->>DRV: byte
    DRV-->>INT: valore
    INT-->>PT: valore
```

## Lettura di un sensore remoto
Scenario trasversale: stessa chiamata, il dato arriva via CAN.

```mermaid
sequenceDiagram
    participant PT as Protothread
    participant INT as Interprete
    participant REG as Registro dispositivi
    participant CAN as Ponte CAN
    participant A as Altra scheda
    PT->>INT: leggi sensore Y
    INT->>REG: dove sta Y?
    REG-->>INT: scheda B
    INT->>CAN: richiesta o iscrizione a Y
    CAN->>A: messaggio
    Note over PT: cede il turno
    A-->>CAN: valore Y
    CAN-->>INT: valore
    INT-->>PT: valore
```

## Sequenza di impulsi
Protocolli a tempi stretti, eseguiti da una periferica.

```mermaid
sequenceDiagram
    participant DRV as Driver bytecode
    participant IO as Accesso I/O
    participant HAL as HAL impulsi
    participant BSP as BSP/Platform
    DRV->>IO: lista livello + durata
    IO->>HAL: pulse_send o pulse_receive
    HAL->>BSP: traduci per la periferica (es. RMT)
    Note over DRV: protothread in attesa
    BSP-->>HAL: fine
    HAL-->>IO: avviso di fine
    IO-->>DRV: risultato, protothread risvegliato
```

## Interrupt
Scenario trasversale: dall'hardware al protothread iscritto.

```mermaid
sequenceDiagram
    participant HW as Periferica
    participant HAL as HAL interrupt
    participant BUS as Bus interno
    participant SCH as Scheduler protothread
    participant PT as Protothread iscritto
    HW->>HAL: interrupt
    HAL->>BUS: evento + timestamp
    BUS->>BUS: copia nelle code degli iscritti
    BUS->>SCH: risveglia iscritti
    SCH->>PT: turno
    PT->>BUS: leggi la coda
    BUS-->>PT: evento
```

## Publish verso altre schede e Flow
Un solo bus: escono solo i topic con iscritti fuori.

```mermaid
sequenceDiagram
    participant PT as Protothread
    participant BUS as Bus interno
    participant CAN as Ponte CAN
    participant CF as Canale Flow
    PT->>BUS: publish topic
    BUS->>BUS: code iscritti locali
    opt iscritti remoti
        BUS->>CAN: topic
    end
    opt Flow iscritto
        BUS->>CF: topic
    end
```

## Sensore non raggiungibile
Ritentativi, poi cambio stato e avviso.

```mermaid
sequenceDiagram
    participant INT as Interprete
    participant REG as Registro dispositivi
    participant CAN as Ponte CAN
    participant BUS as Bus interno
    INT->>REG: leggi Y
    REG->>CAN: richiesta
    Note over REG,CAN: nessuna risposta, 3 ritentativi
    REG->>REG: stato non raggiungibile
    REG->>BUS: evento stato
    REG-->>INT: errore
```

## Inserimento a caldo
Modulo collegato: identificato e avviato.

```mermaid
sequenceDiagram
    participant HAL as HAL pin/bus
    participant REG as Registro dispositivi
    participant F as Flow
    participant INT as Interprete
    HAL->>REG: cambio su una porta
    REG->>HAL: identifica modulo
    HAL-->>REG: identificativo
    alt driver presente
        REG->>INT: avvia driver
    else driver assente
        REG->>F: chiedi driver
        F-->>REG: driver bytecode
        REG->>INT: avvia driver
    end
    REG->>F: modulo pronto
```

## Collegamenti
### Area 4 · Dispositivi
- Funzionalità: [[funzionalita_blocchi#4 · Dispositivi]]
- Componenti: [[blocchi_software#4 · Dispositivi]]
- Flussi: [[flussi_4_dispositivi]]
- Interno: [[interno_3_bus_interno]] (→ cap. 8) · [[interno_8_registro_dispositivi]] (→ cap. 8) · [[interno_11_accesso_io]] (→ cap. 8)
- Dati: [[dati_1_bytecode]] (→ cap. 7) · [[dati_5_strutture_interne]] (→ cap. 7)
