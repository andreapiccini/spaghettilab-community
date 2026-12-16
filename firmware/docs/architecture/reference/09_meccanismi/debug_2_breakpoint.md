---
tipo: architettura
livello: 9
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, meccanismi, debug]
---

# 9.12.2 · Debug · Breakpoint e passi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[debug_1_modello]] · Avanti: [[debug_3_esempi]]

Cosa succede quando la VM incontra un breakpoint e quando Flow chiede un passo.

## Arrivo a un breakpoint

```mermaid
flowchart TB
    A([VM: posizione con breakpoint]) --> B{Condizione vera?}
    B -- no --> C([Continua])
    B -- sì --> D{Conteggio raggiunto?}
    D -- no --> C
    D -- sì --> E{Azione}
    E -- "solo log" --> F[Log] --> C
    E -- ferma --> G[Protothread fermo, fuori dal turno]
    G --> H[StoppedAt a Flow: protothread, posizione, motivo]
    H --> I{Trigger collegati?}
    I -- sì --> J[Avvisa cattura e registratore]
```

## Watchpoint

```mermaid
flowchart LR
    A["Segnale pubblicato"] --> B{"Condizione del watchpoint?"}
    B -- sì --> C["Ferma il protothread indicato o solo log"]
    B -- no --> D["Niente"]
```

Il watchpoint è un iscritto al segnale ([[segnali_2_consegna]]): non rallenta il resto.

## Comandi

| Comando | Effetto |
|---------|---------|
| Passo | Esegue una istruzione, poi fermo di nuovo + `StoppedAt` |
| Continua | Torna pronto, lo scheduler lo riprende |
| Pausa | Ferma a fine istruzione |
| Leggi variabili | Solo con il protothread fermo |

## Collegamenti
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_17_controllo_debug]]
- Meccanismo, con regole ed esempi (cap. 9): [[scheduler_1_modello]]

