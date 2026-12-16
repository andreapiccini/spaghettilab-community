---
tipo: architettura
livello: 8
area: [comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/comunicazione, firmware, interno, topologia]
---

# 8.12 · Interno · Scoperta e topologia

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_11_accesso_io]] · Avanti: [[interno_13_alimentazione]]

**Usa:** elenco schede, topologia ([[dati_3_protocollo_can]]).

**Approfondimento:** [[registro_2_topologia]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Scoperta e topologia|Scoperta e topologia]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Elenco delle schede

```mermaid
flowchart TB
    A([Presenza o informazioni da CAN]) --> B{Scheda nota?}
    B -- no --> C[Aggiungi: id, versioni, capacità]
    C --> D[Evento scheda nuova]
    B -- sì --> E[Aggiorna ultimo contatto e stato]
    F([Ponte CAN: scheda sparita]) --> G[Segna assente] --> H[Evento scheda sparita]
    D & H --> I[[Confronto]]
```

## Confronto con la topologia

```mermaid
flowchart TB
    A([Topologia nuova o elenco cambiato]) --> B[Per ogni scheda attesa]
    B --> C{Presente?}
    C -- no --> D[Differenza: mancante]
    C -- sì --> E{Versioni compatibili?}
    E -- no --> F[Differenza: incompatibile]
    E -- sì --> OK[Ok]
    D & F & OK --> G{Altre?}
    G -- sì --> B
    G -- no --> H[Schede presenti ma non attese: differenza in più]
    H --> I[Registro dispositivi: aggiorna gli stati]
    I --> J([TopologyDiff a Flow])
```

## Assegnazione dei canali

```mermaid
flowchart TB
    A([Topologia da Flow]) --> B[Per ogni topic condiviso]
    B --> C[Leggi il canale CAN assegnato da Flow]
    C --> D{Questa scheda lo produce?}
    D -- sì --> E[Ruolo: pubblicato]
    D -- no --> F{Qui ci sono iscritti?}
    F -- sì --> G[Ruolo: ricevuto]
    F -- no --> H[Ignora]
```

## Collegamenti
### Area 6 · Comunicazione
- Funzionalità: [[funzionalita_blocchi#6 · Comunicazione]]
- Componenti: [[blocchi_software#6 · Comunicazione]]
- Flussi: [[flussi_6_comunicazione]]
- Sequenze: [[sequenze_6_comunicazione]]
- Interno: [[interno_4_ponte_can]] · [[interno_5_canale_flow]]
- Dati: [[dati_2_protocollo_flow]] · [[dati_3_protocollo_can]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_3_protocollo_can]]


## Implementazione TOP-03 (14/12/2026)

Il confronto è completo, per UID, e rispetta ISA major, firmware major GetInfo
e versione completa del piano. TopologySummary (servizio 202) evita l'alias
del campo Heartbeat modulo 256. In assenza della prova la scheda è presente ma
incompatibile, non autorizzata a produrre valori condivisi. Le differenze
congelate sono inviate come TopologyDiff a pagine con totali e cursori; una
richiesta esplicita ne permette la rilettura. Il contesto Comm aggiorna la
mailbox di raggiungibilità del registro; Runtime consuma la modifica e invia
gli eventi. Il registro conserva lo stato UNREACHABLE anche durante detach.
