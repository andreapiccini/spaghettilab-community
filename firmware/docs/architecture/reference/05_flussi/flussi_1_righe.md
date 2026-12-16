---
tipo: architettura
livello: 5
area: [righe]
aggiornato: 2026-12-11
tags: [architettura, area/righe, firmware, flussi, righe]
---

# 5.1 · Flussi · Righe

[[00_indice|Indice]] · [[moc_flussi|Cap. 5 · Flussi]] · Indietro: [[moc_flussi]] · Avanti: [[flussi_2_sicurezza]]

## Configurare una riga
Richiesta di un modo (VCC, GND, ingresso, Hi-Z) da Flow o dal programma.

```mermaid
flowchart TB
    A([Richiesta: riga + modo]) --> B{Riga esiste?}
    B -- no --> E1[Errore: riga sconosciuta] --> R
    B -- sì --> C{Combinazione permessa?}
    C -- no --> E2[Errore: combinazione vietata] --> R
    C -- sì --> D{Modo diverso dall'attuale?}
    D -- no --> OK
    D -- sì --> F[[Cambio modo sicuro]]
    F --> OK[Aggiorna stato riga]
    OK --> L[[Aggiorna LED]]
    L --> R([Riporta esito])
```

## Cambio modo sicuro
Prima scollega, poi ricollega.

```mermaid
flowchart TB
    A([Nuovo modo]) --> B[Porta la riga in Hi-Z]
    B --> C[Attendi assestamento<br/><small>1 ms</small>]
    C --> D{Sicurezza dà il via?}
    D -- no --> E[Resta in Hi-Z] --> X[Errore: bloccato da Sicurezza]
    D -- sì --> F[Applica il nuovo modo]
    F --> G{Riga nello stato atteso?}
    G -- sì --> OK([Fatto])
    G -- no --> H[Torna in Hi-Z] --> Y[Errore: cambio fallito]
```

## Leggere una riga
Solo su righe in modo ingresso.

```mermaid
flowchart TB
    A([Richiesta di lettura]) --> B{Riga in modo ingresso?}
    B -- no --> E[Errore: modo non valido]
    B -- sì --> C{Digitale o analogica?}
    C -- digitale --> D[Leggi livello]
    C -- analogica --> F[Leggi tensione]
    D & F --> G[Aggiungi timestamp]
    G --> H([Restituisci valore])
```

## Bloccare le combinazioni vietate
Controllo fatto prima di ogni cambio.

```mermaid
flowchart TB
    A([Modo richiesto]) --> B[Guarda le righe già collegate<br/>sulla stessa rete]
    B --> C{Crea un collegamento vietato?<br/><small>es. VCC con GND</small>}
    C -- sì --> N([Vietata])
    C -- no --> D{Rispetta i limiti di Sicurezza?}
    D -- no --> N
    D -- sì --> S([Permessa])
```

## LED di stato

```mermaid
flowchart TB
    A([Cambia stato riga o evento]) --> B{Errore?}
    B -- sì --> C[Lampeggio di errore]
    B -- no --> D[Colore del modo]
    D --> E{Attività in corso?}
    E -- sì --> F[Lampeggio di attività]
    E -- no --> G[Fisso]
    C & F & G --> H([Aggiorna LED])
```

## Riportare stato ed errori a Flow

```mermaid
flowchart TB
    A([Cambio stato o errore]) --> B[Crea evento: riga, stato, errore, timestamp]
    B --> C[Pubblica sul bus interno]
    C --> D{Flow collegato?}
    D -- sì --> E[Inviato a Flow]
    D -- no --> F[Tenuto nel log]
```

## Riconoscimento del componente
Funzione futura, fuori dalla v1 (D55).

## Collegamenti
### Area 1 · Righe
- Funzionalità: [[funzionalita_blocchi#1 · Righe]]
- Componenti: [[blocchi_software#1 · Righe]]
- Sequenze: [[sequenze_1_righe]] (→ cap. 6)
- Interno: [[interno_9_gestore_righe]] (→ cap. 8)
- Dati: [[dati_5_strutture_interne]] (→ cap. 7)
