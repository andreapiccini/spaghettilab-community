---
tipo: architettura
livello: 8
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, debug, firmware, interno]
---

# 8.17 · Interno · Controllo debug

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_16_aggiornamento_firmware]] · Avanti: [[moc_meccanismi]]

**Approfondimento:** [[debug_1_modello]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Controllo debug|Controllo debug]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Breakpoint e watchpoint

```mermaid
flowchart TB
    A([Breakpoint: protothread, posizione, condizione, conteggio]) --> B{Posizione valida nel capitolo?}
    B -- no --> E([Errore])
    B -- sì --> C[Assegna un id e registra]
    C --> OK([Esito con id])
    W([Watchpoint: topic, condizione, azione]) --> X[Iscriviti al topic] --> OK
```

## Arrivo a un breakpoint

```mermaid
flowchart TB
    A([VM: posizione con breakpoint]) --> B{Condizione vera?}
    B -- no --> C([Continua])
    B -- sì --> D{Conteggio raggiunto?}
    D -- no --> C
    D -- sì --> F{Azione}
    F -- "solo log" --> G[Scrivi nel log] --> C
    F -- ferma --> H[Protothread in pausa]
    H --> I([StoppedAt a Flow])
```

## Passo, continua, pausa

```mermaid
flowchart TB
    A([Comando]) --> B{Quale?}
    B -- passo --> C[Esegui una istruzione] --> D[Pausa] --> E([StoppedAt a Flow])
    B -- continua --> F[Togli la pausa: torna pronto]
    B -- pausa --> G[Pausa a fine istruzione] --> E
```

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D19 · Breakpoint: **controllo a ogni istruzione solo con il debug attivo; fermare un protothread non ferma gli altri**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 5 · Esecuzione
- Funzionalità: [[funzionalita_blocchi#5 · Esecuzione]]
- Componenti: [[blocchi_software#5 · Esecuzione]]
- Flussi: [[flussi_5_esecuzione]]
- Sequenze: [[sequenze_5_esecuzione]]
- Interno: [[interno_1_vm]] · [[interno_2_scheduler]] · [[interno_7_caricatore]]
- Dati: [[dati_1_bytecode]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_2_protocollo_flow]]
