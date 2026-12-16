---
tipo: architettura
livello: 5
area: [dispositivi]
aggiornato: 2026-12-11
tags: [architettura, area/dispositivi, dispositivi, firmware, flussi]
---

# 5.4 · Flussi · Dispositivi

[[00_indice|Indice]] · [[moc_flussi|Cap. 5 · Flussi]] · Indietro: [[flussi_3_misura]] · Avanti: [[flussi_5_esecuzione]]

## Istruzione pin

```mermaid
flowchart TB
    A([Istruzione dal driver]) --> B{Riga configurata per questo uso?}
    B -- no --> E([Errore al protothread])
    B -- sì --> C{Scrivi o leggi?}
    C -- scrivi --> D[Imposta livello]
    C -- leggi --> F[Leggi livello o tensione]
    D & F --> G([Restituisci esito o valore])
```

## Transazione su bus
Uguale per I2C, SPI, UART.

```mermaid
flowchart TB
    A([Transazione: bus, indirizzo, byte da mandare, quanti ricevere]) --> B{Bus libero?}
    B -- no --> W[Attendi il turno] --> B
    B -- sì --> C[Manda i byte]
    C --> D[Ricevi i byte]
    D --> F{Risposta valida?}
    F -- sì --> OK([Restituisci i dati])
    F -- no --> G([Errore al protothread])
```

## Sequenza di impulsi
Per protocolli a tempi stretti.

```mermaid
flowchart TB
    A([Lista livello + durata]) --> B{Invia o ricevi?}
    B -- invia --> C[Consegna la lista alla periferica]
    B -- ricevi --> D[Prepara il buffer di ricezione]
    C & D --> E[Il protothread cede il turno]
    E --> F[Fine segnalata dalla periferica]
    F --> G([Protothread risvegliato con il risultato])
```

## Tempo

```mermaid
flowchart TB
    A([Istruzione]) --> B{Attendi o ora?}
    B -- ora --> C([Restituisci il tempo attuale])
    B -- attendi --> D[Fissa l'ora di risveglio]
    D --> E[Cede il turno]
    E --> F([Risvegliato dallo scheduler all'ora fissata])
```

## Evento da interrupt

```mermaid
flowchart TB
    A([Interrupt hardware]) --> B[Parte immediata: leggi e prendi il timestamp]
    B --> C[Pubblica l'evento sul bus interno]
    C --> D[Copia nella coda di ogni iscritto]
    D --> E[Risveglia i protothread iscritti]
    E --> F([Ognuno legge quando tocca a lui])
```

## Pubblicazione sul bus interno

```mermaid
flowchart TB
    A([Publish di un topic]) --> B[Copia nelle code degli iscritti locali]
    B --> C{Iscritti su altre schede?}
    C -- sì --> D[Manda al Ponte CAN]
    C -- no --> E
    D --> E{Iscritto Flow?}
    E -- sì --> F[Manda al Canale Flow]
    E -- no --> Z([Fine])
    F --> Z
```

## Lettura di un dispositivo

```mermaid
flowchart TB
    A([Richiesta di valore]) --> B[Cerca nel registro]
    B --> C{Dove sta?}
    C -- qui --> D[Esegui il driver locale]
    C -- altra scheda --> F[Richiesta via Ponte CAN]
    D & F --> G{Risposta?}
    G -- sì --> OK([Restituisci il valore])
    G -- no --> H[[Gestione stato]]
```

## Gestione stato del dispositivo

```mermaid
flowchart TB
    A([Errore o silenzio]) --> B{Tentativi esauriti?<br/><small>3 tentativi</small>}
    B -- no --> C[Riprova] --> Z([Attendi])
    B -- sì --> D{Scheda raggiungibile?}
    D -- no --> E[Stato: non raggiungibile]
    D -- sì --> F[Stato: errore]
    E & F --> G([Evento a Flow e ai programmi])
```

## Inserimento e rimozione a caldo, scoperta moduli

```mermaid
flowchart TB
    A([Cambio rilevato su una porta]) --> B{Inserito o rimosso?}
    B -- rimosso --> C[Stato: non presente] --> N([Evento a Flow])
    B -- inserito --> D[Identifica il modulo]
    D --> E{Driver disponibile?}
    E -- sì --> F[Avvia il driver] --> R[Stato: pronto] --> N
    E -- no --> G[Chiedi il driver a Flow] --> N
```

## Collegamenti
### Area 4 · Dispositivi
- Funzionalità: [[funzionalita_blocchi#4 · Dispositivi]]
- Componenti: [[blocchi_software#4 · Dispositivi]]
- Sequenze: [[sequenze_4_dispositivi]] (→ cap. 6)
- Interno: [[interno_3_bus_interno]] (→ cap. 8) · [[interno_8_registro_dispositivi]] (→ cap. 8) · [[interno_11_accesso_io]] (→ cap. 8)
- Dati: [[dati_1_bytecode]] (→ cap. 7) · [[dati_5_strutture_interne]] (→ cap. 7)
