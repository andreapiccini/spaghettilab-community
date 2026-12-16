---
tipo: architettura
livello: 9
area: [righe]
aggiornato: 2026-12-11
tags: [architettura, area/righe, firmware, meccanismi, righe]
---

# 9.6.2 · Righe e matrice · Cambio, reti e LED

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[righe_1_modello]] · Avanti: [[righe_3_esempi]]

Come si cambia il modo di una riga senza mai fare corti, come si tengono le reti e come i LED lo mostrano.

## Cambio di modo: prima stacca, poi collega

```mermaid
flowchart TB
    A([Richiesta: riga, modo]) --> B{Riga dichiarata nel programma?}
    B -- no --> E([Errore: non dichiarata])
    B -- sì --> C{Sicurezza permette?}
    C -- no --> E2([Errore: vietato o bloccata])
    C -- sì --> D[Libera la riga]
    D --> F[Attendi assestamento]
    F --> G[Applica il nuovo modo]
    G --> H[Rileggi la riga]
    H --> I{Come atteso?}
    I -- sì --> J[Collegata]
    I -- no --> K[Libera + guasto]
    J & K --> L[Aggiorna reti e LED, evento sul bus interno]
```

## Cambio di più righe insieme

| Regola | Perché |
|--------|--------|
| Prima si liberano tutte le righe che cambiano | Nessuno stato intermedio pericoloso |
| Poi si collegano, una alla volta, nell'ordine dichiarato | Il controllo vale per ogni passo |
| Se una fallisce, le altre restano come chiesto e si segnala quale | Il programma sa cosa è successo |

## Reti

```mermaid
flowchart TB
    A([Una riga entra o esce da una linea comune]) --> B[Ricalcola le reti]
    B --> C{Ogni rete ha al massimo un pilota?}
    C -- no --> D[Rifiuta il collegamento]
    C -- sì --> E[Dai un colore alla rete]
    E --> F([Avvisa Sicurezza e LED])
```

## LED delle righe

| Stato | Colore (personalizzabile da Flow) |
|-------|-----------------------------------|
| Libera | bianco tenue |
| Alimentazione / Massa / Ingresso / Uscita | colore del modo |
| In rete | colore comune della rete |
| Guasto | arancio lampeggiante |
| Attività | breve lampeggio |
| Modalità Idle (nessun programma) | arcobaleno che scorre lungo le righe |
| Modalità sicura | rosso pulsante lento su tutte le righe |

I LED hanno un tetto di luminosità e di corrente.

## Collegamenti
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_9_gestore_righe]]
- Meccanismo, con regole ed esempi (cap. 9): [[sicurezza_2_intervento]]
- Per implementare (cap. 11) — più avanti: [[macchine_a_stati]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D56 · Colori delle righe: **libera bianco tenue, guasto arancio lampeggiante, reti con colore comune; personalizzabili in Flow**
- D57 · Tetto dei LED: **regolabile; predefinito 10% di luminosità**
- D74 · LED per modalità: **sicura rosso pulsante lento, recupero rosso fisso, aggiornamento blu che avanza**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
