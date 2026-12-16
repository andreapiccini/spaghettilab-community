---
tipo: architettura
livello: 8
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, interno, salute]
---

# 8.14 · Interno · Supervisore salute e diagnostica

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_13_alimentazione]] · Avanti: [[interno_15_avvio_impostazioni]]

**Usa:** record di log, scatola nera ([[dati_4_salvataggio]], [[dati_5_strutture_interne]]).

**Approfondimento:** [[log_1_log]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Supervisore salute e diagnostica|Supervisore salute e diagnostica]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Supervisore salute

```mermaid
flowchart TB
    A([Ogni periodo]) --> B[Per ogni parte registrata]
    B --> C{Segno di vita entro il tempo?<br/><small>entro il watchdog, 1 s</small>}
    C -- no --> F[[Riavvio pulito]]
    C -- sì --> D{Altre parti?}
    D -- sì --> B
    D -- no --> E{Memoria libera e carico nei limiti?}
    E -- no --> W[Avviso sul bus interno]
    E -- sì --> R
    W --> R[HAL: rinfresca il watchdog] --> A
```

## Riavvio pulito

```mermaid
flowchart TB
    A([Parte bloccata o errore grave]) --> B[Scrivi la causa nella scatola nera]
    B --> C[Righe in Hi-Z]
    C --> D[Contatore crash +1]
    D --> E([HAL: riavvio])
```

## Log

```mermaid
flowchart TB
    A([Log: livello, sorgente, id, argomenti]) --> B{Livello abilitato per la sorgente?}
    B -- no --> Z([Niente])
    B -- sì --> C[Crea il record con l'ora]
    C --> D{Anello pieno?}
    D -- sì --> E[Persi +1]
    D -- no --> F[Scrivi nell'anello]
    F --> G[Copia nella scatola nera]
    G --> H{Livello errore?}
    H -- sì --> I[Anche verso CAN]
    H -- no --> J
    I --> J{Flow collegato?}
    J -- sì --> K([Canale Flow])
```

## Collegamenti
### Area 7 · Sistema
- Funzionalità: [[funzionalita_blocchi#7 · Sistema]]
- Componenti: [[blocchi_software#7 · Sistema]]
- Flussi: [[flussi_7_sistema]]
- Sequenze: [[sequenze_7_sistema]]
- Interno: [[interno_15_avvio_impostazioni]] · [[interno_16_aggiornamento_firmware]]
- Dati: [[dati_4_salvataggio]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_4_salvataggio]]
- [[dati_5_strutture_interne]]
