---
tipo: architettura
livello: 8
area: [righe]
aggiornato: 2026-12-11
tags: [architettura, area/righe, firmware, interno, righe]
---

# 8.9 · Interno · Gestore righe e LED

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_8_registro_dispositivi]] · Avanti: [[interno_10_misura_generazione]]

**Usa:** stato della riga, mappa righe del BSP via HAL ([[dati_5_strutture_interne]]).

**Approfondimento:** [[righe_1_modello]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Gestore righe|Gestore righe]] · [[schede_componenti#Gestore LED|Gestore LED]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Cambio di modo

```mermaid
flowchart TB
    A([Richiesta: riga, modo]) --> B{Riga bloccata da Sicurezza?}
    B -- sì --> E([Errore: bloccata])
    B -- no --> C[Supervisore: cambio permesso?]
    C --> D{Sì?}
    D -- no --> E2([Errore: vietato])
    D -- sì --> F[Stato: in cambio]
    F --> G[HAL: Hi-Z]
    G --> H[Attendi assestamento<br/><small>1 ms</small>]
    H --> I[HAL: nuovo modo]
    I --> J[Rileggi la riga]
    J --> K{Come atteso?}
    K -- sì --> L[Stato: collegata, aggiorna la rete]
    K -- no --> M[HAL: Hi-Z, stato: guasto]
    L & M --> N[Avvisa il Gestore LED]
    N --> O[Evento sul bus interno]
```

## Reti di righe

```mermaid
flowchart TB
    A([Riga collegata o staccata]) --> B[Ricalcola i gruppi di righe collegate insieme]
    B --> C[Assegna un colore per rete]
    C --> D([Avvisa Supervisore e Gestore LED])
```

## Gestore LED

```mermaid
flowchart TB
    A([Ogni periodo o cambio]) --> B[Per ogni riga]
    B --> C{Stato}
    C -- guasto --> D[Lampeggio errore]
    C -- collegata --> E[Colore del modo o della rete]
    C -- libera --> F[Colore tenue]
    D & E & F --> G{Attività recente?}
    G -- sì --> H[Lampeggio di attività]
    G -- no --> I[Fisso]
    H & I --> J[Applica il tetto di luminosità e corrente]
    J --> K([HAL: scrivi i LED])
```

## Collegamenti
### Area 1 · Righe
- Funzionalità: [[funzionalita_blocchi#1 · Righe]]
- Componenti: [[blocchi_software#1 · Righe]]
- Flussi: [[flussi_1_righe]]
- Sequenze: [[sequenze_1_righe]]
- Dati: [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_5_strutture_interne]]
