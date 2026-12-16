---
tipo: architettura
livello: 9
area: [dispositivi, comunicazione, esecuzione]
aggiornato: 2026-12-11
tags: [architettura, area/dispositivi, area/comunicazione, area/esecuzione, firmware, meccanismi, segnali, esempio]
---

# 9.1.5 · Segnali interni · Esempi

[[00_indice|Indice]] · [[moc_meccanismi|Cap. 9 · Meccanismi]] · Indietro: [[segnali_4_ponte_flow]] · Avanti: [[scheduler_1_modello]]

Tre casi seguiti dall'inizio alla fine.

## 1 · Pulsante su un ingresso → LED

Il programma aspetta il fronte di un pulsante su una riga e accende un LED.

| Segnale | Tipo | Proprietario | Iscritto |
|---------|------|--------------|----------|
| `button_pressed` | evento | Accesso I/O (interrupt) | protothread "pulsante" (risveglio) |

```mermaid
sequenceDiagram
    participant HW as Hardware
    participant BSP as BSP
    participant B as Smistatore
    participant SC as Scheduler
    participant P as Protothread
    participant IO as Accesso I/O
    P->>B: aspetta button_pressed
    Note over P: in attesa
    HW->>BSP: fronte sul pin
    BSP->>BSP: ora + scrittura nell'anello
    BSP-->>B: c'è lavoro
    B->>B: smistamento, copia nella coda di P
    B->>SC: risveglia P
    SC->>P: esegui
    P->>IO: accendi LED
```

## 2 · Temperatura dalla scheda A alla scheda B

Il sensore è sulla scheda A, il programma che lo usa gira sulla B. Il programma non sa dov'è il sensore.

| Segnale | Tipo | Proprietario | Ruolo su A | Ruolo su B |
|---------|------|--------------|------------|------------|
| `temperature` | valore | driver su A | pubblicato | ricevuto |

```mermaid
sequenceDiagram
    participant D as Driver (A)
    participant BA as Smistatore A
    participant CA as Ponte CAN A
    participant CB as Ponte CAN B
    participant BB as Smistatore B
    participant P as Protothread (B)
    D->>BA: pubblica temperatura 23,5 °C, ora
    BA->>BA: salva, nessun iscritto locale
    BA->>CA: ruolo pubblicato
    CA->>CB: frame Valore (canale, valore, ora)
    CB->>CB: mittente = proprietario atteso
    CB->>BB: pubblica, ruolo ricevuto
    BB->>P: "cambiato"
    P->>BB: leggi: 23,5 °C, ora, qualità buona
```

## 3 · La scheda A sparisce

```mermaid
sequenceDiagram
    participant CB as Ponte CAN B
    participant BB as Smistatore B
    participant P as Protothread (B)
    participant F as Flow
    Note over CB: nessuna presenza da A oltre il tempo limite
    CB->>BB: temperatura: qualità non raggiungibile
    BB->>P: "cambiato"
    P->>BB: leggi: ultimo valore, qualità non raggiungibile
    Note over P: il programma decide cosa fare
    CB->>F: evento di sistema: scheda A sparita
```

## Collegamenti
- Blocchi: chi lo fa (cap. 4) — prima, per ripassare: [[esempio_temperatura_led]]
- Dialogo tra blocchi: sequenze (cap. 6) — prima, per ripassare: [[sequenze_4_dispositivi]] · [[sequenze_6_comunicazione]]



## Verifica riproducibile dell'esempio A → B (CAN-05)

Il test can_example_network avvia due processi con firmware completi e cinque
contesti deterministici per istanza. Un vero Client applica la topologia, carica
A via USB e B tramite servizio 200 e avvia i pacchetti nella rispettiva sessione.
I frame CAN prodotti dalle istanze attraversano un modello di arbitraggio per
ID e slot da 400 µs. Non vengono iniettati valori di successo al posto dei gestori
firmware. La variazione è nel registro del periferico I2C simulato su A.

Sono misurati separatamente registro disponibile → LED (massimo 26,7 ms osservato)
e publish → LED (0,6 ms osservato), anche cambiando la fase rispetto al polling.
28 °C esatti non accendono il LED; valori negativi e qualità non buona lo spengono.
Dopo 3,1 s senza A, B riporta temperatura non raggiungibile e driver LED locale
READY con uscita bassa. Un fault Safety non può soddisfare quell'asserzione.

Le misure sono del modello software a orologi iniziali allineati; non dimostrano
conversione del sensore, risposta termica o temporizzazione fisica. Rimangono
richiesti il riesame della sincronizzazione comune e le prove hardware alla fine.
