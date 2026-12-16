---
tipo: architettura
livello: 9
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, meccanismi, debug]
---

# 9.12.1 · Debug · Modello

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[log_3_esempi]] · Avanti: [[debug_2_breakpoint]]

**Parte da:** [[interno_17_controllo_debug]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

Il debug permette di fermare un programma, guardarci dentro e andare avanti un passo alla volta, sulla scheda o nel gemello digitale in Flow.

## Strumenti

| Strumento | Cosa fa |
|-----------|---------|
| Breakpoint | Ferma un protothread in un punto del codice |
| Breakpoint con condizione | Solo se una condizione è vera (valutata sulla scheda) |
| Breakpoint a conteggio | Solo alla N-esima volta |
| Solo log | Non ferma: scrive nel log e continua |
| Watchpoint | Scatta quando un segnale cambia o passa una soglia |
| Passo, Continua, Pausa | Controllo dell'esecuzione |
| Leggi variabili | Pila, locali, globali, segnali |

## Come si indica un punto

| Dato | Chi lo conosce |
|------|----------------|
| Protothread + posizione nel codice | la scheda |
| Riga del programma dell'utente | Flow, con la mappa tra codice e posizione |
| Id del breakpoint | dato dalla scheda |

La scheda non conosce il testo del programma: la traduzione la fa Flow.

## Stati del debug di un protothread

```mermaid
stateDiagram-v2
    [*] --> Libero
    Libero --> Fermo: breakpoint, watchpoint o Pausa
    Fermo --> Passo: Passo
    Passo --> Fermo: una istruzione eseguita
    Fermo --> Libero: Continua
    Fermo --> Libero: Flow scollegato
```

## Regole

| # | Regola |
|---|--------|
| B1 | La condizione di un breakpoint è un piccolo pezzo di bytecode in sola lettura |
| B2 | Fermare un protothread non ferma la sicurezza, né i blocchi di sistema |
| B3 | Senza debug attivo i controlli non costano nulla |
| B4 | Un breakpoint può essere un trigger per la cattura e il registratore |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_2_protocollo_flow]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_17_controllo_debug]] · [[interno_1_vm]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D19 · Breakpoint: **controllo a ogni istruzione solo con il debug attivo; fermare un protothread non ferma gli altri**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
