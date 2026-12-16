---
tipo: architettura
livello: 8
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, avvio, firmware, interno]
---

# 8.15 · Interno · Avvio, modalità e impostazioni

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_14_salute_diagnostica]] · Avanti: [[interno_16_aggiornamento_firmware]]

**Approfondimento:** [[avvio_1_modalita]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Gestore modalità|Gestore modalità]] · [[schede_componenti#Impostazioni|Impostazioni]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Gestore modalità all'avvio

```mermaid
flowchart TB
    A([Firmware avviato]) --> B[Leggi causa dell'ultimo riavvio]
    B --> C{Crash o watchdog?}
    C -- sì --> D[Copia la scatola nera in persistente]
    C -- no --> E
    D --> E[Avvia Sicurezza e Misura alimentazione]
    E --> F[Controllo hardware]
    F --> G{Ok?}
    G -- no --> REC([Recupero: solo Canale Flow e Sistema])
    G -- sì --> H[Carica impostazioni]
    H --> I{Crash ripetuti o richiesta modalità sicura?}
    I -- sì --> SIC([Sicura: tutto tranne il programma utente])
    I -- no --> J[Avvia comunicazione, bus, registro]
    J --> P{Programma salvato?}
    P -- sì --> K([Normale: Gestore programmi avvia l'ultimo pacchetto])
    P -- no --> IDLE([Idle: righe libere, LED arcobaleno])
```

## Impostazioni

```mermaid
flowchart TB
    A([Scrivi: chiave, valore]) --> B{Chiave ammessa per Flow?}
    B -- no --> E([Errore])
    B -- sì --> C{Tipo e intervallo validi?}
    C -- no --> E
    C -- sì --> D[Scrivi in persistente]
    D --> F{Scrittura riuscita?}
    F -- no --> E2([Errore di memoria])
    F -- sì --> G[Avvisa i blocchi che la usano]
    G --> OK([Conferma])
```

## Ripristino di fabbrica

```mermaid
flowchart TB
    A([Ripristino confermato]) --> B[Cancella tutte le chiavi tranne la calibrazione]
    B --> C[Cancella i pacchetti]
    C --> D([Riavvio])
```

## Collegamenti
### Area 7 · Sistema
- Funzionalità: [[funzionalita_blocchi#7 · Sistema]]
- Componenti: [[blocchi_software#7 · Sistema]]
- Flussi: [[flussi_7_sistema]]
- Sequenze: [[sequenze_7_sistema]]
- Interno: [[interno_14_salute_diagnostica]] · [[interno_16_aggiornamento_firmware]]
- Dati: [[dati_4_salvataggio]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_4_salvataggio]]
