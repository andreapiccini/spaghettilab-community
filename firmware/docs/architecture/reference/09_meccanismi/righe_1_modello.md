---
tipo: architettura
livello: 9
area: [righe]
aggiornato: 2026-12-11
tags: [architettura, area/righe, firmware, meccanismi, righe]
---

# 9.6.1 · Righe e matrice · Modello

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[caricatore_3_esempi]] · Avanti: [[righe_2_cambio]]

**Parte da:** [[interno_9_gestore_righe]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

Le righe sono il collegamento tra la scheda e la breadboard. Qui: cosa può fare una riga, cos'è la matrice e chi decide i modi.

## Modi di una riga

| Modo | Cosa fa | Chi lo usa |
|------|---------|------------|
| Libera | Scollegata (Hi-Z) | stato di riposo e di sicurezza |
| Alimentazione | Collegata alla tensione delle righe | alimentare un componente |
| Massa | Collegata a GND | massa di un componente |
| Ingresso | Il micro legge livello o tensione | pulsanti, sensori, misura |
| Uscita | Il micro scrive un livello o un segnale | LED, comandi, bus, impulsi |
| In rete | Collegata tramite la matrice a una linea comune | generatore, righe unite tra loro |

## La matrice

La matrice è un insieme di interruttori che collegano righe a linee comuni. Una linea comune unisce più righe in una **rete**.

```mermaid
flowchart LR
    R1["Riga 1"] --- M{{"Matrice"}}
    R2["Riga 5"] --- M
    R3["Riga 9"] --- M
    M --- L1["Linea comune A"]
    M --- L2["Linea comune del generatore"]
```

| Regola | Perché |
|--------|--------|
| Una rete ha al massimo un pilota (alimentazione, massa, uscita o generatore) | Due piloti diversi sulla stessa rete fanno un corto |
| La corrente su un interruttore della matrice ha un limite | Gli interruttori sono piccoli ([[mappa_hardware_backbone]] (→ cap. 10)) |

## Stati della riga

```mermaid
stateDiagram-v2
    [*] --> Libera
    Libera --> InCambio: nuovo modo
    InCambio --> Collegata: verifica ok
    InCambio --> Guasto: verifica fallita
    Collegata --> InCambio: nuovo modo
    Collegata --> Libera: libera
    Collegata --> Bloccata: intervento sicurezza
    Bloccata --> Collegata: ripartenza
    Guasto --> Libera: ripartenza
```

## Chi decide i modi

| Chi | Quando |
|-----|--------|
| Il programma | Le righe sono dichiarate nel pacchetto e applicate prima dell'avvio |
| Il programma, durante l'esecuzione | Con il servizio righe, entro le righe dichiarate |
| Flow, a mano | Solo in modalità manuale o di prova |
| Sicurezza | Stacca e blocca, non collega mai |

## Collegamenti
- Comportamento atteso: flussi (cap. 5) — prima, per ripassare: [[flussi_1_righe]]
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_1_righe]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_9_gestore_righe]]
- Meccanismo, con regole ed esempi (cap. 9): [[sicurezza_1_modello]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D8 · Assestamento al cambio di modo di una riga: **1 ms, poi verifica**
- D6 · Colonne Y0…Y6 della matrice e lettura CC della USB-C: **non usate in v1**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
