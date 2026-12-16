---
tipo: architettura
livello: 8
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, interno, vm]
---

# 8.1 · Interno · VM (interprete)

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[moc_interno]] · Avanti: [[interno_2_scheduler]]

L'interprete esegue un protothread alla volta, per un turno, e restituisce il controllo allo scheduler.

**Usa:** contesto del protothread, codice del pacchetto, globali, buffer ([[dati_1_bytecode]], [[dati_5_strutture_interne]]).

**Scheda del componente:** [[schede_componenti#Driver (bytecode)|Driver (bytecode)]] · [[schede_componenti#Interprete (VM)|Interprete (VM)]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Turno di esecuzione

```mermaid
flowchart TB
    A([Scheduler: esegui protothread P]) --> B[Carica il contesto di P<br/>posizione, pila, locali]
    B --> C[Azzera il contatore del turno]
    C --> D[Leggi il codice operativo alla posizione]
    D --> E{Codice valido<br/>per questa isa?}
    E -- no --> T[[Trap]]
    E -- sì --> F[Leggi gli operandi]
    F --> G{Gruppo}
    G -- "calcolo, variabili, buffer" --> H[[Istruzione locale]]
    G -- "salto, CALL, RET" --> J[[Controllo del flusso]]
    G -- SYSCALL --> K[[Servizio]]
    G -- YIELD --> Y[Salva il contesto] --> R([Torna allo scheduler: pronto])
    G -- HALT --> Z[Stato: finito] --> R2([Torna allo scheduler: finito])
    H & J --> N{Errore?}
    N -- sì --> T
    N -- no --> M[Contatore +1]
    M --> O{Contatore = N?<br/><small>N = 1000</small>}
    O -- sì --> Y
    O -- no --> D
    K --> S{Il servizio deve aspettare?}
    S -- no --> N
    S -- sì --> W[Salva il contesto<br/>e il motivo dell'attesa] --> R3([Torna allo scheduler: in attesa])
```

## Istruzione locale

```mermaid
flowchart TB
    A([Istruzione]) --> B{Pila sufficiente?<br/>operandi presenti, spazio per il risultato}
    B -- no --> E([Errore: pila])
    B -- sì --> C{Indice di locale, globale<br/>o buffer nei limiti?}
    C -- no --> E2([Errore: fuori limite])
    C -- sì --> D{Divisione per zero?}
    D -- sì --> E3([Errore: divisione])
    D -- no --> F[Esegui e scrivi il risultato sulla pila]
    F --> G[Avanza la posizione] --> OK([Fatto])
```

## Controllo del flusso

```mermaid
flowchart TB
    A([Salto, CALL o RET]) --> B{Tipo}
    B -- salto --> C{Condizione vera?<br/><small>per JZ e JNZ</small>}
    C -- no --> AV[Avanza] --> OK([Fatto])
    C -- sì --> D[Posizione = destinazione fissa<br/><small>già verificata al caricamento</small>] --> OK
    B -- CALL --> F{Pila di ritorno piena?}
    F -- sì --> E([Errore: annidamento])
    F -- no --> G[Salva il ritorno nella pila di ritorno] --> H[Vai alla funzione dalla tabella] --> OK
    B -- RET --> I{Pila di ritorno vuota?}
    I -- sì --> Z([Fine del protothread])
    I -- no --> J[Riprendi dal ritorno salvato] --> OK
```

## Servizio (`SYSCALL id`)

```mermaid
flowchart TB
    A([SYSCALL id]) --> B{id nella tabella dei servizi<br/>e api_level ammesso?}
    B -- no --> E([Errore: servizio sconosciuto])
    B -- sì --> C[Prendi gli argomenti dalla pila]
    C --> D{Risorsa dichiarata nel pacchetto?<br/>riga, bus, topic}
    D -- no --> E2([Errore: risorsa non dichiarata])
    D -- sì --> F[Chiama il blocco del Middleware<br/>Accesso I/O, Bus interno, Righe, Misura]
    F --> G{Risultato subito?}
    G -- sì --> H[Metti il risultato sulla pila] --> OK([Continua])
    G -- no --> W([Attesa: tempo, topic o fine operazione])
```

## Trap

```mermaid
flowchart TB
    A([Errore]) --> B[Ferma solo questo protothread]
    B --> C[Salva tipo di errore e posizione]
    C --> D[Pubblica l'evento di errore sul bus interno]
    D --> E[Scrivi nel log]
    E --> F([Torna allo scheduler: errore])
```

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D10 · Istruzioni per turno (N): **1000**
- D19 · Breakpoint: **controllo a ogni istruzione solo con il debug attivo; fermare un protothread non ferma gli altri**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 5 · Esecuzione
- Funzionalità: [[funzionalita_blocchi#5 · Esecuzione]]
- Componenti: [[blocchi_software#5 · Esecuzione]]
- Flussi: [[flussi_5_esecuzione]]
- Sequenze: [[sequenze_5_esecuzione]]
- Interno: [[interno_2_scheduler]] · [[interno_7_caricatore]] · [[interno_17_controllo_debug]]
- Dati: [[dati_1_bytecode]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_1_bytecode]]
- [[dati_5_strutture_interne]]
