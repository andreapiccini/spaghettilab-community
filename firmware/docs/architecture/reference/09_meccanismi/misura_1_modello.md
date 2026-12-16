---
tipo: architettura
livello: 9
area: [misura]
aggiornato: 2026-12-12
tags: [architettura, area/misura, firmware, meccanismi, misura]
---

# 9.8.1 · Misura e generatore · Modello

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[sicurezza_3_esempi]] · Avanti: [[misura_2_cattura]]

**Parte da:** [[interno_10_misura_generazione]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

La scheda può misurare cosa succede sulle righe e generare un segnale. Qui: cosa si può chiedere e come si condividono le risorse.

## Cosa si può misurare

| Misura | Risultato | Modo |
|--------|-----------|------|
| Livello | alto o basso | singola |
| Tensione | volt | singola o continua |
| Fronti, frequenza, durata impulsi | conteggio, hertz, secondi | finestra di tempo |
| Corrente e tensione delle uscite | ampere, volt | continua (sempre attiva, per la sicurezza) |
| Cattura | campioni nel tempo, con trigger | per Flow (oscilloscopio, analizzatore logico) |

## Cosa si può generare

| Uscita | Uso |
|--------|-----|
| Tensione di riferimento (DC o lenta, fino a ~1 kHz) | alimentare un ingresso di prova, soglie; esce da IO40 → filtro RC → colonna Y7 della matrice → riga in modo `NET` |
| Onda quadra (fino a 1 MHz) | clock, prove di frequenza; esce **direttamente dal pin del micro della riga**, riga in modo `OUTPUT` (il filtro RC del generatore non la lascerebbe passare) |

## Risorse

Le parti hardware che misurano o generano sono poche: vanno prenotate.

| Regola | Perché |
|--------|--------|
| Una misura prenota la risorsa e la libera alla fine | Due misure non si disturbano |
| La misura di sicurezza ha sempre la precedenza | La protezione non si ferma mai |
| Risorsa occupata: errore "occupata", nessuna attesa infinita | Il programma decide se riprovare |
| Il generatore ha un solo pilota alla volta | È una sola uscita |

## Stati di una risorsa

```mermaid
stateDiagram-v2
    [*] --> Libera
    Libera --> Prenotata: richiesta accettata
    Prenotata --> Attiva: misura o generazione avviata
    Attiva --> Libera: fine o stop
    Attiva --> Libera: programma fermato
```

Tutte le misure diventano segnali ([[segnali_1_modello]]): si possono usare nel programma, nel log, in Flow e su CAN.

## Collegamenti
- Comportamento atteso: flussi (cap. 5) — prima, per ripassare: [[flussi_3_misura]]
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_3_misura]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_10_misura_generazione]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D9 · Limiti di misura e generazione: **misura analogica 10 kS/s, digitale 1 MS/s; generatore DC lento + onda quadra fino a 1 MHz**
- D53 · Slot del firmware e buffer di cattura: **due slot uguali; cattura 512 KB**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
