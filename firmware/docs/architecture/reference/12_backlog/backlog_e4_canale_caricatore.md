---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-12
tags: [backlog, firmware, implementazione, epic/e4]
---

# 12.5 · Backlog · E4 Canale Flow e caricatore

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e3_interprete_scheduler]] · Avanti: [[backlog_e5_righe_sicurezza]]

> **Milestone:** Flow carica, avvia, ferma ed elimina un programma; la scheda riparte da sola con l'ultimo.

**Prima di questo epic:** [[backlog_e3_interprete_scheduler|E3 Interprete e scheduler]]. Ticket: 11 · punti: 33.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 40 | [[backlog_e4_canale_caricatore#COM-01 · Codificare i messaggi con Protocol Buffers e COBS\|COM-01]] · Codificare i messaggi con Protocol Buffers e COBS | story | alta | 3 | FND-02 |
| 41 | [[backlog_e4_canale_caricatore#COM-02 · Ricevere e smistare i messaggi di Flow\|COM-02]] · Ricevere e smistare i messaggi di Flow | story | alta | 3 | COM-01 · HAL-08 |
| 42 | [[backlog_e4_canale_caricatore#COM-03 · Inviare risposte e notifiche con priorità\|COM-03]] · Inviare risposte e notifiche con priorità | story | alta | 2 | COM-01 · HAL-08 |
| 43 | [[backlog_e4_canale_caricatore#COM-04 · Ricomporre i messaggi grandi e ricordare le risposte\|COM-04]] · Ricomporre i messaggi grandi e ricordare le risposte | story | alta | 3 | COM-02 |
| 44 | [[backlog_e4_canale_caricatore#COM-05 · Gestire collegamento e scollegamento di Flow\|COM-05]] · Gestire collegamento e scollegamento di Flow | story | alta | 2 | COM-02 |
| 45 | [[backlog_e4_canale_caricatore#COM-06 · Collegare il bus interno a Flow\|COM-06]] · Collegare il bus interno a Flow | story | media | 3 | COM-03 · BUS-03 |
| 46 | [[backlog_e4_canale_caricatore#PRG-01 · Ricevere un pacchetto nello slot nuovo\|PRG-01]] · Ricevere un pacchetto nello slot nuovo | story | alta | 3 | COM-04 · HAL-10 |
| 47 | [[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto\|PRG-02]] · Verificare il pacchetto | story | alta | 5 | PRG-01 · VM-04 |
| 48 | [[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro\|PRG-03]] · Scambiare programma, provarlo e tornare indietro | story | alta | 5 | PRG-02 · SCH-04 · VM-06 |
| 49 | [[backlog_e4_canale_caricatore#PRG-04 · Eliminare il programma e andare in Idle\|PRG-04]] · Eliminare il programma e andare in Idle | story | alta | 2 | PRG-03 |
| 50 | [[backlog_e4_canale_caricatore#PRG-05 · Riavviare l'ultimo programma all'accensione\|PRG-05]] · Riavviare l'ultimo programma all'accensione | story | media | 2 | PRG-03 |

## Dipendenze

```mermaid
flowchart LR
    COM_01["COM-01"]
    COM_02["COM-02"]
    COM_03["COM-03"]
    COM_04["COM-04"]
    COM_05["COM-05"]
    COM_06["COM-06"]
    PRG_01["PRG-01"]
    PRG_02["PRG-02"]
    PRG_03["PRG-03"]
    PRG_04["PRG-04"]
    PRG_05["PRG-05"]
    FND_02 --> COM_01
    COM_01 --> COM_02
    HAL_08 --> COM_02
    COM_01 --> COM_03
    HAL_08 --> COM_03
    COM_02 --> COM_04
    COM_02 --> COM_05
    COM_03 --> COM_06
    BUS_03 --> COM_06
    COM_04 --> PRG_01
    HAL_10 --> PRG_01
    PRG_01 --> PRG_02
    VM_04 --> PRG_02
    PRG_02 --> PRG_03
    SCH_04 --> PRG_03
    VM_06 --> PRG_03
    PRG_03 --> PRG_04
    PRG_03 --> PRG_05
    BUS_03["BUS-03"]:::fuori
    FND_02["FND-02"]:::fuori
    HAL_08["HAL-08"]:::fuori
    HAL_10["HAL-10"]:::fuori
    SCH_04["SCH-04"]:::fuori
    VM_04["VM-04"]:::fuori
    VM_06["VM-06"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## COM-01 · Codificare i messaggi con Protocol Buffers e COBS

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | alta | 3 | [[backlog_e0_fondamenta#FND-02 · Generare le definizioni condivise con Flow\|FND-02]] | [[backlog_e4_canale_caricatore#COM-02 · Ricevere e smistare i messaggi di Flow\|COM-02]] · [[backlog_e4_canale_caricatore#COM-03 · Inviare risposte e notifiche con priorità\|COM-03]] |

**Obiettivo.** Ogni messaggio della tabella si codifica e decodifica; i pacchetti sono delimitati con COBS e hanno un controllo di integrità.

**Da leggere prima.** [[dati_10_campi_messaggi#Flow]] · [[dati_2_protocollo_flow#Regole]] · [[standard_scheda]] · [[canale_1_collegamento#Strati del canale]]

**Dove.** `middleware/message_codec`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `definitions/flow.proto` | prima riga `package sbb;`: così nanopb chiama i tipi `sbb_Frame`, `sbb_Event`, … ed evita lo scontro con i tipi del firmware che hanno lo stesso nome (`Event` del bus interno, `Capture`, …) |
| `lib/checksum/` (modulo nuovo in `lib/`) | `include/crc32.h`: `uint32_t crc32_update(uint32_t crc, const uint8_t *data, uint32_t len);` (polinomio `0xEDB88320`, inizio `0xFFFFFFFF`, finale invertito: uguale a `zlib.crc32` di Python) · `crc32.c` con una tabella di 256 voci |
| `middleware/message_codec/include/message_codec.h` | `#include "flow.pb.h"` · `#define CODEC_MAX_PACKET 600` · `ErrorCode message_codec_encode(const sbb_Frame *frame, uint8_t *out, uint16_t max, uint16_t *len);` · `ErrorCode message_codec_decode(const uint8_t *data, uint16_t len, sbb_Frame *frame);` · `ErrorCode message_codec_frame(const uint8_t *data, uint16_t len, uint8_t *out, uint16_t max, uint16_t *out_len);` (aggiunge CRC-32, codifica COBS, mette lo `0x00` finale) · `ErrorCode message_codec_unframe(const uint8_t *packet, uint16_t len, uint8_t *data, uint16_t max, uint16_t *data_len);` (`packet` senza lo `0x00`; CRC sbagliato o COBS rotto → `COM_INTEGRITY`) |
| `middleware/message_codec/message_codec.c` · `cobs.c` | `pb_encode` / `pb_decode` con `sbb_Frame_fields`; COBS secondo la definizione standard (un byte di "distanza dal prossimo zero" ogni al massimo 254 byte) |
| `middleware/message_codec/CMakeLists.txt` | `REQUIRES common generated nanopb checksum` |
| `test/message_codec/test_message_codec.c` | per ogni messaggio della tabella: riempi un `sbb_Frame` **`static`** (è grande, alcuni KB: mai sulla pila), codifica, decodifica, confronta campo per campo; pacchetti rotti; casi limite COBS (254 byte senza zeri, tutto zeri) |

**Strutture.**
- Involucro `Frame` e messaggi con campi e numeri: [[dati_10_campi_messaggi#Flow]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `encode` · `decode` | `Frame` · byte | byte · `Frame` | `COM_INVALID_MESSAGE` |
| `frame` · `unframe` | byte | pacchetto COBS · byte | `COM_INTEGRITY` |

**Algoritmo**

```mermaid
flowchart LR
    M["Messaggio"] --> P["Protocol Buffers"] --> C["+ CRC-32"] --> O["COBS + delimitatore"] --> U(["USB"])
```

**Passi suggeriti.**
1. `package sbb;` in `flow.proto`, rigenera.
2. `lib/checksum` con `crc32_update`; test contro un valore noto (`"123456789"` → `0xCBF43926`).
3. `encode` / `decode` con nanopb.
4. COBS e `frame` / `unframe`.
5. Test con ogni messaggio e con pacchetti rotti.

**Valori.** D51 (CRC-32 sui pacchetti). · D90.

**Non fare.** Smistamento ([[backlog_e4_canale_caricatore#COM-02 · Ricevere e smistare i messaggi di Flow|COM-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| ogni messaggio della tabella | codifica + decodifica | uguale all'originale |
| un byte cambiato | `unframe` | `COM_INTEGRITY` |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## COM-02 · Ricevere e smistare i messaggi di Flow

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | alta | 3 | [[backlog_e4_canale_caricatore#COM-01 · Codificare i messaggi con Protocol Buffers e COBS\|COM-01]] · [[backlog_e1_hal_bsp#HAL-08 · Realizzare la comunicazione USB\|HAL-08]] | [[backlog_e4_canale_caricatore#COM-04 · Ricomporre i messaggi grandi e ricordare le risposte\|COM-04]] · [[backlog_e4_canale_caricatore#COM-05 · Gestire collegamento e scollegamento di Flow\|COM-05]] · [[backlog_e8_sistema#SET-01 · Leggere e scrivere le impostazioni\|SET-01]] · [[backlog_e9_debug#DBG-01 · Mettere e togliere breakpoint\|DBG-01]] |

**Obiettivo.** I byte che arrivano dalla USB diventano messaggi che vanno al blocco giusto; la risposta porta lo stesso numero della richiesta.

**Da leggere prima.** [[interno_5_canale_flow#Ricezione]] · [[interno_5_canale_flow#Smistamento]] · [[canale_2_messaggi#Richiesta e risposta]] · [[canale_2_messaggi#Ingresso]] · [[dati_10_campi_messaggi#Messaggi]] · [[contesti_esecuzione]]

**Dove.** `middleware/flow_channel`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/flow_channel/include/flow_channel.h` | `typedef enum { CHANNEL_USB, CHANNEL_CAN_TUNNEL } FlowChannel;` · `typedef void (*FlowHandler)(FlowChannel channel, const sbb_Frame *request);` · `ErrorCode flow_channel_init(HalQueue *comm_queue);` · `ErrorCode flow_channel_on_usb(const UsbEvent *event);` · `ErrorCode flow_channel_round(void);` · `ErrorCode flow_channel_register(uint16_t body_tag, FlowHandler handler);` (un gestore per tipo di messaggio, `body_tag` = `sbb_Frame_<nome>_tag`) · `ErrorCode flow_channel_reply_result(FlowChannel channel, uint32_t request_id, ErrorCode code, uint32_t position);` |
| `middleware/flow_channel/flow_channel.c` | buffer di accumulo di 600 byte: ogni `USB_DATA` si aggiunge; a ogni `0x00` → `message_codec_unframe` + `message_codec_decode` in un `static sbb_Frame` → cerca il gestore per `which_body` nella tabella (64 voci) e lo chiama; nessun gestore → `Error` con `COM_UNKNOWN_MESSAGE`; pacchetto rotto o troppo lungo → `Error` con `COM_INVALID_MESSAGE` e si svuota il buffer. `Hello` lo gestisce `flow_channel` stesso: risponde `Info` (id unico da `hal_unique_id`, versione `FW_VERSION`, limiti da `decisions.h`) |
| `hal/system/include/hal_system.h` + realizzazioni | `ErrorCode hal_unique_id(uint64_t *id);` (MAC di fabbrica: `esp_efuse_mac_get_default` sul micro, valore fisso al PC) |
| `app/entry/contexts.c` | `round_comm`: `hal_queue_receive(queue_comm, &usb_event, 10000)`; se arrivato → `flow_channel_on_usb`; poi `flow_channel_round()` |
| `middleware/flow_channel/CMakeLists.txt` | `REQUIRES common generated message_codec internal_bus diagnostics comm platform_services system` |
| `test/flow_channel/test_flow_channel.c` | `sim_usb_inject` di un pacchetto codificato, `sim_step(CONTEXT_COMM)`, `sim_usb_take` e decodifica della risposta |

**Strutture.**
- Gruppi di messaggi: [[dati_2_protocollo_flow#Messaggi]]
- Un gestore gira nel contesto `comm`: se il lavoro va fatto in `runtime`, il gestore mette un `RuntimeCommand` con `scheduler_post_command` e la risposta la manda `runtime` con lo stesso `request_id` (D85)

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `on_receive` | byte da HAL | messaggio al blocco | `COM_INVALID_MESSAGE` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Byte da USB"]) --> B["Accumula fino al delimitatore"] --> C{"Integro?"}
    C -- no --> E["Scarta, Error a Flow"]
    C -- sì --> D["Decodifica"] --> F{"Campo scheda diverso da questa?"}
    F -- sì --> T["Ponte CAN: Tunnel (CAN-04)"]
    F -- no --> G["Smista per gruppo"] --> R(["Risposta con lo stesso numero"])
```

**Passi suggeriti.**
1. `hal_unique_id` (HAL e piattaforme).
2. Accumulo dei byte e delimitazione allo `0x00`.
3. Tabella dei gestori e `flow_channel_register`; i blocchi di `app` registrano i loro gestori nel loro `_init` (così `flow_channel` non dipende da `app`).
4. Gestore di `Hello` → `Info`; `flow_channel_reply_result`.
5. Collegamento in `round_comm` e test.

**Valori.** —

**Non fare.** Messaggi a pezzi ([[backlog_e4_canale_caricatore#COM-04 · Ricomporre i messaggi grandi e ricordare le risposte|COM-04]]), tunnel ([[backlog_e10_piu_schede#CAN-04 · Inoltrare i messaggi di Flow a un'altra scheda|CAN-04]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| `Hello` numero 7 | ricezione | `Info` numero 7 |
| pacchetto rotto | ricezione | `Error` con `COM_INVALID_MESSAGE` |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## COM-03 · Inviare risposte e notifiche con priorità

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | alta | 2 | [[backlog_e4_canale_caricatore#COM-01 · Codificare i messaggi con Protocol Buffers e COBS\|COM-01]] · [[backlog_e1_hal_bsp#HAL-08 · Realizzare la comunicazione USB\|HAL-08]] | [[backlog_e4_canale_caricatore#COM-06 · Collegare il bus interno a Flow\|COM-06]] · [[backlog_e8_sistema#LOG-03 · Mandare i log a Flow e scegliere i livelli\|LOG-03]] |

**Obiettivo.** Risposte e notifiche escono da una coda; se la coda è piena le risposte e i guasti passano prima delle notifiche meno importanti.

**Da leggere prima.** [[interno_5_canale_flow#Invio]] · [[canale_2_messaggi#Priorità in uscita]] · [[dati_10_campi_messaggi#Priorità in uscita]]

**Dove.** `middleware/flow_channel`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/flow_channel/include/flow_channel.h` | `typedef enum { PRIORITY_REPLY, PRIORITY_FAULT, PRIORITY_EVENT, PRIORITY_VALUES, PRIORITY_LOG } FlowPriority;` (ordine di [[dati_10_campi_messaggi#Priorità in uscita]]) · `ErrorCode flow_channel_send(FlowChannel channel, const sbb_Frame *frame, FlowPriority priority);` |
| `middleware/flow_channel/flow_channel.c` | coda di uscita di 4 KB divisa in pacchetti già codificati (`frame`) con la loro priorità; lucchetto (si chiama da ogni contesto). Coda piena: se il nuovo ha priorità più alta, toglie il pacchetto meno importante più vecchio; altrimenti `COM_QUEUE_FULL` e contatore persi. `flow_channel_round` manda con `hal_usb_send` finché la USB accetta (quello che non è accettato resta in testa) |
| `test/flow_channel/test_flow_channel.c` | test di accettazione con la USB simulata che accetta 0 byte finché il test non lo permette |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `send` | canale, `Frame` | — | `COM_QUEUE_FULL` (notifica persa) |

**Algoritmo**

```mermaid
flowchart TB
    A(["Risposta o notifica"]) --> B["Codifica"] --> C{"Coda piena?"}
    C -- sì --> D{"Risposta o guasto?"}
    D -- sì --> E["Togli una notifica meno importante"] --> F
    D -- no --> G["Scarta, persi +1"]
    C -- no --> F["In coda"] --> H(["HAL USB"])
```

**Passi suggeriti.**
1. Coda di uscita con priorità e lucchetto.
2. `flow_channel_send` (codifica + `frame` subito, nel contesto di chi chiama).
3. Invio in `flow_channel_round`.
4. Test.

**Valori.** D49 (coda di uscita 4 KB) · ordine delle priorità di [[dati_10_campi_messaggi#Priorità in uscita]] · `send` si chiama da ogni contesto (lucchetto).

**Non fare.** Raggruppamento dei valori ([[backlog_e4_canale_caricatore#COM-06 · Collegare il bus interno a Flow|COM-06]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| coda piena di notifiche | arriva una risposta | la risposta esce, una notifica persa |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## COM-04 · Ricomporre i messaggi grandi e ricordare le risposte

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | alta | 3 | [[backlog_e4_canale_caricatore#COM-02 · Ricevere e smistare i messaggi di Flow\|COM-02]] | [[backlog_e4_canale_caricatore#PRG-01 · Ricevere un pacchetto nello slot nuovo\|PRG-01]] · [[backlog_e7_misura_generatore#MEAS-03 · Catturare con trigger e mandare a Flow\|MEAS-03]] · [[backlog_e10_piu_schede#CAN-04 · Inoltrare i messaggi di Flow a un'altra scheda\|CAN-04]] · [[backlog_e11_aggiornamento_firmware#FW-01 · Ricevere il firmware via USB\|FW-01]] |

**Obiettivo.** I messaggi grandi arrivano a pezzi con indice; un pezzo perso si richiede; una richiesta ripetuta riceve la stessa risposta senza essere rifatta.

**Da leggere prima.** [[interno_5_canale_flow#Ricomposizione]] · [[canale_2_messaggi#Messaggi grandi]] · [[canale_2_messaggi#Richiesta e risposta]] · [[canale_3_esempi]] · [[dati_10_campi_messaggi#Messaggi]]

**Dove.** `middleware/flow_channel`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/flow_channel/flow_channel.c` | **pezzi**: per `LoadChunk` e `FirmwareChunk` un indice atteso (`expected`, messo a 0 da `LoadBegin` / `FirmwareBegin`); pezzo con `index` ≠ `expected` → scartato e `Ack(expected)`; pezzo giusto → CRC-32 del pezzo (`crc32`) controllato, gestore chiamato, `expected++`, `Ack(expected)`. **Memoria delle risposte**: anello di 8 voci `{ request_id; uint16_t len; uint8_t packet[600]; }`; ogni risposta con `request_id` ≠ 0 si salva; una richiesta con un `request_id` già nell'anello → si rimanda il pacchetto salvato e il gestore **non** si chiama |
| `test/flow_channel/test_flow_channel.c` | test di accettazione |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| ricomposizione | pezzo con indice | pezzo al destinatario + conferma | `COM_MISSING_CHUNK` |
| memoria delle risposte | numero richiesta | risposta già data | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Pezzo con indice"]) --> B{"Indice atteso?"}
    B -- no --> E["Chiedi di nuovo il pezzo"]
    B -- sì --> C["Al destinatario"] --> D["Conferma"] --> F{"Ultimo?"}
    F -- sì --> G(["Controllo di integrità totale"])
```

**Passi suggeriti.**
1. Indice atteso e `Ack` per i pezzi.
2. Controllo del CRC del pezzo.
3. Memoria delle ultime 8 risposte e richiesta ripetuta.
4. Test.

**Valori.** D48 (8 risposte ricordate) · D49 (pezzi 512 B).

**Non fare.** Cosa fa il destinatario con i pezzi ([[backlog_e4_canale_caricatore#PRG-01 · Ricevere un pacchetto nello slot nuovo|PRG-01]], [[backlog_e11_aggiornamento_firmware#FW-01 · Ricevere il firmware via USB|FW-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| pezzi 0, 1, 3 | arriva il 3 | `Ack(next_index = 2)`, pezzo 3 scartato |
| richiesta numero 12 ripetuta | ricezione | stessa risposta, nessuna doppia esecuzione |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## COM-05 · Gestire collegamento e scollegamento di Flow

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | alta | 2 | [[backlog_e4_canale_caricatore#COM-02 · Ricevere e smistare i messaggi di Flow\|COM-02]] | [[backlog_e9_debug#DBG-05 · Pulire il debug quando Flow si scollega\|DBG-05]] · [[backlog_e12_radio#RAD-02 · Collegare Flow via Wi-Fi\|RAD-02]] · [[backlog_e12_radio#RAD-03 · Collegare Flow via Bluetooth\|RAD-03]] |

**Obiettivo.** La scheda sa se Flow è collegato; dopo 3 s senza messaggi considera Flow scollegato e fa pulizia.

**Da leggere prima.** [[canale_1_collegamento#Stati del collegamento]] · [[canale_1_collegamento#Allo scollegamento]] · [[canale_3_esempi]]

**Dove.** `middleware/flow_channel`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/flow_channel/include/flow_channel.h` | `typedef void (*LinkHook)(uint8_t linked);` · `ErrorCode flow_channel_on_link(LinkHook hook);` (fino a 4 ganci: debug, Flow iscritto, caricatore…) · `ErrorCode flow_channel_linked(uint8_t *linked);` |
| `middleware/flow_channel/flow_channel.c` | `last_rx_us` aggiornato a ogni messaggio valido; in `flow_channel_round`: collegato e `ora − last_rx_us` > 3 s → scollegato. Al cambio: pubblica `flow_link` (`0x0008`), `diagnostics_log` `0xF006` / `0xF007`, chiama i ganci. `USB_DISCONNECTED` dalla HAL → scollegato subito. Gestore `Ping` → `Pong` con `hal_time_us()` |
| `test/flow_channel/test_flow_channel.c` | test di accettazione con `sim_advance_us` |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| stato del collegamento | — | collegato / scollegato | — |

**Algoritmo**

```mermaid
flowchart LR
    A["Scollegato"] -- Hello --> B["Collegato"]
    B -- "3 s senza messaggi" --> A
    B -- "Ping" --> P["Pong"] --> B
```

**Passi suggeriti.**
1. Stato e timeout di 3 s.
2. Topic, log e ganci al cambio.
3. `Ping` / `Pong`.

**Valori.** D47 (scollegato dopo 3 s, Ping ogni 1 s).

**Non fare.** Togliere i breakpoint ([[backlog_e9_debug#DBG-05 · Pulire il debug quando Flow si scollega|DBG-05]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| collegato | 3 s senza messaggi | scollegato, evento sul bus interno |
| `Ping` | ricezione | `Pong` con l'ora della scheda |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## COM-06 · Collegare il bus interno a Flow

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | media | 3 | [[backlog_e4_canale_caricatore#COM-03 · Inviare risposte e notifiche con priorità\|COM-03]] · [[backlog_e2_bus_interno#BUS-03 · Applicare i filtri per iscritto\|BUS-03]] | [[backlog_e8_sistema#LOG-04 · Registrare i segnali\|LOG-04]] |

**Obiettivo.** Flow si iscrive a segnali, riceve i valori a gruppi, scrive valori ed emette eventi come un iscritto qualsiasi.

**Da leggere prima.** [[segnali_4_ponte_flow#I due ruoli di Flow]] · [[segnali_4_ponte_flow#Messaggi]] · [[segnali_4_ponte_flow#Uscita verso Flow]] · [[segnali_4_ponte_flow#Ingresso da Flow]] · [[segnali_4_ponte_flow#Flow si scollega]] · [[dati_10_campi_messaggi#Messaggi]]

**Dove.** `middleware/flow_channel` + `middleware/internal_bus`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/flow_channel/flow_channel.c` | all'`init`: `internal_bus_add_subscriber(OWNER_FLOW, FLOW, NULL, &flow_sub)`. Gestore `Subscribe`: contatore delle iscrizioni di Flow (massimo 64, oltre `BUS_TOO_MANY_SUBSCRIPTIONS`), `internal_bus_subscribe` con il filtro (`max_rate_hz` → `min_interval_us`), oppure `internal_bus_unsubscribe` se `unsubscribe`. In `flow_channel_round`, ogni 50 ms: per ogni topic valore iscritto con `internal_bus_changed` vero → un `Value`; si manda `Values` quando passano 50 ms o si arriva a 1 KB; gli eventi (`internal_bus_next_event(flow_sub)`) escono subito come `sbb_Event`. Gestori `Write` (solo topic con `TOPIC_FLAG_WRITABLE`, altrimenti `BUS_NOT_OWNER`) ed `Emit`: `internal_bus_publish` con `OWNER_FLOW`. Gancio di scollegamento: togli tutte le iscrizioni di Flow |
| `test/flow_channel/test_flow_channel.c` | test di accettazione |

**Strutture.**
- Messaggi `Subscribe`, `Values`, `Event`, `Write`, `Emit`: [[dati_10_campi_messaggi#Messaggi]]
- Flow è un `Subscriber` di tipo `FLOW`; "scrivibile da Flow" = bit1 di `Topic.flags`: [[dati_5_strutture_interne#Topic del bus interno]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| iscrizione di Flow | topic, frequenza massima, filtri | — | `BUS_UNKNOWN_TOPIC` |
| gruppo di valori | — | `Values` ogni 50 ms o 1 KB | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Valore per Flow"]) --> B["Aggiungi al gruppo"] --> C{"50 ms passati o 1 KB pieno?"}
    C -- sì --> D(["Values a Flow"])
    W(["Write da Flow"]) --> X{"Topic scrivibile da Flow?"}
    X -- sì --> Y["publish"]
    X -- no --> Z(["Error"])
```

**Passi suggeriti.**
1. Iscritto Flow e gestore `Subscribe`.
2. Gruppi `Values` ogni 50 ms o 1 KB; eventi subito.
3. `Write` ed `Emit`.
4. Pulizia allo scollegamento.

**Valori.** D31 (50 ms o 1 KB) · D32 (64 segnali osservati).

**Non fare.** Registratore di segnali ([[backlog_e8_sistema#LOG-04 · Registrare i segnali|LOG-04]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| Flow iscritto a 3 segnali | 1 s | ~20 messaggi `Values` |
| 65° iscrizione | richiesta | `BUS_TOO_MANY_SUBSCRIPTIONS` |
| Flow scollegato | dopo | nessun invio, iscrizioni tolte |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## PRG-01 · Ricevere un pacchetto nello slot nuovo

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | alta | 3 | [[backlog_e4_canale_caricatore#COM-04 · Ricomporre i messaggi grandi e ricordare le risposte\|COM-04]] · [[backlog_e1_hal_bsp#HAL-10 · Realizzare la memoria persistente e gli slot\|HAL-10]] | [[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto\|PRG-02]] |

**Obiettivo.** Il pacchetto mandato da Flow arriva a pezzi nello slot libero, senza toccare il programma che sta girando.

**Da leggere prima.** [[interno_7_caricatore#Ricezione]] · [[caricatore_1_ricezione#Due slot]] · [[caricatore_1_ricezione#Stati del caricamento]] · [[caricatore_1_ricezione#Controlli]] · [[dati_7_codifica_bytecode#Pacchetto]] · [[dati_10_campi_messaggi#Messaggi]]

**Dove.** `app/program_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `lib/checksum/include/sha256.h` · `sha256.c` | `typedef struct { uint32_t state[8]; uint64_t bits; uint8_t buffer[64]; uint8_t used; } Sha256;` · `void sha256_init(Sha256 *s);` · `void sha256_update(Sha256 *s, const uint8_t *data, uint32_t len);` · `void sha256_final(Sha256 *s, uint8_t digest[32]);` (algoritmo FIPS 180-4; test con il vettore `"abc"`) |
| `app/program_manager/include/program_manager.h` | `ErrorCode program_manager_init(void);` (registra i gestori di `LoadBegin`, `LoadChunk`, `LoadEnd`, `Start`, `Stop`, `Delete`, `Status`) · `ErrorCode program_manager_state(PackageState *state);` |
| `app/program_manager/loader.c` | stato del caricamento (`PackageState` di [[macchine_a_stati]], enum in `sbb_types.h`). `LoadBegin`: `total_size` > 128 KB → `PRG_TOO_LARGE`; `isa_major` ≠ 1 → `PRG_INCOMPATIBLE`; slot nuovo = l'altro rispetto a `package_active_slot` (chiave `0x0050`, `0xFF` = nessuno → slot 0); `hal_storage_erase` dell'intera partizione; `sha256_init`. `LoadChunk`: `hal_storage_write` a `index × 512`, `sha256_update`. `LoadEnd`: `sha256_final` confrontato con quello di `LoadBegin` → `PRG_INTEGRITY`; poi verifica ([[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto\|PRG-02]]). Gancio di scollegamento di Flow → stato iniziale, slot nuovo ignorato |
| `app/program_manager/CMakeLists.txt` | `REQUIRES common generated flow_channel storage checksum diagnostics scheduler interpreter` |
| `test/program_manager/test_loader.c` | caricamento completo con la USB simulata e un pacchetto dell'assembler |

**Strutture.**
- `PackageState`: [[macchine_a_stati]]
- Intestazione: [[dati_1_bytecode#Formato del pacchetto]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `load_begin` · `load_chunk` · `load_end` | dimensione, versioni · indice, dati · — | esito | `PRG_TOO_LARGE`, `PRG_INCOMPATIBLE`, `PRG_INTEGRITY` |

**Algoritmo**

```mermaid
flowchart TB
    A(["LoadBegin"]) --> B{"Dimensione e versioni ok?"}
    B -- no --> R(["Rifiuto con motivo"])
    B -- sì --> C["Cancella lo slot nuovo"]
    E(["LoadChunk"]) --> F["Scrivi all'indice"]
    G(["LoadEnd"]) --> H{"SHA-256 ok?"}
    H -- no --> R
    H -- sì --> V(["Verifica: PRG-02"])
```

**Passi suggeriti.**
1. `sha256` in `lib/checksum`.
2. Stati e gestore `LoadBegin` con i controlli.
3. `LoadChunk` con scrittura e SHA-256 progressivo.
4. `LoadEnd` con il confronto.
5. Annullamento allo scollegamento.
6. Nota da misurare al banco: mentre la flash si cancella o si scrive, il micro sospende la cache e anche `runtime` si ferma qualche ms; misura quanto e scrivilo nel ticket.

**Valori.** 64 KB di codice per slot · D51 (SHA-256 sul pacchetto).

**Non fare.** Verifica del contenuto ([[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto|PRG-02]]), scambio ([[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro|PRG-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| pacchetto valido | caricamento | slot nuovo scritto, programma attuale ancora in esecuzione |
| pacchetto di 70 KB | `LoadBegin` | `PRG_TOO_LARGE` |
| USB staccata a metà | — | slot nuovo scartato, programma attuale invariato |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## PRG-02 · Verificare il pacchetto

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | alta | 5 | [[backlog_e4_canale_caricatore#PRG-01 · Ricevere un pacchetto nello slot nuovo\|PRG-01]] · [[backlog_e3_interprete_scheduler#VM-04 · Eseguire salti, chiamate e ritorni\|VM-04]] | [[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro\|PRG-03]] |

**Obiettivo.** Prima di eseguirlo, la scheda controlla che il pacchetto sia sicuro: intestazione, risorse, codici, salti, tipi, limiti.

**Da leggere prima.** [[dati_7_codifica_bytecode#Regole della verifica]] · [[interno_7_caricatore#Verifica]] · [[dati_1_bytecode#Isolamento]] · [[dati_1_bytecode#Compatibilità]]

**Dove.** `app/program_manager` (verifica)

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/program_manager/include/program_manager.h` | `ErrorCode program_manager_verify(const uint8_t *package, uint32_t size, uint32_t *error_position);` (pubblica: la usano anche [[backlog_e4_canale_caricatore#PRG-05 · Riavviare l'ultimo programma all'accensione\|PRG-05]] e i test) |
| `app/program_manager/verify.c` | una funzione `static` per regola: `check_header` (V1), `check_limits` (V2), `check_codes` (V3: ogni byte di codice è l'inizio di un'istruzione valida, `opcode_table`), `check_jumps` (V4: destinazioni dentro il capitolo e all'inizio di un'istruzione), `check_indexes` (V5: locali < 16, globali < 256, costanti, funzioni dello stesso capitolo, buffer), `check_flow` (V6), `check_resources` (V7: righe 0–15, `RowMode` valido, bus e indirizzi permessi). **V6**: per ogni capitolo, una lista di lavoro di posizioni da visitare; a ogni posizione si salva lo stato `{ altezza pila; tipo di ogni posto della pila (int/real); tipo dei 16 locali }` (array grande quanto il codice del capitolo, nella memoria grande); visitando un'istruzione si applica il suo effetto (`opcode_table` + tipi della tabella di [[dati_7_codifica_bytecode#Istruzioni]]); se una posizione è già stata visitata con uno stato diverso → errore lì. Globali: array di 256 tipi "non ancora visto"; il primo `STORE_G` fissa il tipo |
| `test/program_manager/test_verify.c` | un pacchetto `.sbs` sbagliato apposta per ogni riga di accettazione e per ogni regola V1–V7 |

**Strutture.**
- Regole V1–V7 e formato: [[dati_7_codifica_bytecode#Regole della verifica]] · [[dati_7_codifica_bytecode#Pacchetto]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `verify` | slot nuovo | valido, oppure errore con posizione | `PRG_VERIFY_FAILED`, `PRG_INCOMPATIBLE`, `PRG_LIMITS` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Slot nuovo"]) --> B{"Intestazione valida?"}
    B -- no --> E(["Errore con posizione"])
    B -- sì --> C{"Risorse esistono e permesse?"}
    C -- no --> E
    C -- sì --> D{"Per ogni capitolo: codici validi,<br/>salti dentro il capitolo?"}
    D -- no --> E
    D -- sì --> F{"Tipi e pila corretti?"}
    F -- no --> E
    F -- sì --> G{"Limiti rispettati?"}
    G -- no --> E
    G -- sì --> OK(["Valido"])
```

**Passi suggeriti.**
1. V1 e V2.
2. V3 con `opcode_table`.
3. V4 e V5.
4. V6: lista di lavoro e stato per posizione; prima solo l'altezza della pila, poi i tipi della pila, poi i locali, poi i globali.
5. V7.
6. Chiamata da `LoadEnd`: valido → stato "pronto per lo scambio", altrimenti `Result` con `PRG_VERIFY_FAILED` e posizione.

**Valori.** D18 (tipi verificati anche sulla scheda).

**Non fare.** Esecuzione.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| salto fuori dal capitolo | verifica | errore con posizione del salto |
| `isa` major diverso | verifica | `PRG_INCOMPATIBLE` |
| pila che può superare 32 | verifica | errore |
| pacchetto valido di prova | verifica | valido |
| un globale scritto intero in un capitolo e decimale in un altro | verifica | errore con posizione |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## PRG-03 · Scambiare programma, provarlo e tornare indietro

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | alta | 5 | [[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto\|PRG-02]] · [[backlog_e3_interprete_scheduler#SCH-04 · Eseguire avvia, ferma, pausa e misurare il giro\|SCH-04]] · [[backlog_e3_interprete_scheduler#VM-06 · Gestire le trap\|VM-06]] | [[backlog_e4_canale_caricatore#PRG-04 · Eliminare il programma e andare in Idle\|PRG-04]] · [[backlog_e4_canale_caricatore#PRG-05 · Riavviare l'ultimo programma all'accensione\|PRG-05]] · [[backlog_e6_io_dispositivi#DEV-01 · Costruire il registro dei dispositivi locali\|DEV-01]] |

**Obiettivo.** Il nuovo programma parte; se nei primi 5 s ha un errore si torna da solo al precedente; se va bene diventa quello attivo.

**Da leggere prima.** [[interno_7_caricatore#Scambio e ritorno]] · [[caricatore_2_cambio#Ordine dei passi]] · [[caricatore_2_cambio#Cosa sopravvive]] · [[caricatore_3_esempi]]

**Dove.** `app/program_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/program_manager/swap.c` | gestore `Start` dopo un caricamento valido → `RuntimeCommand` `CMD_SWAP` (nuovo in `scheduler.h`) con lo slot nuovo. In `runtime`, a fine giro: `CMD_STOP` interno, `row_manager_detach_all()` (stub), `internal_bus_remove_user_topics()`, `hal_storage_map` dello slot nuovo, `interpreter_load`, dichiarazione dei topic del pacchetto, `CMD_START`; stato "in prova" e ora di inizio. Per 5 s: una trap (iscritto di sistema su `0x0006`) o un intervento di Sicurezza (`0x0004`) → ritorno: stesso giro con lo slot vecchio, `Result` con `PRG_TRIAL_FAILED`. Passati 5 s senza errori → `hal_kv_set(0x0050, slot)`, `hal_kv_set` della chiave `package_sha256`, `Result` ok |
| `app/scheduler/include/scheduler.h` | `CMD_SWAP` in `RuntimeCommandKind`; `scheduler_set_command_handler(void (*handler)(const RuntimeCommand *))` per i comandi che non sono dello scheduler (lo scheduler non dipende da `program_manager`) |
| `test/program_manager/test_swap.c` | test di accettazione con due pacchetti di prova (uno sano, uno che divide per zero dopo 1 s) |
| `app/program_manager/CMakeLists.txt` | `REQUIRES` aggiunge `internal_bus row_manager io_access device_registry` |

**Strutture.**
- `PackageState`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| scambio | pacchetto valido | esito a Flow | `PRG_TRIAL_FAILED` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Pacchetto valido"]) --> B["Ferma a fine giro"] --> C["Righe in stato sicuro"] --> D["Carica slot nuovo"] --> E["Avvia"]
    E --> F{"Nessun errore in 5 s?"}
    F -- sì --> G["Slot nuovo = attivo"] --> OK(["Result ok"])
    F -- no --> H["Ferma, righe sicure"] --> I["Ricarica il precedente"] --> KO(["Result errore"])
```

**Passi suggeriti.**
1. `CMD_SWAP` e gestore dei comandi esterni nello scheduler.
2. Sequenza dello scambio in `runtime` (ordine di [[caricatore_2_cambio#Ordine dei passi]]).
3. Tempo di prova con i due iscritti di sistema.
4. Ritorno al precedente.
5. Conferma: chiavi dello slot attivo.

**Valori.** D16 (tempo di prova 5 s). · errore nei 5 s = trap di qualsiasi protothread o intervento di Sicurezza · lo scambio lo esegue `runtime` a fine turno (D85).

**Non fare.** Applicare le righe ([[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga|ROW-02]]: qui si chiama); registro dispositivi ([[backlog_e6_io_dispositivi#DEV-01 · Costruire il registro dei dispositivi locali|DEV-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| programma nuovo sano | 5 s | attivo, `Result` ok |
| programma nuovo che va in trap dopo 1 s | — | torna il precedente, `Result` errore |
| scambio | durante | nessun protothread vecchio e nuovo insieme |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## PRG-04 · Eliminare il programma e andare in Idle

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | alta | 2 | [[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro\|PRG-03]] | — |

**Obiettivo.** Il comando `Delete` di Flow ferma tutto, libera le righe, cancella i due slot e porta la scheda in Idle.

**Da leggere prima.** [[interno_7_caricatore#Eliminazione]] · [[caricatore_2_cambio#Eliminare il programma]] · [[avvio_1_modalita#Modalità]]

**Dove.** `app/program_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/program_manager/swap.c` | gestore `Delete` (senza `confirm` → `PRG_STATE_NOT_ALLOWED`) → `RuntimeCommand` `CMD_DELETE`; in `runtime`: stop, `row_manager_detach_all()`, `internal_bus_remove_user_topics()`, poi (di nuovo in `comm`, dove si può bloccare) `hal_storage_erase` dei due slot e `hal_kv_set(0x0050, 0xFF)`; stato `IDLE` |
| `middleware/internal_bus` | `internal_bus_remove_user_topics` (già nell'interfaccia: toglie i topic ≥ `0x0100`, le loro iscrizioni, ricostruisce l'indice) — se non c'è ancora, si scrive qui |
| `test/program_manager/test_swap.c` | test di accettazione |

**Strutture.**
- `BoardMode`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `delete` | conferma | stato Idle | `PRG_STATE_NOT_ALLOWED` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Delete"]) --> B["Ferma"] --> C["Righe libere"] --> D["Togli segnali utente e registro"] --> E["Cancella i due slot"] --> F(["Idle"])
```

**Passi suggeriti.**
1. `internal_bus_remove_user_topics` con il suo test.
2. Gestore `Delete` e `CMD_DELETE` in `runtime`.
3. Cancellazione degli slot in `comm` e chiave.
4. Test con riavvio simulato (`sim_restart`).

**Valori.** D75.

**Non fare.** Eliminare un singolo protothread (non previsto).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| programma in esecuzione | `Delete` | righe in Hi-Z, slot vuoti, stato Idle |
| riavvio dopo `Delete` | accensione | Idle |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## PRG-05 · Riavviare l'ultimo programma all'accensione

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E4 Canale Flow e caricatore | media | 2 | [[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro\|PRG-03]] | [[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio\|SYS-01]] |

**Obiettivo.** Alimentata senza PC, la scheda riparte con l'ultimo programma attivo.

**Da leggere prima.** [[caricatore_2_cambio#All'accensione]] · [[avvio_3_esempi]]

**Dove.** `app/program_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/program_manager/include/program_manager.h` | `ErrorCode program_manager_boot(void);` |
| `app/program_manager/swap.c` | `program_manager_boot`: `hal_kv_get(0x0050)`; `0xFF` → `IDLE`; altrimenti `hal_storage_map` dello slot, CRC-32 dell'intestazione (`crc32_update` dei byte da 16 a `total_size`), `program_manager_verify`; errore → `diagnostics_log(LOG_ERROR, …, PRG_INTEGRITY, slot, 0)` e `IDLE`; tutto bene → `RuntimeCommand` di avvio senza tempo di prova |
| `app/entry/entry.c` | in `firmware_start`, dopo gli `_init`: `program_manager_boot()` ([[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio\|SYS-01]] la sposterà nella scelta della modalità) |
| `test/program_manager/test_swap.c` | slot buono e slot rovinato (un byte cambiato nella memoria simulata) |

**Strutture.**
- Chiavi del pacchetto: [[dati_4_salvataggio#Impostazioni]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| avvio da slot attivo | — | programma in esecuzione | `PRG_INTEGRITY` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Accensione"]) --> B{"Slot attivo valido?"}
    B -- sì --> C["Verifica rapida dell'integrità"] --> D(["Avvia"])
    B -- no --> E(["Idle"])
```

**Passi suggeriti.**
1. `program_manager_boot`.
2. Chiamata in `firmware_start`.
3. Test al PC, poi prova sulla scheda senza PC.

**Valori.** D17 (dopo 3 crash di fila modalità sicura, vedi [[backlog_e8_sistema#SYS-03 · Entrare in modalità sicura dopo crash ripetuti|SYS-03]]).

**Non fare.** Scelta della modalità ([[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio|SYS-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| programma attivo | spegni e riaccendi senza PC | parte da solo |
| slot attivo rovinato | accensione | Idle, log `PRG_INTEGRITY` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].
