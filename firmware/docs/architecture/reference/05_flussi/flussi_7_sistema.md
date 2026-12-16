---
tipo: architettura
livello: 5
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, flussi, sistema]
---

# 5.7 · Flussi · Sistema

[[00_indice|Indice]] · [[moc_flussi|Cap. 5 · Flussi]] · Indietro: [[flussi_6_comunicazione]] · Avanti: [[moc_sequenze]]

## Avvio e scelta della modalità

```mermaid
flowchart TB
    A([Accensione]) --> B[Controlla l'hardware]
    B --> C{Hardware a posto?}
    C -- no --> REC([Modalità recupero])
    C -- sì --> D[Carica le impostazioni]
    D --> E{Crash ripetuti?<br/><small>3 di fila</small>}
    E -- sì --> SIC([Modalità sicura: niente programma utente])
    E -- no --> P{Programma salvato?}
    P -- sì --> N([Modalità normale])
    P -- no --> IDLE([Modalità idle: LED arcobaleno])
```

## Impostazioni

```mermaid
flowchart TB
    A([Comando da Flow]) --> B{Leggi o scrivi?}
    B -- leggi --> C([Restituisci il valore])
    B -- scrivi --> D{Valore valido?}
    D -- no --> E([Errore a Flow])
    D -- sì --> F[Salva in modo persistente]
    F --> G[Avvisa i blocchi interessati]
    G --> OK([Conferma a Flow])
```

## Aggiornamento firmware

```mermaid
flowchart TB
    A([Immagine da Flow via USB]) --> B[Scrivi nello slot libero]
    B --> C{Immagine valida?}
    C -- no --> E([Rifiuta e avvisa Flow])
    C -- sì --> D[Riavvia sulla nuova versione]
    D --> F{Parte e si conferma?}
    F -- sì --> OK([Nuova versione attiva])
    F -- no --> G[Torna alla versione precedente] --> H([Avvisa Flow al riavvio])
```

## Supervisione

```mermaid
flowchart TB
    A([Ogni periodo]) --> B{Ogni parte ha dato segno di vita?}
    B -- no --> R
    B -- sì --> C{Memoria e carico nei limiti?}
    C -- sì --> D[Rinfresca il watchdog] --> A
    C -- no --> W[Avviso a Flow] --> D
    R[Salva la causa nella scatola nera] --> S([Riavvio pulito])
```

## Diagnostica

```mermaid
flowchart TB
    A([Evento]) --> B[Scrivi nel log]
    B --> C[Copia nella scatola nera<br/>ultimi eventi]
    D([Riavvio dopo crash]) --> E[Leggi la scatola nera]
    E --> F[Manda a Flow quando si collega]
```

## Informazioni sulla scheda

```mermaid
flowchart TB
    A([Richiesta da Flow]) --> B[Raccogli versione, identificativo,<br/>capacità, tempo di accensione]
    B --> C([Rispondi a Flow])
```

## Collegamenti
### Area 7 · Sistema
- Funzionalità: [[funzionalita_blocchi#7 · Sistema]]
- Componenti: [[blocchi_software#7 · Sistema]]
- Sequenze: [[sequenze_7_sistema]] (→ cap. 6)
- Interno: [[interno_14_salute_diagnostica]] (→ cap. 8) · [[interno_15_avvio_impostazioni]] (→ cap. 8) · [[interno_16_aggiornamento_firmware]] (→ cap. 8)
- Dati: [[dati_4_salvataggio]] (→ cap. 7) · [[dati_5_strutture_interne]] (→ cap. 7)
