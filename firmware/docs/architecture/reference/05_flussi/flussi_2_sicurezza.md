---
tipo: architettura
livello: 5
area: [sicurezza]
aggiornato: 2026-12-11
tags: [architettura, area/sicurezza, firmware, flussi, sicurezza]
---

# 5.2 · Flussi · Sicurezza e alimentazione

[[00_indice|Indice]] · [[moc_flussi|Cap. 5 · Flussi]] · Indietro: [[flussi_1_righe]] · Avanti: [[flussi_3_misura]]

## Misura continua di tensione e corrente
Gira sempre, anche se il programma utente è bloccato.

```mermaid
flowchart TB
    A([Ogni 1 ms]) --> B[Leggi V e I di ogni uscita]
    B --> C[Aggiungi timestamp]
    C --> D[Pubblica sul bus interno]
    D --> E[[Controllo soglie]]
    E --> A
```

## Controllo soglie
Due livelli: limite fisso dell'hardware e limite utente, ognuno con avviso e intervento.

```mermaid
flowchart TB
    A([Nuova misura]) --> B{Oltre il limite fisso?}
    B -- sì --> C{Dura più del filtro?}
    C -- sì --> X[[Distacco]]
    C -- no --> W
    B -- no --> D{Oltre il limite utente?}
    D -- no --> OK([Tutto regolare])
    D -- sì --> E{Livello avviso o intervento?}
    E -- avviso --> W[Avviso a Flow]
    E -- intervento --> F{Dura più del filtro?}
    F -- sì --> X
    F -- no --> W
```

## Distacco su corto o sovracorrente

```mermaid
flowchart TB
    A([Intervento]) --> B[Stacca le righe coinvolte]
    B --> C[Blocca nuove connessioni su quelle righe]
    C --> D[LED di errore]
    D --> E[Evento a Flow]
    E --> F[Scrivi nel registro interventi]
    F --> G([Attendi comando di ripartenza])
```

## Ripartenza
Solo con un comando esplicito.

```mermaid
flowchart TB
    A([Comando di ripartenza]) --> B{La causa è sparita?}
    B -- no --> E[Rifiuta e segnala] --> Z([Resta staccata])
    B -- sì --> C[Sblocca le righe]
    C --> D[Ripristina il modo precedente<br/>con cambio sicuro]
    D --> F[Evento a Flow]
    F --> OK([Ripartita])
```

## Alimentazione condivisa tra schede

```mermaid
flowchart TB
    A([Richiesta di potenza]) --> B[Leggi il budget libero<br/>dalle altre schede]
    B --> C{Basta?}
    C -- sì --> D[Riserva la quota]
    D --> E[Annuncia la quota alle altre schede]
    E --> OK([Concessa])
    C -- no --> F[Rifiuta e avvisa Flow] --> NO([Negata])
```

## Segnalazione

```mermaid
flowchart TB
    A([Avviso o intervento]) --> B[LED]
    A --> C[Evento sul bus interno]
    A --> D[Registro interventi]
    C --> E{Flow collegato?}
    E -- sì --> F[Inviato a Flow]
    E -- no --> G[Resta nel log]
```

Valori iniziali (11/12, rivedibili): ciclo 1 ms, filtro 10 ms, limite utente 300 mA su VPORT/righe, avviso all'80%, Alert hardware a 1,3× (D1–D2 nel [[00_indice#Registro delle decisioni|registro]]).

## Collegamenti
### Area 2 · Sicurezza e alimentazione
- Funzionalità: [[funzionalita_blocchi#2 · Sicurezza e alimentazione]]
- Componenti: [[blocchi_software#2 · Sicurezza e alimentazione]]
- Sequenze: [[sequenze_2_sicurezza]] (→ cap. 6)
- Interno: [[interno_6_supervisore_sicurezza]] (→ cap. 8) · [[interno_13_alimentazione]] (→ cap. 8)
- Dati: [[dati_5_strutture_interne]] (→ cap. 7)
