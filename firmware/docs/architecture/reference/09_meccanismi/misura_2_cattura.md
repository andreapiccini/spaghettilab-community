---
tipo: architettura
livello: 9
area: [misura]
aggiornato: 2026-12-11
tags: [architettura, area/misura, firmware, meccanismi, misura]
---

# 9.8.2 · Misura e generatore · Cattura e generazione

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[misura_1_modello]] · Avanti: [[misura_3_esempi]]

I due casi più complessi: la cattura con trigger e il generatore con verifica.

## Cattura con trigger

```mermaid
flowchart TB
    A([Cattura: righe, velocità, durata, trigger, quota prima del trigger]) --> B{Risorsa e buffer disponibili?}
    B -- no --> E([Errore])
    B -- sì --> C[Campiona di continuo in un anello]
    C --> D{Trigger?}
    D -- no --> C
    D -- sì --> F[Segna il punto del trigger]
    F --> G[Continua fino alla quota dopo il trigger]
    G --> H[Ferma]
    H --> I[Manda a Flow a blocchi, a bassa priorità]
    I --> J([Libera buffer e risorsa])
```

## Tipi di trigger

| Trigger | Esempio |
|---------|---------|
| Livello o fronte su una riga | salita sulla riga 3 |
| Soglia di tensione | sopra 2 V |
| Segnale del bus interno | evento "pulsante" |
| Evento di sistema | intervento di sicurezza, breakpoint |
| Comando | subito |

## Generatore

```mermaid
flowchart TB
    A([Genera: tipo, valore o frequenza]) --> B{Riga in rete con la linea del generatore?}
    B -- no --> E([Errore])
    B -- sì --> C{Valori possibili?}
    C -- no --> E
    C -- sì --> D[Avvia]
    D --> F{Riferimento?}
    F -- sì --> G[Misura il valore reale e pubblicalo]
    F -- no --> H[Pubblica la frequenza reale]
```

Il valore pubblicato è quello reale, non quello chiesto: il programma vede cosa arriva davvero sulla riga.

## Collegamenti
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_10_misura_generazione]]
- Meccanismo, con regole ed esempi (cap. 9): [[segnali_4_ponte_flow]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D9 · Limiti di misura e generazione: **misura analogica 10 kS/s, digitale 1 MS/s; generatore DC lento + onda quadra fino a 1 MHz**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
