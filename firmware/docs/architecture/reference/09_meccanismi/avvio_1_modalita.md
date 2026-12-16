---
tipo: architettura
livello: 9
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, meccanismi, avvio, modalita]
---

# 9.9.1 · Avvio e modalità · Modalità

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[misura_3_esempi]] · Avanti: [[avvio_2_sequenza]]

**Parte da:** [[interno_15_avvio_impostazioni]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

La scheda è sempre in una modalità, che dice quali parti sono attive. Qui: le modalità e come si passa da una all'altra.

## Modalità

| Modalità | Cosa è attivo | Quando |
|----------|---------------|--------|
| Avvio | solo sicurezza e controlli | subito dopo l'accensione |
| Idle | tutto tranne il programma; righe libere | nessun programma caricato (nessun protothread) |
| Normale | tutto, programma compreso | caso normale |
| Attesa | tutto tranne il programma | programma caricato ma fermo |
| Sicura | tutto tranne il programma; righe libere | troppi crash, o richiesta di Flow |
| Recupero | sicurezza, canale Flow, diagnostica | controllo hardware fallito |
| Aggiornamento | canale Flow e aggiornamento firmware | durante un aggiornamento |

## LED per modalità

| Modalità | LED |
|----------|-----|
| Idle | arcobaleno: un'onda di colori che scorre lungo le righe, come l'animazione del sito Spaghetti LAB |
| Normale, Attesa | colori delle righe ([[righe_2_cambio#LED delle righe]]) |
| Sicura | rosso pulsante lento (respiro) su tutte le righe |
| Recupero | rosso fisso su tutte le righe |
| Aggiornamento | blu che riempie le righe man mano che avanza |

In ogni modalità la sicurezza e il canale Flow restano attivi.

## Passaggi

```mermaid
stateDiagram-v2
    [*] --> Avvio
    Avvio --> Recupero: controllo hardware fallito
    Avvio --> Sicura: troppi crash di fila
    Avvio --> Normale: programma attivo valido
    Avvio --> Idle: nessun programma salvato
    Idle --> Normale: programma caricato e avviato
    Attesa --> Normale: Avvia
    Normale --> Attesa: Ferma
    Normale --> Idle: Elimina
    Attesa --> Idle: Elimina
    Normale --> Avvio: crash o watchdog, riavvio
    Sicura --> Attesa: Flow conferma
    Sicura --> Idle: Elimina
    Idle --> Aggiornamento: FirmwareBegin
    Attesa --> Aggiornamento: FirmwareBegin
    Normale --> Aggiornamento: FirmwareBegin
    Aggiornamento --> Avvio: riavvio
    Recupero --> Avvio: Riavvia da Flow
```

## Regole

| # | Regola |
|---|--------|
| M1 | La modalità è un segnale di sistema: tutti i blocchi la conoscono |
| M2 | Ogni blocco dichiara in quali modalità gira |
| M3 | Senza PC, all'accensione riparte l'ultimo programma attivo; se non ce n'è, Idle |
| M4 | Dalla modalità sicura si esce solo con un comando di Flow |
| M5 | La causa di ogni passaggio va nel log |
| M6 | Ogni modalità si riconosce dai LED, senza PC |

## Collegamenti
- Comportamento atteso: flussi (cap. 5) — prima, per ripassare: [[flussi_7_sistema]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_15_avvio_impostazioni]]
- Per implementare (cap. 11) — più avanti: [[macchine_a_stati]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D17 · Crash di fila prima della modalità sicura: **3**
- D73 · Modalità Idle: **nessun programma: righe libere, LED arcobaleno; all'accensione senza programma**
- D74 · LED per modalità: **sicura rosso pulsante lento, recupero rosso fisso, aggiornamento blu che avanza**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
