---
tipo: architettura
livello: 9
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, meccanismi, avvio]
---

# 9.9.2 · Avvio e modalità · Sequenza di avvio e impostazioni

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[avvio_1_modalita]] · Avanti: [[avvio_3_esempi]]

Cosa parte, in che ordine, e come si gestiscono le impostazioni.

## Ordine di avvio

```mermaid
flowchart TB
    A([Accensione o riavvio]) --> B[Righe libere: stato hardware di riposo]
    B --> C[Leggi la causa del riavvio]
    C --> D{Crash o watchdog?}
    D -- sì --> E[Salva la scatola nera, crash +1]
    D -- no --> F[Crash = 0]
    E & F --> G[Avvia misura alimentazione e sicurezza]
    G --> H[Controllo hardware]
    H --> I{Ok?}
    I -- no --> GU([Recupero])
    I -- sì --> J[Carica impostazioni]
    J --> K[Avvia canale Flow, CAN, bus interno]
    K --> L[Carica topologia e registro]
    L --> M{Crash oltre il limite?}
    M -- sì --> SI([Sicura])
    M -- no --> N{Programma attivo valido?}
    N -- sì --> NO([Normale: avvia il programma])
    N -- no --> AT([Idle: arcobaleno])
```

| Passo | Perché in questo punto |
|-------|------------------------|
| Righe libere per prime | Nessuna corrente prima che la sicurezza sia attiva |
| Sicurezza prima di tutto il resto | Protegge anche se il resto fallisce |
| Canale Flow prima del programma | Flow può sempre collegarsi, anche se il programma cade |
| Programma per ultimo | Trova tutto pronto |

## Controllo hardware

| Cosa | Esito se fallisce |
|------|-------------------|
| Chip di gestione delle righe rispondono | Recupero |
| Misura di corrente risponde | Recupero |
| Tensioni nei limiti | Recupero |
| LED | solo avviso |

## Impostazioni

| Regola | Dettaglio |
|--------|-----------|
| Solo da comandi di Flow | nessun file di configurazione |
| Solo chiavi ammesse, con tipo e intervallo | il resto è rifiutato |
| Chi usa un'impostazione viene avvisato quando cambia | niente riavvio necessario |
| Ripristino di fabbrica | cancella tutto tranne la calibrazione |

## Collegamenti
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_7_sistema]]
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_4_salvataggio]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_15_avvio_impostazioni]]

