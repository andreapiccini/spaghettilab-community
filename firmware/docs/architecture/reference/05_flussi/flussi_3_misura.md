---
tipo: architettura
livello: 5
area: [misura]
aggiornato: 2026-12-11
tags: [architettura, area/misura, firmware, flussi, misura]
---

# 5.3 · Flussi · Misura e generazione

[[00_indice|Indice]] · [[moc_flussi|Cap. 5 · Flussi]] · Indietro: [[flussi_2_sicurezza]] · Avanti: [[flussi_4_dispositivi]]

## Controllo comune
Ogni funzione parte da qui: lavora solo su righe configurate correttamente.

```mermaid
flowchart TB
    A([Richiesta su una riga]) --> B{Riga nel modo giusto?}
    B -- no --> E([Errore: riga non configurata])
    B -- sì --> C{Risorsa hardware libera?}
    C -- no --> F([Errore: occupata])
    C -- sì --> OK([Procedi])
```

## Lettura digitale
Livello, fronti, frequenza, impulsi.

```mermaid
flowchart TB
    A([Richiesta]) --> B{Cosa misurare?}
    B -- livello --> C[Leggi livello]
    B -- fronti --> D[Registra i fronti con timestamp]
    B -- frequenza --> F[Conta i fronti in una finestra]
    B -- impulsi --> G[Misura durata alto e basso]
    C & D & F & G --> H([Pubblica il risultato])
```

## Lettura analogica

```mermaid
flowchart TB
    A([Richiesta]) --> B{Singola o continua?}
    B -- singola --> C[Leggi una volta] --> P([Pubblica])
    B -- continua --> D[Leggi a intervallo fisso]
    D --> E[Pubblica ogni valore]
    E --> F{Fermata?}
    F -- no --> D
    F -- sì --> Z([Fine])
```

## Cattura di campioni per Flow
Oscilloscopio semplice.

```mermaid
flowchart TB
    A([Richiesta: righe, velocità, durata, trigger]) --> B[Riserva il buffer]
    B --> C[Attendi il trigger]
    C --> D[Riempi il buffer]
    D --> E[Manda il blocco a Flow]
    E --> F{Ripetere?}
    F -- sì --> C
    F -- no --> G([Libera il buffer])
```

## Tensione di riferimento

```mermaid
flowchart TB
    A([Richiesta: valore]) --> B{Dentro i limiti?}
    B -- no --> E([Errore: fuori range])
    B -- sì --> C[Imposta l'uscita]
    C --> D[Verifica con una lettura]
    D --> OK([Pubblica il valore reale])
```

## Onda quadra

```mermaid
flowchart TB
    A([Richiesta: frequenza, duty]) --> B{Possibile su questa riga?}
    B -- no --> E([Errore: non supportata])
    B -- sì --> C[Avvia l'uscita]
    C --> D([Attiva finché non arriva lo stop])
```

Limiti iniziali (11/12): analogica 10 kS/s, digitale 1 MS/s, onda quadra fino a 1 MHz, cattura 512 KB (D9, D53).

## Collegamenti
### Area 3 · Misura e generazione
- Funzionalità: [[funzionalita_blocchi#3 · Misura e generazione]]
- Componenti: [[blocchi_software#3 · Misura e generazione]]
- Sequenze: [[sequenze_3_misura]] (→ cap. 6)
- Interno: [[interno_10_misura_generazione]] (→ cap. 8)
- Dati: [[dati_5_strutture_interne]] (→ cap. 7)
