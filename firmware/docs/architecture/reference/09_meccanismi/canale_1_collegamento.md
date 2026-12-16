---
tipo: architettura
livello: 9
area: [comunicazione]
aggiornato: 2026-12-11
tags: [architettura, area/comunicazione, firmware, meccanismi, flow, canale]
---

# 9.4.1 · Canale Flow · Collegamento

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[registro_4_esempi]] · Avanti: [[canale_2_messaggi]]

**Parte da:** [[interno_5_canale_flow]] (cap. 8), che descrive il componente da solo. Qui si scende di un passo: regole, stati, casi limite ed esempi con gli altri componenti.

Il Canale Flow porta i messaggi tra Flow e la scheda. Qui: come è fatto a strati e come nasce e finisce un collegamento.

## Strati del canale

```mermaid
flowchart TB
    M["Messaggi: Ciao, Carica…, Iscriviti…"] --> C["Codifica: Protocol Buffers"]
    C --> P["Pacchetti: COBS, delimitatore zero"]
    P --> U["Trasporto: USB CDC"]
```

| Strato | Fa | Standard ([[standard_scheda]] (→ cap. 10)) |
|--------|----|------------------------------|
| Trasporto | Porta byte | USB CDC |
| Pacchetti | Divide il flusso di byte in pacchetti, controlla integrità | COBS + controllo di integrità |
| Codifica | Trasforma un pacchetto in un messaggio con campi | Protocol Buffers |
| Messaggi | Richieste, risposte, notifiche | [[dati_2_protocollo_flow]] |

## Un canale, più trasporti

Lo strato "Trasporto" è l'unico che cambia. Tutto quello che sta sopra è uguale per ogni canale.

| Trasporto | Quando | Note |
|-----------|--------|------|
| USB CDC | v1 | il master verso Flow |
| CAN (tunnel) | v1 | Flow verso una scheda senza USB, tramite il master |
| Wi-Fi | futuro | stessi messaggi; MQTT per l'integrazione in rete |
| Bluetooth LE | futuro | stessi messaggi, collegamento da telefono o tablet |

| Regola per ogni canale | Perché |
|------------------------|--------|
| Stessi messaggi e stessa codifica | Flow e la scheda non cambiano |
| Stesso ponte verso il bus interno e stesse iscrizioni | Un segnale si osserva allo stesso modo da ogni canale |
| Sui canali radio: abbinamento e protezione contro i messaggi ripetuti (campo sicurezza) | Deciso l'8/12: obbligatori per Wi-Fi e BLE, assenti su USB e CAN |

## Stati del collegamento

```mermaid
stateDiagram-v2
    [*] --> Scollegato
    Scollegato --> Presentazione: arriva Ciao
    Presentazione --> Collegato: versioni compatibili, Info inviato
    Presentazione --> Scollegato: versioni incompatibili, Errore inviato
    Collegato --> Scollegato: nessun messaggio oltre il tempo limite o USB staccata
```

| Stato | Cosa accetta la scheda |
|-------|------------------------|
| Scollegato | solo `Hello` |
| Presentazione | solo `Hello` di nuovo |
| Collegato | tutti i messaggi |

Flow manda `Ping` se non ha altro da dire, così il collegamento resta vivo.

## Allo scollegamento

| Cosa | Effetto |
|------|---------|
| Programma | continua |
| Iscrizioni di Flow | tolte ([[segnali_4_ponte_flow]]) |
| Caricamento a metà | annullato, slot attivo intatto |
| Debug | breakpoint tolti, protothread fermi ripartono |

## Collegamenti
- Forma dei dati (cap. 7) — prima, per ripassare: [[dati_2_protocollo_flow]]
- Dentro il componente (cap. 8) — prima, per ripassare: [[interno_5_canale_flow]]
- Scheda reale e standard (cap. 10) — più avanti: [[standard_scheda]]

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D47 · Collegamento con Flow perso: **dopo 3 s senza messaggi; Ping ogni 1 s**
- D20 · Debug quando Flow si scollega: **si tolgono i breakpoint e il programma riparte**
- D76 · Wi-Fi e Bluetooth: **previsti; canali come gli altri, stessi messaggi e regole; ora solo HAL radio**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
