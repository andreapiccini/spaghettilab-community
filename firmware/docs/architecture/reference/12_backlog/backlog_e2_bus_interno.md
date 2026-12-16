---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-12
tags: [backlog, firmware, implementazione, epic/e2]
---

# 12.3 · Backlog · E2 Bus interno

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e1_hal_bsp]] · Avanti: [[backlog_e3_interprete_scheduler]]

> **Milestone:** segnali dichiarati, pubblicati, consegnati agli iscritti; log minimo.

**Prima di questo epic:** [[backlog_e1_hal_bsp|E1 HAL e BSP di base]]. Ticket: 6 · punti: 16.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 22 | [[backlog_e2_bus_interno#LOG-01 · Scrivere il log minimo\|LOG-01]] · Scrivere il log minimo | story | alta | 3 | FND-02 · HAL-02 |
| 23 | [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore\|BUS-01]] · Dichiarare e pubblicare un valore | story | alta | 3 | FND-02 · HAL-02 · LOG-01 |
| 24 | [[backlog_e2_bus_interno#BUS-02 · Consegnare gli eventi con le code degli iscritti\|BUS-02]] · Consegnare gli eventi con le code degli iscritti | story | alta | 3 | BUS-01 |
| 25 | [[backlog_e2_bus_interno#BUS-03 · Applicare i filtri per iscritto\|BUS-03]] · Applicare i filtri per iscritto | story | media | 2 | BUS-02 |
| 26 | [[backlog_e2_bus_interno#BUS-04 · Smistare gli eventi degli interrupt\|BUS-04]] · Smistare gli eventi degli interrupt | story | alta | 3 | BUS-02 · HAL-12 |
| 27 | [[backlog_e2_bus_interno#BUS-05 · Calcolare la qualità dei valori\|BUS-05]] · Calcolare la qualità dei valori | story | media | 2 | BUS-01 |

## Dipendenze

```mermaid
flowchart LR
    LOG_01["LOG-01"]
    BUS_01["BUS-01"]
    BUS_02["BUS-02"]
    BUS_03["BUS-03"]
    BUS_04["BUS-04"]
    BUS_05["BUS-05"]
    FND_02 --> LOG_01
    HAL_02 --> LOG_01
    FND_02 --> BUS_01
    HAL_02 --> BUS_01
    LOG_01 --> BUS_01
    BUS_01 --> BUS_02
    BUS_02 --> BUS_03
    BUS_02 --> BUS_04
    HAL_12 --> BUS_04
    BUS_01 --> BUS_05
    FND_02["FND-02"]:::fuori
    HAL_02["HAL-02"]:::fuori
    HAL_12["HAL-12"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## LOG-01 · Scrivere il log minimo

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E2 Bus interno | alta | 3 | [[backlog_e0_fondamenta#FND-02 · Generare le definizioni condivise con Flow\|FND-02]] · [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC\|HAL-02]] | [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore\|BUS-01]] · [[backlog_e3_interprete_scheduler#VM-06 · Gestire le trap\|VM-06]] · [[backlog_e8_sistema#HLT-01 · Sorvegliare le parti e fare un riavvio pulito\|HLT-01]] · [[backlog_e8_sistema#LOG-02 · Tenere la scatola nera\|LOG-02]] · [[backlog_e8_sistema#LOG-03 · Mandare i log a Flow e scegliere i livelli\|LOG-03]] · [[backlog_e8_sistema#LOG-04 · Registrare i segnali\|LOG-04]] |

**Obiettivo.** Ogni blocco scrive record di log compatti (id del messaggio + argomenti) in un anello in memoria; il testo sta in Flow.

**Da leggere prima.** [[log_1_log#Record]] · [[log_1_log#Dove va]] · [[log_1_log#Regole]] · [[interno_14_salute_diagnostica#Log]]

**Dove.** `middleware/diagnostics`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/diagnostics/include/diagnostics.h` | `typedef enum { LOG_ERROR, LOG_WARNING, LOG_INFO, LOG_DEBUG } LogLevel;` · `typedef struct { uint32_t time_ms; uint16_t message_id; uint8_t source; uint8_t level_boot; int32_t arg0; int32_t arg1; } LogRecord;` (16 B) · `ErrorCode diagnostics_init(uint8_t boot_count);` · `void diagnostics_log(LogLevel level, uint8_t source, uint16_t message_id, int32_t arg0, int32_t arg1);` (non restituisce errori: il log non deve mai far fallire chi scrive) · `ErrorCode diagnostics_set_level(uint8_t source, LogLevel level);` · `ErrorCode diagnostics_read(uint32_t from_index, LogRecord *records, uint16_t max, uint16_t *count, uint32_t *next_index);` (copia fino a `max` record in ordine da `from_index`; `*count` = 0 se non c'è niente di nuovo) · `ErrorCode diagnostics_lost(uint32_t *lost);` |
| `middleware/diagnostics/diagnostics.c` | anello di 4096 `LogRecord` (64 KB; per ora in RAM statica, in PSRAM da [[backlog_e8_sistema#HLT-02 · Controllare memoria e carico\|HLT-02]]) con indice di scrittura sempre crescente `u32` (posizione = indice % 4096), contatore persi, `levels[32]` (predefinito `LOG_INFO`), lucchetto |
| `middleware/diagnostics/CMakeLists.txt` | `REQUIRES common generated platform_services` e **nient'altro**: `diagnostics` è una foglia, così ogni modulo può scrivere nel log senza dipendenze circolari |
| `test/diagnostics/test_diagnostics.c` | un test per riga di accettazione |

**Strutture.**
- `LogRecord` da 16 B: [[dati_5_strutture_interne#Record di log]]
- Sorgenti e `message_id`: [[dati_9_tabelle_sistema#Sorgenti del log]] · [[dati_9_tabelle_sistema#Messaggi del log]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `log` | livello, sorgente, id messaggio, 1–2 argomenti | — | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["log"]) --> B{"Livello abilitato per la sorgente?"}
    B -- no --> Z(["Niente"])
    B -- sì --> C["Record con ora"] --> D{"Anello pieno?"}
    D -- sì --> E["Sovrascrivi il più vecchio, persi +1"]
    D -- no --> F["Scrivi"]
```

**Passi suggeriti.**
1. `LogRecord` e anello con indice crescente.
2. `diagnostics_log` con il filtro per livello e sorgente e l'ora `hal_time_us() / 1000`.
3. `diagnostics_read` (il record più vecchio ancora presente se `from_index` è troppo indietro) e `diagnostics_lost`.
4. Lucchetto intorno a scrittura e lettura.

**Valori.** D58 (anello del log 64 KB).

**Non fare.** Scatola nera ([[backlog_e8_sistema#LOG-02 · Tenere la scatola nera|LOG-02]]), invio a Flow ([[backlog_e8_sistema#LOG-03 · Mandare i log a Flow e scegliere i livelli|LOG-03]]), CAN.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| log livello debug, sorgente a info | `log` | niente scritto |
| anello pieno | nuovo record | il più vecchio sovrascritto, persi +1 |
| 1000 log | lettura | in ordine di ora |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## BUS-01 · Dichiarare e pubblicare un valore

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E2 Bus interno | alta | 3 | [[backlog_e0_fondamenta#FND-02 · Generare le definizioni condivise con Flow\|FND-02]] · [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC\|HAL-02]] · [[backlog_e2_bus_interno#LOG-01 · Scrivere il log minimo\|LOG-01]] | [[backlog_e2_bus_interno#BUS-02 · Consegnare gli eventi con le code degli iscritti\|BUS-02]] · [[backlog_e2_bus_interno#BUS-05 · Calcolare la qualità dei valori\|BUS-05]] · [[backlog_e5_righe_sicurezza#PWR-01 · Misurare tensione e corrente ogni millisecondo\|PWR-01]] · [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] · [[backlog_e6_io_dispositivi#DEV-01 · Costruire il registro dei dispositivi locali\|DEV-01]] |

**Obiettivo.** Un blocco può dichiarare un segnale di tipo valore, pubblicarlo e leggerlo; gli iscritti sanno che è cambiato.

**Da leggere prima.** [[segnali_1_modello#Dichiarazione]] · [[segnali_1_modello#Regole]] · [[segnali_2_consegna#Valore o evento nella notifica]] · [[interno_3_bus_interno#Publish]] · [[contesti_esecuzione]] · [[dati_9_tabelle_sistema#Topic di sistema]]

**Dove.** `middleware/internal_bus`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `lib/common/include/sbb_types.h` | gli enum di [[dati_5_strutture_interne#Enum comuni]] con i valori scritti lì: `TopicKind`, `TopicFormat`, `TopicRole`, `Quality`, `SubscriberKind`, `RowMode`, `WaitReason`; `typedef uint8_t OwnerId;` con `OWNER_FLOW` `0x20`, `OWNER_CAN` `0x21`, `OWNER_PROTOTHREAD(n)` `(0x80 + n)`; gli enum di [[macchine_a_stati]] si aggiungono qui dai ticket che li usano |
| `middleware/internal_bus/include/internal_bus.h` | `#define TOPIC_FLAG_SHARED 0x01`, `TOPIC_FLAG_WRITABLE 0x02` · `typedef struct { float deadband; uint32_t min_interval_us; float threshold; uint8_t has_threshold; } SubscribeFilter;` · `typedef struct { uint8_t topic; uint8_t len; uint16_t reserved; uint8_t data[8]; uint64_t timestamp_us; uint32_t reserved2; } Event;` (24 B) · `typedef void (*SystemAction)(uint8_t topic, const Event *event);` · `ErrorCode internal_bus_init(void);` · `ErrorCode internal_bus_declare(uint16_t network, TopicKind kind, TopicFormat format, uint16_t unit, OwnerId owner, uint16_t period_ms, uint8_t flags, uint8_t *local);` · `ErrorCode internal_bus_publish(uint16_t network, OwnerId who, const uint8_t *value, uint8_t len);` · `ErrorCode internal_bus_read(uint16_t network, uint8_t value[8], uint8_t *len, uint64_t *timestamp_us, Quality *quality);` · `ErrorCode internal_bus_add_subscriber(OwnerId owner, SubscriberKind kind, SystemAction action, uint8_t *subscriber);` · `ErrorCode internal_bus_subscribe(uint16_t network, uint8_t subscriber, const SubscribeFilter *filter);` (`filter` = `NULL` per nessun filtro; i filtri li applica [[backlog_e2_bus_interno#BUS-03 · Applicare i filtri per iscritto\|BUS-03]]) · `ErrorCode internal_bus_changed(uint8_t subscriber, uint16_t network, uint8_t *changed);` |
| `middleware/internal_bus/internal_bus.c` | `static Topic topics[256];` · `static uint16_t index_network[256]; static uint8_t index_local[256]; static uint16_t topic_count;` (indice ordinato, ricerca binaria) · `static Subscription subscriptions[256];` · `static Subscriber subscribers[48];` · `static HalLock *lock;` · le strutture `Topic`, `Subscription`, `Subscriber` come in [[dati_5_strutture_interne]] (private, nel `.c`). `internal_bus_init` svuota tutto, crea il lucchetto e dichiara i 31 topic di sistema leggendo `system_topic_table[]` (generato, [[backlog_e0_fondamenta#FND-02 · Generare le definizioni condivise con Flow\|FND-02]]) |
| `middleware/internal_bus/CMakeLists.txt` | `REQUIRES common generated platform_services diagnostics` |
| `test/internal_bus/test_internal_bus.c` | un test per riga di accettazione; in `setUp` `test_reset_all()` |

**Strutture.**
- Tabella dei topic, 256 voci da 32 B, tipo `Topic`, e indice ordinato per numero di rete: [[dati_5_strutture_interne#Topic del bus interno]]
- Iscrizione con l'indicatore "cambiato", tipo `Subscription`: [[dati_5_strutture_interne#Iscrizione]]
- Iscritto (senza coda, per ora), tipo `Subscriber`: [[dati_5_strutture_interne#Iscritto e coda]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `declare` | numero di rete, tipo, formato, unità, proprietario, periodo ms, flag | numero locale | `BUS_TABLE_FULL`, `BUS_ALREADY_DECLARED` |
| `publish` | numero di rete, chi pubblica, valore | — | `BUS_UNKNOWN_TOPIC`, `BUS_NOT_OWNER` |
| `read` | numero di rete | valore, ora, qualità | `BUS_UNKNOWN_TOPIC` |
| `subscribe` · `changed` | numero, iscritto · iscritto, numero | — · sì / no (e lo azzera) | `BUS_UNKNOWN_TOPIC`, `BUS_TOO_MANY_SUBSCRIPTIONS` |

**Algoritmo**

```mermaid
flowchart TB
    A(["publish"]) --> B{"Numero dichiarato?"}
    B -- no --> E1(["BUS_UNKNOWN_TOPIC"])
    B -- sì --> C{"Chi pubblica è il proprietario?"}
    C -- no --> E2(["BUS_NOT_OWNER, nota nel log"])
    C -- sì --> D["Salva valore, ora da time_us, qualità buona"]
    D --> F["Per ogni iscritto: cambiato = sì"]
    F --> OK(["Fatto"])
```

**Passi suggeriti.**
1. `sbb_types.h`.
2. Strutture private e `internal_bus_init` con i topic di sistema; test: dopo l'init `internal_bus_read(0x0001, …)` risponde.
3. `internal_bus_declare` con l'indice ordinato (inserimento al posto giusto, poi ricerca binaria per numero di rete).
4. `internal_bus_publish` e `internal_bus_read` (algoritmo sopra); `BUS_NOT_OWNER` scrive anche `diagnostics_log(LOG_WARNING, SOURCE_INTERNAL_BUS, BUS_NOT_OWNER, network, who)`.
5. `internal_bus_add_subscriber`, `internal_bus_subscribe`, `internal_bus_changed`.
6. `hal_lock` / `hal_unlock` all'ingresso e all'uscita di ogni funzione pubblica.
7. Test di accettazione.

**Valori.** 256 topic; numeri di rete 0x0000–0x00FF di sistema (D24), 0x0100–0xFFFF dell'utente; valore massimo 32 bit o 8 B (D29); D92.

**Non fare.** Eventi e code ([[backlog_e2_bus_interno#BUS-02 · Consegnare gli eventi con le code degli iscritti|BUS-02]]), filtri ([[backlog_e2_bus_interno#BUS-03 · Applicare i filtri per iscritto|BUS-03]]), interrupt ([[backlog_e2_bus_interno#BUS-04 · Smistare gli eventi degli interrupt|BUS-04]]), invio a CAN o Flow ([[backlog_e10_piu_schede#CAN-02 · Pubblicare i segnali su CAN|CAN-02]], [[backlog_e4_canale_caricatore#COM-06 · Collegare il bus interno a Flow|COM-06]]), risveglio dei protothread ([[backlog_e3_interprete_scheduler#SCH-02 · Risvegliare per tempo e per topic|SCH-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| numero di rete 300 (0x012C) dichiarato, proprietario A | A pubblica 23,5 | `read` dà 23,5, ora attuale, qualità buona |
| stesso segnale | B pubblica | `BUS_NOT_OWNER`, valore invariato |
| segnale 999 mai dichiarato | qualcuno pubblica | `BUS_UNKNOWN_TOPIC` |
| iscritto X su 300 | A pubblica due volte | `changed` vero una volta, poi falso; `read` dà l'ultimo valore |
| 256 segnali dichiarati | `declare` il 257° | `BUS_TABLE_FULL` |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## BUS-02 · Consegnare gli eventi con le code degli iscritti

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E2 Bus interno | alta | 3 | [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore\|BUS-01]] | [[backlog_e2_bus_interno#BUS-03 · Applicare i filtri per iscritto\|BUS-03]] · [[backlog_e2_bus_interno#BUS-04 · Smistare gli eventi degli interrupt\|BUS-04]] · [[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL\|VM-05]] · [[backlog_e8_sistema#SET-01 · Leggere e scrivere le impostazioni\|SET-01]] · [[backlog_e10_piu_schede#CAN-02 · Pubblicare i segnali su CAN\|CAN-02]] |

**Obiettivo.** Un segnale di tipo evento arriva a ogni iscritto nella sua coda, in ordine; se la coda è piena si scarta il più vecchio e si conta.

**Da leggere prima.** [[segnali_2_consegna#Tipi di iscritto]] · [[segnali_2_consegna#Coda piena]] · [[segnali_2_consegna#Ordine, ora e qualità]] · [[interno_3_bus_interno#Consegna agli iscritti]] · [[interno_3_bus_interno#Lettura]]

**Dove.** `middleware/internal_bus`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/internal_bus/include/internal_bus.h` | `ErrorCode internal_bus_next_event(uint8_t subscriber, Event *event);` (coda vuota → `BUS_EMPTY`) · `ErrorCode internal_bus_unsubscribe(uint16_t network, uint8_t subscriber);` · `typedef void (*WakeHook)(uint8_t subscriber);` · `ErrorCode internal_bus_set_wake_hook(WakeHook hook);` |
| `middleware/internal_bus/internal_bus.c` | nel `Subscriber` la coda `Event queue[8]` + `head` + `count` + `dropped`; in `publish`, se il topic è un evento (o un valore con iscritti che vogliono la notifica): per ogni `Subscription` del topic → `SYSTEM_ACTION` chiama subito `action`, gli altri ricevono l'`Event` in coda; coda piena → sovrascrivi il più vecchio, `dropped++`, `diagnostics_log(..., BUS_QUEUE_FULL, subscriber, network)`; poi chiama `wake_hook(subscriber)` se impostato (lo imposta [[backlog_e3_interprete_scheduler#SCH-02 · Risvegliare per tempo e per topic\|SCH-02]]) |
| [[catalogo_errori]] | `BUS_EMPTY` (`0x0708`) già aggiunto |
| `test/internal_bus/test_internal_bus.c` | test della tabella di accettazione |

**Strutture.**
- `Subscriber`: una coda di 8 `Event` **per iscritto**, condivisa da tutti i suoi topic, contatore persi e azione di sistema: [[dati_5_strutture_interne#Iscritto e coda]]
- `Event` (voce della coda, 24 B): [[dati_5_strutture_interne#Voce della coda]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `subscribe` | numero, iscritto, tipo di iscritto | — | `BUS_UNKNOWN_TOPIC` |
| `next_event` | iscritto | evento con ora, oppure niente | — |
| `unsubscribe` | numero, iscritto | — | `BUS_UNKNOWN_TOPIC` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Per ogni iscritto"]) --> C{"Tipo di iscritto"}
    C -- "azione di sistema" --> D["Esegui subito"]
    C -- "protothread o driver" --> E{"Coda piena?"}
    E -- sì --> F["Togli il più vecchio, persi +1, BUS_QUEUE_FULL nel log"] --> G
    E -- no --> G["Metti in coda"]
    G --> H(["Avviso allo scheduler: risveglio"])
```

**Passi suggeriti.**
1. Coda per iscritto (anello di 8 `Event`).
2. Consegna in `publish` a tutti gli iscritti del topic; azione di sistema chiamata subito.
3. Coda piena: sovrascrivi il più vecchio e conta.
4. `internal_bus_next_event`, `internal_bus_unsubscribe`, gancio di risveglio.

**Valori.** D26 (code da 8) · D27 (scarta il più vecchio).

**Non fare.** Filtri ([[backlog_e2_bus_interno#BUS-03 · Applicare i filtri per iscritto|BUS-03]]); risveglio vero ([[backlog_e3_interprete_scheduler#SCH-02 · Risvegliare per tempo e per topic|SCH-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| iscritti X e Y sull'evento 400 | evento pubblicato | in coda a X e a Y |
| coda di X con 8 eventi | 9° evento | il primo sparisce, persi = 1, log `BUS_QUEUE_FULL` |
| 3 eventi in coda | 4 × `next_event` | i 3 in ordine, poi niente |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## BUS-03 · Applicare i filtri per iscritto

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E2 Bus interno | media | 2 | [[backlog_e2_bus_interno#BUS-02 · Consegnare gli eventi con le code degli iscritti\|BUS-02]] | [[backlog_e4_canale_caricatore#COM-06 · Collegare il bus interno a Flow\|COM-06]] · [[backlog_e9_debug#DBG-04 · Usare i watchpoint\|DBG-04]] |

**Obiettivo.** Ogni iscritto può chiedere di ricevere solo i cambiamenti utili: banda morta, frequenza massima, soglia.

**Da leggere prima.** [[segnali_2_consegna#Filtri per iscritto]] · [[interno_3_bus_interno#Consegna agli iscritti]]

**Dove.** `middleware/internal_bus`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/internal_bus/internal_bus.c` | nella `Subscription`: `deadband`, `min_interval_us`, `threshold`, `has_threshold`, `last_value[8]`, `last_us`. Funzione privata `static int filter_pass(Subscription *s, const Topic *t)`: solo per topic valore `INT`/`REAL`; banda morta = `fabs(nuovo − ultimo consegnato) < deadband` → non passa; frequenza = `ora − last_us < min_interval_us` → non passa (scartato, non ritardato); soglia = passa solo se ultimo e nuovo stanno da parti diverse della soglia. Se passa: aggiorna `last_value` e `last_us`. In `internal_bus_subscribe` un filtro con valori negativi → `BUS_INVALID_FILTER` |
| `test/internal_bus/test_internal_bus.c` | un test per riga di accettazione (l'ora si muove con `sim_advance_us`) |

**Strutture.**
- Filtri nella `Subscription` (uno per coppia topic-iscritto): [[dati_5_strutture_interne#Iscrizione]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `subscribe` | + banda morta, frequenza massima, soglia | — | `BUS_INVALID_FILTER` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Valore nuovo per l'iscritto"]) --> B{"Cambiato più della banda morta?"}
    B -- no --> S(["Salta"])
    B -- sì --> C{"Passato abbastanza tempo<br/>dall'ultima consegna?"}
    C -- no --> S
    C -- sì --> D{"Soglia impostata e non attraversata?"}
    D -- sì --> S
    D -- no --> OK(["Consegna"])
```

**Passi suggeriti.**
1. Campi del filtro nella `Subscription` e controllo in `internal_bus_subscribe`.
2. `filter_pass` con la banda morta; chiamala in `publish` prima di consegnare o segnare "cambiato".
3. Frequenza massima.
4. Soglia.

**Valori.** banda morta rispetto all'ultimo valore **consegnato**; con la frequenza massima i valori in più si **scartano**; soglia = consegna quando il valore la attraversa, in un verso o nell'altro; gli eventi non passano dalla banda morta.

**Non fare.** Filtri per Flow ([[backlog_e4_canale_caricatore#COM-06 · Collegare il bus interno a Flow|COM-06]] usa questi stessi).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| banda morta 0,5 | 20,0 → 20,3 | nessuna consegna |
| frequenza massima 10 Hz | 100 pubblicazioni in 1 s | 10 consegne |
| soglia 25 | 24 → 26 | consegna; 26 → 27 nessuna |
| soglia 25 | 26 → 24 | consegna |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## BUS-04 · Smistare gli eventi degli interrupt

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E2 Bus interno | alta | 3 | [[backlog_e2_bus_interno#BUS-02 · Consegnare gli eventi con le code degli iscritti\|BUS-02]] · [[backlog_e1_hal_bsp#HAL-12 · Registrare gli interrupt con la parte immediata\|HAL-12]] | [[backlog_e3_interprete_scheduler#SCH-01 · Fare il giro dello scheduler\|SCH-01]] |

**Obiettivo.** Lo smistatore, fuori dall'interrupt, prende gli eventi dall'anello e li pubblica sul bus interno con l'ora dell'interrupt.

**Da leggere prima.** [[segnali_2_consegna#I tre passi]] · [[segnali_2_consegna#Smistamento]] · [[segnali_2_consegna#Sequenza]] · [[scheduler_2_giro#Ordine nel giro]]

**Dove.** `middleware/internal_bus`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/internal_bus/include/internal_bus.h` | `ErrorCode internal_bus_dispatch_irq(void);` |
| `middleware/internal_bus/internal_bus.c` | `internal_bus_dispatch_irq`: finché `hal_irq_take(&e)` dà `ERR_OK`, pubblica `e.value` (4 byte) sul topic `e.network` con proprietario 0 (sistema) e **con l'ora `e.timestamp_us`**, non quella attuale: serve una funzione privata `publish_at(network, who, value, len, timestamp_us)` che `internal_bus_publish` usa con `hal_time_us()` |
| `middleware/internal_bus/CMakeLists.txt` | `REQUIRES` aggiunge `system` (famiglia HAL) |
| `app/entry/contexts.c` | in `round_runtime`, **prima** di tutto il resto: `internal_bus_dispatch_irq()` |
| `test/internal_bus/test_internal_bus.c` | con `hal_interrupt_register` + `sim_trigger_edge` tre volte a ore diverse |

**Strutture.**
- `IrqEvent` e anello (HAL-12): [[dati_5_strutture_interne#Anello degli interrupt]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| smistatore | — | eventi pubblicati | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Inizio giro"]) --> B{"Anello vuoto?"}
    B -- sì --> OK(["Fine"])
    B -- no --> C["Prendi il più vecchio"] --> D["publish con l'ora dell'interrupt"] --> B
```

**Passi suggeriti.**
1. `publish_at` privata; `internal_bus_publish` la usa.
2. `internal_bus_dispatch_irq`.
3. Chiamata in `round_runtime`.
4. Test.

**Valori.** D21 (smistatore prima dei protothread) · D26 (anello 64). · contesto `runtime` ([[contesti_esecuzione#I contesti]]).

**Non fare.** Debounce (lo fa il driver o il filtro).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| 3 eventi nell'anello | smistatore | 3 pubblicazioni in ordine, ore originali |
| anello vuoto | smistatore | nessun lavoro |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## BUS-05 · Calcolare la qualità dei valori

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E2 Bus interno | media | 2 | [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore\|BUS-01]] | [[backlog_e6_io_dispositivi#DEV-03 · Gestire stato e ritentativi dei dispositivi\|DEV-03]] · [[backlog_e10_piu_schede#CAN-03 · Ricevere i segnali da altre schede\|CAN-03]] |

**Obiettivo.** Ogni valore ha una qualità: buona, vecchia o non raggiungibile, così chi lo legge sa se fidarsi.

**Da leggere prima.** [[interno_3_bus_interno#Qualità]] · [[segnali_2_consegna#Ordine, ora e qualità]]

**Dove.** `middleware/internal_bus`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/internal_bus/include/internal_bus.h` | `ErrorCode internal_bus_check_quality(void);` · `ErrorCode internal_bus_set_source_lost(uint64_t board);` |
| `middleware/internal_bus/internal_bus.c` | `internal_bus_check_quality`: per ogni topic valore con `period_ms` > 0: se `ora − timestamp_us` > max(3 × `period_ms`, 1000 ms) → `STALE`. `publish` rimette `GOOD`. `internal_bus_set_source_lost(board)`: i topic `RECEIVED` di quella scheda → `UNREACHABLE` (la scheda di un topic ricevuto la scrive [[backlog_e10_piu_schede#CAN-03 · Ricevere i segnali da altre schede\|CAN-03]]: per ora un campo `source_board` u8 nel `Topic`, indice in `RemoteBoard`) |
| `app/entry/contexts.c` | in `round_system`, ogni 10 giri (100 ms): `internal_bus_check_quality()` |
| `test/internal_bus/test_internal_bus.c` | test della tabella di accettazione |

**Strutture.**
- Campo `quality` di `Topic`: [[dati_5_strutture_interne#Topic del bus interno]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| controllo periodico | — | qualità aggiornate | — |
| `set_source_lost` | scheda | qualità non raggiungibile dei suoi topic | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Periodicamente"]) --> B{"Valore vecchio?<br/>3× periodo, minimo 1 s"}
    B -- sì --> C["Qualità: vecchia"]
    B -- no --> D["Qualità: buona"]
    C --> E{"Scheda sorgente sparita?"}
    E -- sì --> F["Qualità: non raggiungibile"]
```

**Passi suggeriti.**
1. `internal_bus_check_quality` e `GOOD` rimesso da `publish`.
2. Chiamata ogni 100 ms nel giro di `system`.
3. `internal_bus_set_source_lost`.

**Valori.** D28 (3× il periodo, minimo 1 s).

**Non fare.** Rilevare la scheda sparita ([[backlog_e10_piu_schede#TOP-01 · Tenere l'elenco delle schede|TOP-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| periodo 100 ms, nessuna pubblicazione per 1,2 s | controllo | vecchia |
| pubblicazione | subito | buona |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].
