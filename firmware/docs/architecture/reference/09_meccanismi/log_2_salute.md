---
tipo: architettura
livello: 9
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, meccanismi, log, diagnostica]
---

# 9.11.2 · Log e diagnostica · Salute e diagnostica

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[log_1_log]] · Avanti: [[log_3_esempi]]

Il Supervisore salute controlla che ogni parte sia viva e che le risorse bastino.

## Segni di vita

```mermaid
flowchart TB
    A([Ogni periodo]) --> B[Per ogni parte registrata]
    B --> C{Segno di vita entro il tempo?}
    C -- no --> D[Scatola nera: chi si è bloccato]
    D --> E[Righe libere, riavvio]
    C -- sì --> F{Altre?}
    F -- sì --> B
    F -- no --> G[Rinfresca il watchdog hardware]
```

| Parte | Segno di vita |
|-------|---------------|
| Scheduler | a fine giro |
| Sicurezza | a ogni ciclo |
| Canale Flow, Ponte CAN | a ogni giro del loro ciclo |

Il watchdog hardware è l'ultima difesa: se si blocca anche il Supervisore salute, la scheda riparte.

## Diagnostica

| Dato | Dove si vede |
|------|--------------|
| Memoria libera, carico, durata del giro | segnali di sistema, Flow |
| Contatori: persi, errori CAN, errori bus, ripetizioni | segnali di sistema, Flow |
| Causa dell'ultimo riavvio e numero di crash | `Info` e scatola nera |
| Temperatura del micro, tensioni | segnali di sistema |

Tutto quello che è diagnostica è un segnale: si può guardare in Flow, mettere nel log o usare come trigger.

## Soglie

| Situazione | Effetto |
|------------|---------|
| Memoria o carico oltre la soglia | avviso |
| Parte senza segno di vita | riavvio pulito |
| Crash di fila oltre il limite | modalità sicura al riavvio |

## Collegamenti
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_14_salute_diagnostica]]
- Meccanismo, con regole ed esempi (cap. 9): [[scheduler_2_giro]] · [[avvio_1_modalita]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D13 · Watchdog: **1 s**
- D59 · Soglie di memoria e carico: **avviso all'80%, errore al 95%**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
