---
tipo: architettura
livello: 9
area: [sistema]
aggiornato: 2026-12-11
tags: [architettura, area/sistema, firmware, meccanismi, firmware]
---

# 9.10.1 · Aggiornamento firmware · Slot e regole

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[avvio_3_esempi]] · Avanti: [[firmware_2_passi]]

**Parte da:** [[interno_16_aggiornamento_firmware]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

Il firmware si aggiorna sempre da Flow: via USB sulla scheda collegata (master), via CAN sulle altre. Sempre con due slot e ritorno automatico. Qui: gli slot e le regole.

## Slot

| Slot | Contenuto |
|------|-----------|
| Attivo | Firmware che gira |
| Libero | Dove si scrive il nuovo |

```mermaid
stateDiagram-v2
    [*] --> Confermato
    Confermato --> InScrittura: FirmwareBegin
    InScrittura --> Confermato: errore o annullato
    InScrittura --> DaProvare: FirmwareEnd, integrità ok
    DaProvare --> InProva: riavvio sul nuovo
    InProva --> Confermato: avvio completo, nuovo confermato
    InProva --> Ritorno: avvio non completato
    Ritorno --> Confermato: riavvio sul precedente
```

## Regole

| # | Regola |
|---|--------|
| F1 | Si scrive sempre nello slot che non gira |
| F2 | Durante l'aggiornamento il programma è fermo e le righe libere |
| F3 | Il nuovo firmware diventa definitivo solo se si avvia del tutto |
| F4 | Se non si avvia, al riavvio successivo si torna al precedente da solo |
| F5 | Programma, impostazioni e topologia restano; il programma riparte solo se compatibile con il nuovo firmware |
| F6 | Le schede senza USB si aggiornano via CAN dal master, con gli stessi due slot, prova e ritorno ([[firmware_2_passi#Altre schede via CAN]]) |
| F7 | I servizi usati per l'aggiornamento via CAN non cambiano mai tra versioni: una scheda vecchia si può sempre aggiornare |

## Compatibilità

| Controllo | Se fallisce |
|-----------|-------------|
| Firmware per questo hardware | rifiutato |
| Versione `isa` / `api_level` del programma salvato | programma non avviato, Flow avvisa di ricaricarlo |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_4_salvataggio]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_16_aggiornamento_firmware]]
- Scheda reale e standard (cap. 10) — più avanti: [[standard_scheda]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D51 · Controllo di integrità: **CRC-32 su pacchetti e pezzi, SHA-256 su programma e firmware completi**
- D52 · Firma del firmware: **in v1 solo SHA-256; firma Ed25519 in seguito**
- D60 · Aggiornamento firmware delle altre schede via CAN: **previsto in v1: Flow → master via USB → CAN → scheda destinataria, una scheda alla volta, servizi standard Cyphal**

Registro completo: [[00_indice#Registro delle decisioni|indice]]


## Realizzazione software FW-01

La barriera di aggiornamento non usa la cancellazione del programma: conserva
slot, impostazioni, topologia e l'eventuale VM collegata, ferma e con le righe
libere. Il middleware scrive solo dopo l'esito della barriera. In caso di errore
non riavvia automaticamente il programma. Se la VM non era caricata, rimane
inattiva; il programma persistente non viene cancellato. Un firmware ancora in
prova impedisce di sovrascrivere l'immagine di ritorno. SHA di trasporto e SHA
riletto dalla flash precedono la selezione dello slot. Conferma del primo avvio
e ritorno automatico sono implementati nel successivo FW-02; le prove sulla
scheda sono rimandate alla fase finale.
