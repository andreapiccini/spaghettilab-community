---
tipo: architettura
livello: 9
area: [comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/comunicazione, firmware, meccanismi, flow, canale]
---

# 9.4.2 · Canale Flow · Messaggi e priorità

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[canale_1_collegamento]] · Avanti: [[canale_3_esempi]]

Le regole con cui i messaggi viaggiano nei due sensi.

## Richiesta e risposta

```mermaid
sequenceDiagram
    participant F as Flow
    participant S as Scheda
    F->>S: richiesta n. 41
    S-->>F: risposta n. 41 (ok o Errore)
    F->>S: richiesta n. 42
    Note over F: nessuna risposta entro il tempo
    F->>S: richiesta n. 42 ripetuta
    S-->>F: risposta n. 42 (non rieseguita)
```

| Regola | Dettaglio |
|--------|-----------|
| Ogni richiesta ha un numero | La risposta porta lo stesso numero |
| Ogni richiesta ha una risposta | ok, dato, oppure `Error` con codice |
| Ripetizione | Flow ripete con lo stesso numero; la scheda ricorda le ultime 8 risposte e non riesegue (D48) |
| Notifiche | Senza numero, la scheda le manda da sola |

## Messaggi grandi

```mermaid
flowchart LR
    A["Messaggio grande"] --> B["Pezzi con indice"]
    B --> C["Ogni pezzo: conferma"]
    C --> D["Ultimo: controllo di integrità totale"]
```

Pezzo mancante o fuori ordine: la scheda chiede di nuovo quel pezzo.

## Priorità in uscita

Se la coda verso Flow si riempie, si tiene il più importante.

| Priorità | Cosa | Se la coda è piena |
|----------|------|--------------------|
| 1 | Risposte ed errori | mai scartate |
| 2 | Guasti e sicurezza | mai scartati |
| 3 | Eventi | scartati per ultimi, contati |
| 4 | Valori | si tiene solo l'ultimo per segnale |
| 5 | Log e campioni | scartati per primi, "persi N" |

## Ingresso

| Caso | Cosa fa la scheda |
|------|-------------------|
| Pacchetto rovinato | scarta, `Error` |
| Messaggio sconosciuto | `Error` "non supportato" |
| Messaggio per un'altra scheda | tunnel su CAN |
| Messaggio non ammesso nello stato attuale | `Error` "stato" |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_2_protocollo_flow]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_5_canale_flow]]
- Per implementare (cap. 11) — più avanti: [[catalogo_errori]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D48 · Risposte ricordate per le ripetizioni: **8**
- D49 · Pezzi e coda di uscita verso Flow: **pezzi 512 B, coda 4 KB**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
