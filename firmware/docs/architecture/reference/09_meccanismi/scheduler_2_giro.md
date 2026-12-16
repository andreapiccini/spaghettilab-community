---
tipo: architettura
livello: 9
area: [esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/esecuzione, firmware, meccanismi, scheduler]
---

# 9.2.2 · Scheduler · Il giro

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[scheduler_1_modello]] · Avanti: [[scheduler_3_attese]]

Il giro è il ciclo continuo dello scheduler. Qui: cosa succede, in che ordine, e come si evita che qualcuno resti indietro.

## Ordine nel giro

```mermaid
flowchart TB
    A([Inizio giro]) --> B[Leggi l'ora]
    B --> C[Smistatore: consegna i segnali in attesa]
    C --> D[Timer scaduti: pubblica i loro eventi]
    D --> E[Risvegli: chi aspettava diventa pronto]
    E --> F{Qualche pronto?}
    F -- sì --> G[Un turno a ogni pronto, a giro]
    G --> H{Giro troppo lungo?}
    H -- sì --> I[Avviso nel log]
    H -- no --> J
    I --> J[Segno di vita al Supervisore salute]
    F -- no --> K[Dormi fino al primo risveglio o al primo evento]
    K --> A
    J --> A
```

| Passo | Perché in questo punto |
|-------|------------------------|
| Smistatore prima dei turni | Chi viene risvegliato da un segnale gira già in questo giro |
| Timer prima dei risvegli | Un timer scaduto risveglia nello stesso giro |
| Turni a giro dopo l'ultimo servito | Nessun protothread resta indietro |
| Segno di vita a fine giro | Se il giro si blocca, il Supervisore salute se ne accorge |
| Dormire se nessuno è pronto | Consumo basso; un interrupt sveglia subito |

## Equità

| Situazione | Cosa succede |
|------------|--------------|
| Un protothread calcola senza fermarsi | Ceduto ogni N istruzioni, gli altri girano |
| Molti protothread pronti | Un turno ciascuno per giro |
| Un segnale arriva mentre un altro gira | Consegnato al giro successivo |

## Durata del giro

```mermaid
flowchart LR
    A["Giro"] --> B{"Durata oltre la soglia di avviso?"}
    B -- sì --> C["Avviso nel log e a Flow"]
    B -- no --> D["Ok"]
    E["Nessun segno di vita oltre il tempo del watchdog"] --> F["Supervisore salute: riavvio"]
```

## Collegamenti
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_2_scheduler]] · [[interno_14_salute_diagnostica]]
- Meccanismo, con regole ed esempi (cap. 9): [[segnali_2_consegna]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D12 · Avviso sulla durata del giro: **10 ms**
- D13 · Watchdog: **1 s**
- D11 · Ordine dello scheduler: **solo a giro in v1**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
