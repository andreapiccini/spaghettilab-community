---
tipo: architettura
livello: 8
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, interno, scheduler]
---

# 8.2 · Interno · Scheduler dei protothread

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_1_vm]] · Avanti: [[interno_3_bus_interno]]

Gira in un ciclo continuo e dà un turno a ogni protothread pronto.

**Usa:** contesti dei protothread, code degli iscritti ([[dati_5_strutture_interne]]).

**Approfondimento:** [[scheduler_1_modello]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Scheduler|Scheduler]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Ciclo

```mermaid
flowchart TB
    A([Inizio giro]) --> B[Leggi l'ora attuale]
    B --> C[[Risvegli]]
    C --> D{Qualche protothread pronto?}
    D -- no --> S[Dormi fino al prossimo risveglio<br/>o al prossimo evento] --> A
    D -- sì --> E[Prendi il prossimo pronto<br/>a giro, dopo l'ultimo servito]
    E --> F[[VM: turno]]
    F --> G{Come è tornato?}
    G -- pronto --> H[Resta pronto]
    G -- "in attesa" --> I[Registra il motivo: ora o topic]
    G -- "finito o errore" --> J[Togli dai pronti]
    H & I & J --> K{Altri pronti in questo giro?}
    K -- sì --> E
    K -- no --> L[Segno di vita al Supervisore salute] --> A
```

## Risvegli

```mermaid
flowchart TB
    A([Per ogni protothread in attesa]) --> B{Aspetta un'ora?}
    B -- sì --> C{Ora raggiunta?<br/><small>confronto per differenza</small>}
    C -- sì --> P[Pronto]
    C -- no --> N[Resta in attesa]
    B -- no --> D{Aspetta un topic o la fine di un'operazione?}
    D -- sì --> E{Coda non vuota o operazione finita?}
    E -- sì --> P
    E -- no --> T{Timeout scaduto?}
    T -- sì --> P2[Pronto con esito timeout]
    T -- no --> N
```

## Comandi da Flow

```mermaid
flowchart TB
    A([Avvia, Ferma, Pausa]) --> B{Quale?}
    B -- Avvia --> C[Tutti i protothread di ingresso pronti]
    B -- Ferma --> D[Togli tutti dai pronti a fine turno] --> E[Righe in stato sicuro]
    B -- Pausa --> F[Sospendi il giro a fine turno]
    C & E & F --> G([Stato a Flow])
```

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D11 · Ordine dello scheduler: **solo a giro in v1**
- D12 · Avviso sulla durata del giro: **10 ms**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 5 · Esecuzione
- Funzionalità: [[funzionalita_blocchi#5 · Esecuzione]]
- Componenti: [[blocchi_software#5 · Esecuzione]]
- Flussi: [[flussi_5_esecuzione]]
- Sequenze: [[sequenze_5_esecuzione]]
- Interno: [[interno_1_vm]] · [[interno_7_caricatore]] · [[interno_17_controllo_debug]]
- Dati: [[dati_1_bytecode]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_5_strutture_interne]]
