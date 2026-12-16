---
tipo: architettura
livello: 6
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, esecuzione, firmware, sequenze]
---

# 6.5 · Sequenze · Esecuzione

[[00_indice|Indice]] · [[moc_sequenze|Cap. 6 · Sequenze]] · Indietro: [[sequenze_4_dispositivi]] · Avanti: [[sequenze_6_comunicazione]]

## Caricamento del programma
Scenario trasversale: da Flow allo slot nuovo, poi lo scambio.

```mermaid
sequenceDiagram
    participant F as Flow
    participant CF as Canale Flow
    participant GP as Gestore programmi
    participant IMP as Impostazioni
    participant SCH as Scheduler protothread
    participant INT as Interprete
    F->>CF: programma
    CF->>GP: programma
    GP->>IMP: scrivi slot nuovo
    GP->>GP: integro e compatibile?
    GP->>SCH: ferma a fine giro
    SCH-->>GP: fermo
    GP->>INT: carica slot nuovo
    GP->>SCH: avvia
    Note over GP: prova, 5 s
    alt parte bene
        GP->>IMP: slot nuovo diventa attivo
        GP-->>F: ok
    else errore
        GP->>INT: torna allo slot precedente
        GP-->>F: errore e ritorno
    end
```

## Avvio automatico
All'accensione, senza Flow.

```mermaid
sequenceDiagram
    participant MOD as Gestore modalità
    participant GP as Gestore programmi
    participant IMP as Impostazioni
    participant SCH as Scheduler protothread
    MOD->>GP: modalità normale
    GP->>IMP: ultimo programma salvato
    IMP-->>GP: slot attivo
    GP->>SCH: avvia
```

## Un giro dello scheduler
Ogni protothread pronto esegue fino a N istruzioni o a un'attesa.

```mermaid
sequenceDiagram
    participant SCH as Scheduler protothread
    participant INT as Interprete
    participant BUS as Bus interno
    loop ogni giro
        SCH->>BUS: eventi arrivati?
        BUS-->>SCH: chi è pronto
        SCH->>INT: esegui protothread pronto
        INT-->>SCH: attesa o N istruzioni raggiunte
    end
```

## Errore di isolamento
Si ferma solo il protothread colpevole.

```mermaid
sequenceDiagram
    participant INT as Interprete
    participant SCH as Scheduler protothread
    participant BUS as Bus interno
    participant F as Flow
    INT->>INT: accesso fuori risorse
    INT->>SCH: ferma protothread
    INT->>BUS: errore con punto
    BUS-->>F: errore
    SCH->>SCH: gli altri continuano
```

## Debug da Flow
Pausa, passo-passo e breakpoint.

```mermaid
sequenceDiagram
    participant F as Flow
    participant CF as Canale Flow
    participant DBG as Controllo debug
    participant INT as Interprete
    F->>CF: breakpoint
    CF->>DBG: imposta
    DBG->>INT: punto di arresto
    INT-->>DBG: arrivato al breakpoint
    DBG-->>F: fermo, stato
    F->>DBG: passo
    DBG->>INT: una istruzione
    INT-->>DBG: fatto
    DBG-->>F: stato
```

## Eliminazione del programma
La scheda torna in Idle. Dettaglio: [[caricatore_2_cambio#Eliminare il programma]] (→ cap. 9).

```mermaid
sequenceDiagram
    participant F as Flow
    participant GP as Gestore programmi
    participant SCH as Scheduler
    participant RIG as Gestore righe
    participant MOD as Gestore modalità
    F->>GP: Elimina
    GP->>SCH: ferma tutti
    GP->>RIG: righe libere
    GP->>GP: cancella slot e segnali utente
    GP->>MOD: Idle
    MOD->>RIG: LED arcobaleno
    GP-->>F: esito
```

## Collegamenti
### Area 5 · Esecuzione
- Funzionalità: [[funzionalita_blocchi#5 · Esecuzione]]
- Componenti: [[blocchi_software#5 · Esecuzione]]
- Flussi: [[flussi_5_esecuzione]]
- Interno: [[interno_1_vm]] (→ cap. 8) · [[interno_2_scheduler]] (→ cap. 8) · [[interno_7_caricatore]] (→ cap. 8) · [[interno_17_controllo_debug]] (→ cap. 8)
- Dati: [[dati_1_bytecode]] (→ cap. 7) · [[dati_5_strutture_interne]] (→ cap. 7)
