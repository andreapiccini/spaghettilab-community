---
tipo: architettura
livello: 9
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, meccanismi, log, diagnostica]
---

# 9.11.1 · Log e diagnostica · Log

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[firmware_3_esempi]] · Avanti: [[log_2_salute]]

**Parte da:** [[interno_14_salute_diagnostica]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

Il log racconta cosa è successo, anche dopo un crash. Qui: com'è fatto un record, dove va e cosa sopravvive.

## Record

Un record è piccolo e binario: il testo sta in un dizionario in Flow.

| Campo | Contenuto |
|-------|-----------|
| Ora | µs dall'avvio |
| Livello | errore, avviso, info, dettaglio |
| Sorgente | blocco o protothread |
| Id messaggio | numero; Flow lo traduce in testo |
| Valori | pochi numeri |

## Dove va

```mermaid
flowchart LR
    R["Record"] --> A["Anello in memoria"]
    R --> B["Scatola nera<br/><small>sopravvive al riavvio</small>"]
    A --> F["Flow, se collegato"]
    R -->|errore| C["CAN, verso la scheda di Flow"]
    B -->|dopo un crash| P["Memoria permanente, al riavvio"]
```

| Posto | Quanto tiene | Sopravvive a |
|-------|--------------|--------------|
| Anello | gli ultimi record (grande) | niente |
| Scatola nera | gli ultimi ~200 record | riavvio, non spegnimento |
| Memoria permanente | la scatola nera dell'ultimo crash | spegnimento |

## Regole

| # | Regola |
|---|--------|
| G1 | Scrivere un record non blocca mai: se l'anello è pieno, "persi +1" |
| G2 | Livello abilitato per sorgente, da Flow |
| G3 | Si scrive in memoria permanente solo dopo un crash, al riavvio |
| G4 | Negli interrupt si scrive solo un record minimo |

## Registratore di segnali

Accanto al log, Flow può chiedere di registrare dei segnali nel tempo (valore + ora), con trigger come la cattura ([[misura_2_cattura]]).

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_4_salvataggio]] · [[dati_5_strutture_interne]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_14_salute_diagnostica]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D58 · Dimensioni di log e registratore: **anello del log 64 KB, registratore 512 KB in memoria esterna, scatola nera ~200 record**

Registro completo: [[00_indice#Registro delle decisioni|indice]]


## Limiti timestamp ricevuti e registratore · 15/12/2026

Il ponte CAN rifiuta origini oltre100ms nel futuro rispetto alla ricezione
ORIGINALE; una coda elaborata tardi non le rende valide. Entro100ms, limite
dell’incertezza dell’istantanea RPC, mantiene l’origine ma degrada GOOD a STALE,
anche per gli Eventi. Non riscrive l’ora del campione. Quattro nuovi casi hanno
riprodotto e corretto il difetto, compresi limiti100000/100001us e wrap16bit.
La compatibilità del dominio di ogni mittente, inclusa l’alias65536ms, resta
un audit separato: questo limite non la dimostra.

Il registratore usa l’osservatore SYSTEM_ACTION già previsto dal bus, con cursore
di pubblicazione64bit e generazione programma32bit completi. Prima poteva
scartare nuovi campioni dopo2^31 pubblicazioni globali o accettare una generazione
con gli stessi16bit finali prima della pulizia Runtime. Il limite iniziale resta
fisso: notifiche nuove fuori ordine vengono conservate. Record12B, Event24B,
anello512KiB e protocollo invariati. Stato statico di controllo192B sia prima
sia dopo: l’allineamento assorbe il cursore più largo.

Passano108/108 prove complete (149,09s),13/13 gruppi UBSan (28,64s), la prova
concorrente recorder_threads (0,34s) e tre compilazioni ESP32. Casi orologio:
17core e24collegamento; registratore13. I salti enormi dei contatori/generazioni
sono provati sul callback effettivo con un adattatore solo test: non simulano
miliardi di pubblicazioni reali. Passa inoltre lo stop automatico per durata
attraverso il wrap dell’ora32bit; il cursore di scaricamento32bit necessita
ancora prove esplicite dei propri limiti. Nessuna certificazione dell’intera
suite concorrente o di tempi fisici. Picco modello2088842/2097152B,8310 liberi,
riserva8192 invariata. Contatore102/106; altri audit e prove sulla scheda aperti.
