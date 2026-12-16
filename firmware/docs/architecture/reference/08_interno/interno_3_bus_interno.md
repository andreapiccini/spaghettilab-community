---
tipo: architettura
livello: 8
area: [dispositivi]
aggiornato: 2026-12-11
tags: [architettura, area/dispositivi, bus, firmware, interno]
---

# 8.3 · Interno · Bus interno

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_2_scheduler]] · Avanti: [[interno_4_ponte_can]]

Un solo bus per eventi, valori, dati CAN e dati verso Flow.

**Usa:** tabella topic, iscritti e code ([[dati_5_strutture_interne]]).

**Approfondimento:** [[segnali_1_modello]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Bus interno|Bus interno]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Publish

```mermaid
flowchart TB
    A([Publish: topic, valore o carico]) --> B{Topic esiste ed è di chi pubblica?}
    B -- no --> E([Errore])
    B -- sì --> C[Aggiungi ora e qualità]
    C --> D{Tipo}
    D -- valore --> V[Sovrascrivi l'ultimo valore]
    D -- evento --> W[Nessun valore da tenere]
    V & W --> F[[Consegna agli iscritti]]
    F --> G{Ruolo pubblicato?<br/><small>iscritti su altre schede</small>}
    G -- sì --> H[Passa al Ponte CAN]
    G -- no --> I
    H --> I{Flow iscritto?}
    I -- sì --> J[Passa al Canale Flow]
    I -- no --> OK([Fatto])
    J --> OK
```

## Consegna agli iscritti

```mermaid
flowchart TB
    A([Per ogni iscritto]) --> B{Passa i filtri?<br/>banda morta, frequenza, soglia}
    B -- no --> N([Salta])
    B -- sì --> C{Tipo di iscritto}
    C -- "azione di sistema" --> D[Esegui subito]
    C -- "protothread o driver" --> E{Coda piena?}
    E -- sì --> F[Persi +1, nota nel log]
    E -- no --> G[Metti in coda]
    G --> H[Segnala allo scheduler: risveglio]
```

## Lettura

```mermaid
flowchart TB
    A([Lettura di un topic]) --> B{Tipo}
    B -- valore --> C[Restituisci l'ultimo valore con ora e qualità]
    B -- evento --> D{Coda dell'iscritto vuota?}
    D -- sì --> E([Niente: il protothread può aspettare])
    D -- no --> F[Togli il più vecchio dalla coda] --> G([Restituiscilo])
```

## Qualità

```mermaid
flowchart TB
    A([Periodicamente]) --> B{Valore ricevuto da troppo tempo?<br/><small>3× il periodo, minimo 1 s</small>}
    B -- sì --> C[Qualità: vecchia]
    B -- no --> D[Qualità: buona]
    C --> E{Scheda sorgente sparita?}
    E -- sì --> F[Qualità: non raggiungibile]
```

## Collegamenti
### Area 4 · Dispositivi
- Funzionalità: [[funzionalita_blocchi#4 · Dispositivi]]
- Componenti: [[blocchi_software#4 · Dispositivi]]
- Flussi: [[flussi_4_dispositivi]]
- Sequenze: [[sequenze_4_dispositivi]]
- Interno: [[interno_8_registro_dispositivi]] · [[interno_11_accesso_io]]
- Dati: [[dati_1_bytecode]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_5_strutture_interne]]
