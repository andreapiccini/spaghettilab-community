---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-12
tags: [backlog, firmware, implementazione, epic/e1]
---

# 12.2 · Backlog · E1 HAL e BSP di base

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e0_fondamenta]] · Avanti: [[backlog_e2_bus_interno]]

> **Milestone:** al PC (`platform/sim`) e sulla scheda: ora in µs, pin, bus, impulsi, USB, CAN, memoria, watchdog, interrupt.

**Prima di questo epic:** [[backlog_e0_fondamenta|E0 Fondamenta]]. Ticket: 14 · punti: 47.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 8 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · Scrivere le interfacce della HAL | task | alta | 3 | FND-04 |
| 9 | [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC\|HAL-02]] · Realizzare la piattaforma simulata al PC | story | alta | 3 | HAL-01 · FND-03 |
| 10 | [[backlog_e1_hal_bsp#HAL-03 · Realizzare tempo, watchdog e riavvio sul micro\|HAL-03]] · Realizzare tempo, watchdog e riavvio sul micro | story | alta | 3 | HAL-01 · FND-07 |
| 11 | [[backlog_e1_hal_bsp#CTX-01 · Avviare i contesti all'accensione\|CTX-01]] · Avviare i contesti all'accensione | task | alta | 3 | HAL-02 · HAL-03 |
| 12 | [[backlog_e1_hal_bsp#HAL-08 · Realizzare la comunicazione USB\|HAL-08]] · Realizzare la comunicazione USB | story | alta | 3 | HAL-01 |
| 13 | [[backlog_e1_hal_bsp#HAL-10 · Realizzare la memoria persistente e gli slot\|HAL-10]] · Realizzare la memoria persistente e gli slot | story | alta | 5 | HAL-01 · FND-07 |
| 14 | [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]] · Scrivere le tabelle del BSP Backbone | task | alta | 3 | FND-04 |
| 15 | [[backlog_e1_hal_bsp#HAL-04 · Realizzare pin e analogico\|HAL-04]] · Realizzare pin e analogico | story | alta | 3 | HAL-01 · HAL-11 · FND-07 |
| 16 | [[backlog_e1_hal_bsp#HAL-05 · Realizzare il bus I2C, SPI e UART senza bloccare\|HAL-05]] · Realizzare il bus I2C, SPI e UART senza bloccare | story | alta | 5 | HAL-01 · HAL-11 · FND-07 |
| 17 | [[backlog_e1_hal_bsp#HAL-06 · Realizzare l'invio e la ricezione di impulsi\|HAL-06]] · Realizzare l'invio e la ricezione di impulsi | story | media | 5 | HAL-01 · HAL-11 · FND-07 |
| 18 | [[backlog_e1_hal_bsp#HAL-07 · Realizzare PWM e cattura dei fronti\|HAL-07]] · Realizzare PWM e cattura dei fronti | story | media | 3 | HAL-01 · HAL-11 · FND-07 |
| 19 | [[backlog_e1_hal_bsp#HAL-09 · Realizzare la comunicazione CAN\|HAL-09]] · Realizzare la comunicazione CAN | story | media | 3 | HAL-01 · HAL-11 · FND-07 |
| 20 | [[backlog_e1_hal_bsp#HAL-12 · Registrare gli interrupt con la parte immediata\|HAL-12]] · Registrare gli interrupt con la parte immediata | story | alta | 3 | HAL-01 · HAL-02 · FND-07 |
| 21 | [[backlog_e1_hal_bsp#HAL-13 · Realizzare la catena di LED\|HAL-13]] · Realizzare la catena di LED | story | media | 2 | HAL-01 · HAL-11 · FND-07 |

## Dipendenze

```mermaid
flowchart LR
    HAL_01["HAL-01"]
    HAL_02["HAL-02"]
    HAL_03["HAL-03"]
    CTX_01["CTX-01"]
    HAL_08["HAL-08"]
    HAL_10["HAL-10"]
    HAL_11["HAL-11"]
    HAL_04["HAL-04"]
    HAL_05["HAL-05"]
    HAL_06["HAL-06"]
    HAL_07["HAL-07"]
    HAL_09["HAL-09"]
    HAL_12["HAL-12"]
    HAL_13["HAL-13"]
    FND_04 --> HAL_01
    HAL_01 --> HAL_02
    FND_03 --> HAL_02
    HAL_01 --> HAL_03
    FND_07 --> HAL_03
    HAL_02 --> CTX_01
    HAL_03 --> CTX_01
    HAL_01 --> HAL_08
    HAL_01 --> HAL_10
    FND_07 --> HAL_10
    FND_04 --> HAL_11
    HAL_01 --> HAL_04
    HAL_11 --> HAL_04
    FND_07 --> HAL_04
    HAL_01 --> HAL_05
    HAL_11 --> HAL_05
    FND_07 --> HAL_05
    HAL_01 --> HAL_06
    HAL_11 --> HAL_06
    FND_07 --> HAL_06
    HAL_01 --> HAL_07
    HAL_11 --> HAL_07
    FND_07 --> HAL_07
    HAL_01 --> HAL_09
    HAL_11 --> HAL_09
    FND_07 --> HAL_09
    HAL_01 --> HAL_12
    HAL_02 --> HAL_12
    FND_07 --> HAL_12
    HAL_01 --> HAL_13
    HAL_11 --> HAL_13
    FND_07 --> HAL_13
    FND_03["FND-03"]:::fuori
    FND_04["FND-04"]:::fuori
    FND_07["FND-07"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## HAL-01 · Scrivere le interfacce della HAL

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E1 HAL e BSP di base | alta | 3 | [[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]] | [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC\|HAL-02]] · [[backlog_e1_hal_bsp#HAL-03 · Realizzare tempo, watchdog e riavvio sul micro\|HAL-03]] · [[backlog_e1_hal_bsp#HAL-08 · Realizzare la comunicazione USB\|HAL-08]] · [[backlog_e1_hal_bsp#HAL-10 · Realizzare la memoria persistente e gli slot\|HAL-10]] · [[backlog_e1_hal_bsp#HAL-04 · Realizzare pin e analogico\|HAL-04]] · [[backlog_e1_hal_bsp#HAL-05 · Realizzare il bus I2C, SPI e UART senza bloccare\|HAL-05]] · [[backlog_e1_hal_bsp#HAL-06 · Realizzare l'invio e la ricezione di impulsi\|HAL-06]] · [[backlog_e1_hal_bsp#HAL-07 · Realizzare PWM e cattura dei fronti\|HAL-07]] · [[backlog_e1_hal_bsp#HAL-09 · Realizzare la comunicazione CAN\|HAL-09]] · [[backlog_e1_hal_bsp#HAL-12 · Registrare gli interrupt con la parte immediata\|HAL-12]] · [[backlog_e1_hal_bsp#HAL-13 · Realizzare la catena di LED\|HAL-13]] · [[backlog_e12_radio#RAD-01 · Studiare la HAL radio\|RAD-01]] |

**Obiettivo.** Tutte le famiglie della HAL esistono come interfacce, senza nessun dettaglio del micro; il resto del firmware compila contro queste.

**Da leggere prima.** [[interfacce_blocchi#HAL (famiglie)]] · [[strati_firmware]] · [[standard_scheda]] · [[scelte_implementazione]] · [[contesti_esecuzione]]

**Dove.** `hal/` (una interfaccia per famiglia: `pin`, `analog`, `bus`, `pulse`, `pwm_capture`, `rows`, `led_strip`, `comm`, `radio`, `storage`, `platform_services`, `system`)

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `lib/common/include/hal_types.h` | tipi usati da tutte le famiglie: `typedef uint8_t RowId;` (0–15) · `typedef enum { SIGNAL_VPORT_SEL, SIGNAL_VPORT_EN, SIGNAL_GEN_PWM, SIGNAL_LED_DATA, SIGNAL_CURRENT_ALERT } SignalId;` · `typedef struct { uint8_t is_signal; uint8_t id; } PinRef;` (una riga oppure un segnale) · `typedef enum { BUS_I2C_INTERNAL, BUS_I2C_USER, BUS_SPI_EXP, BUS_UART_EXP } BusId;` · `typedef enum { PARTITION_PKG_0, PARTITION_PKG_1, PARTITION_TOPOLOGY, PARTITION_BLACKBOX, PARTITION_FW_0, PARTITION_FW_1 } PartitionId;` · `typedef struct HalQueue HalQueue;` e `typedef struct HalLock HalLock;` (opachi: si usano solo come puntatori) · `typedef struct { HalQueue *queue; uint16_t operation_id; } Completion;` · `typedef struct { uint16_t operation_id; ErrorCode status; uint16_t length; } HalCompletion;` · `operation_id` 0 = solo sveglia, `0xFFFF` = tick del timer |
| `hal/pin/include/hal_pin.h` | `typedef enum { PIN_INPUT, PIN_OUTPUT, PIN_INPUT_PULLUP } PinMode;` · `ErrorCode hal_pin_mode(RowId row, PinMode mode);` · `ErrorCode hal_pin_write(RowId row, uint8_t level);` · `ErrorCode hal_pin_read(RowId row, uint8_t *level);` · `ErrorCode hal_signal_write(SignalId signal, uint8_t level);` · `ErrorCode hal_signal_read(SignalId signal, uint8_t *level);` |
| `hal/rows/include/hal_rows.h` | `typedef enum { GATES_HIZ, GATES_VCC, GATES_GND } GateState;` · `ErrorCode hal_row_set_gates(RowId row, GateState gates, Completion done);` · `ErrorCode hal_row_read_gates(RowId row, GateState *gates, Completion done);` (`*gates` è valido quando arriva l'avviso) · `ErrorCode hal_matrix_connect(RowId row, uint8_t column, uint8_t connect, Completion done);` |
| `hal/analog/include/hal_analog.h` | `ErrorCode hal_analog_read(RowId row, uint16_t *mv);` · `ErrorCode hal_analog_stream(RowId row, uint32_t rate_hz, uint16_t *buffer, uint32_t count, Completion done);` · `ErrorCode hal_analog_write(SignalId signal, uint16_t mv);` |
| `hal/bus/include/hal_bus.h` | `ErrorCode hal_bus_transfer(BusId bus, uint16_t address, const uint8_t *tx, uint16_t tx_len, uint8_t *rx, uint16_t rx_len, Completion done);` |
| `hal/pulse/include/hal_pulse.h` | `ErrorCode hal_pulse_send(RowId row, const uint32_t *items, uint16_t count, Completion done);` · `ErrorCode hal_pulse_receive(RowId row, uint32_t *buffer, uint16_t max, uint32_t idle_us, uint32_t timeout_us, Completion done);` |
| `hal/pwm_capture/include/hal_pwm_capture.h` | `typedef struct { uint32_t time_us; uint8_t level; } Edge;` · `ErrorCode hal_pwm_start(PinRef pin, uint32_t hz, uint16_t duty_permille, uint32_t *real_hz);` · `ErrorCode hal_pwm_stop(PinRef pin);` · `ErrorCode hal_capture_edges(RowId row, uint32_t window_us, Edge *buffer, uint16_t max, Completion done);` |
| `hal/led_strip/include/hal_led_strip.h` | `ErrorCode hal_led_strip_write(const uint8_t colors[16][3], Completion done);` |
| `hal/comm/include/hal_comm.h` | `typedef enum { USB_DATA, USB_CONNECTED, USB_DISCONNECTED } UsbEventKind;` · `typedef struct { uint8_t kind; uint8_t len; uint8_t data[64]; } UsbEvent;` · `typedef struct { uint32_t id; uint8_t len; uint8_t data[8]; uint64_t timestamp_us; } CanFrame;` · `typedef enum { CAN_ACTIVE, CAN_PASSIVE, CAN_BUS_OFF } CanState;` · `ErrorCode hal_usb_send(const uint8_t *data, uint16_t len, uint16_t *accepted);` · `ErrorCode hal_usb_set_receiver(HalQueue *queue);` (voci `UsbEvent`) · `ErrorCode hal_can_send(uint32_t id, const uint8_t *data, uint8_t len);` · `ErrorCode hal_can_set_receiver(HalQueue *queue);` (voci `CanFrame`) · `ErrorCode hal_can_state(CanState *state);` |
| `hal/radio/include/hal_radio.h` | solo `ErrorCode hal_radio_enable(uint8_t on);` e `ErrorCode hal_radio_status(uint8_t *status);`; le realizzazioni restituiscono `HAL_NOT_SUPPORTED` (il resto lo decide [[backlog_e12_radio#RAD-01 · Studiare la HAL radio\|RAD-01]]) |
| `hal/storage/include/hal_storage.h` | `ErrorCode hal_storage_read(PartitionId part, uint32_t offset, uint8_t *data, uint32_t len);` · `ErrorCode hal_storage_write(PartitionId part, uint32_t offset, const uint8_t *data, uint32_t len);` · `ErrorCode hal_storage_erase(PartitionId part, uint32_t offset, uint32_t len);` (offset e lunghezza multipli di 4096) · `ErrorCode hal_storage_map(PartitionId part, const uint8_t **data, uint32_t *size);` (la partizione si legge come un array; dopo una scrittura si rifà la mappa) · `ErrorCode hal_kv_get(uint16_t key, uint8_t *data, uint16_t max, uint16_t *len);` · `ErrorCode hal_kv_set(uint16_t key, const uint8_t *data, uint16_t len);` · `ErrorCode hal_kv_erase_all(void);` · `ErrorCode hal_boot_slot(uint8_t slot, uint8_t trial);` · `ErrorCode hal_boot_confirm(void);` · `ErrorCode hal_boot_info(uint8_t *slot, uint8_t *trial, uint8_t *last_trial_failed);` · `ErrorCode hal_retained(uint8_t **zone, uint32_t *size);` |
| `hal/platform_services/include/hal_platform_services.h` | `typedef enum { CONTEXT_SAFETY, CONTEXT_RUNTIME, CONTEXT_COMM, CONTEXT_CAN, CONTEXT_SYSTEM } ContextId;` · `typedef enum { GROUP_SYSTEM, GROUP_USER } ContextGroup;` · `typedef void (*ContextRound)(void);` · `ErrorCode hal_context_create(ContextRound round, ContextId id, ContextGroup group, uint8_t priority, uint32_t stack_bytes);` (la piattaforma chiama `round` di continuo: un giro e ritorna) · `ErrorCode hal_queue_create(uint16_t slots, uint16_t item_size, HalQueue **queue);` · `ErrorCode hal_queue_send(HalQueue *queue, const void *item);` (si può chiamare anche dalla parte immediata di un interrupt) · `ErrorCode hal_queue_receive(HalQueue *queue, void *item, uint32_t timeout_us);` (0 = non aspetta; coda vuota → `HAL_TIMEOUT`) · `ErrorCode hal_lock_create(HalLock **lock);` · `ErrorCode hal_lock(HalLock *lock);` · `ErrorCode hal_unlock(HalLock *lock);` · `ErrorCode hal_big_alloc(uint32_t size, void **ptr);` (solo durante l'avvio: memoria grande, PSRAM sul micro; mai liberata) · `uint64_t hal_time_us(void);` (l'unica funzione che non restituisce `ErrorCode`: non può fallire) · `ErrorCode hal_timer_start(uint32_t period_us, HalQueue *queue);` (a ogni periodo una `HalCompletion` con `operation_id` `0xFFFF`) |
| `hal/system/include/hal_system.h` | `typedef enum { RESET_POWER_ON, RESET_WATCHDOG, RESET_CRASH, RESET_COMMAND, RESET_BROWNOUT } ResetReason;` · `typedef enum { EDGE_RISING, EDGE_FALLING, EDGE_BOTH } EdgeKind;` · `typedef struct { uint16_t network; uint16_t reserved; uint32_t value; uint64_t timestamp_us; } IrqEvent;` · `ErrorCode hal_watchdog_start(uint32_t timeout_ms);` · `ErrorCode hal_watchdog_feed(void);` · `ErrorCode hal_reset_reason(ResetReason *reason);` · `ErrorCode hal_restart(void);` · `ErrorCode hal_interrupt_register(PinRef pin, EdgeKind edge, uint16_t network);` · `ErrorCode hal_irq_set_notify(HalQueue *queue);` · `ErrorCode hal_irq_take(IrqEvent *event);` (anello vuoto → `HAL_EMPTY`) · `ErrorCode hal_irq_lost(uint32_t *lost);` · `ErrorCode hal_cpu_load(uint8_t *percent);` · `ErrorCode hal_memory_free(uint32_t *internal_bytes, uint32_t *psram_bytes);` |
| `hal/<f>/CMakeLists.txt` | `sbb_module(REQUIRES common)`; `hal/rows`, `hal/bus`, `hal/pulse`, `hal/pwm_capture`, `hal/led_strip`, `hal/analog`, `hal/comm` aggiungono `platform_services` (usano `HalQueue`) |
| `test/hal_headers/test_hal_headers.c` | include tutti gli header della HAL insieme e chiama `TEST_PASS()`: controlla che compilino senza conflitti |

**Strutture.**
- Tutti i tipi e le firme sono nella tabella "File da creare o modificare"
- Codici `HAL_*`: [[catalogo_errori]]

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| tutte le funzioni HAL | come in tabella | come in tabella | `ErrorCode` (`HAL_*`) |

**Algoritmo**

```mermaid
flowchart LR
    MW["middleware"] --> H["hal: interfacce"]
    S["platform/sim"] -. realizza .-> H
    P["platform/micro"] -. realizza .-> H
```

**Passi suggeriti.**
1. Scrivi `hal_types.h` in `lib/common/include/`.
2. Scrivi gli header delle 12 famiglie con le firme esatte della tabella (solo dichiarazioni, nessun `.c`).
3. Aggiungi `platform_services` in `REQUIRES` delle famiglie che usano `HalQueue`.
4. Scrivi `test_hal_headers.c`; la build `sim` deve compilare (il test non chiama ancora nessuna funzione, quindi non serve la piattaforma).

**Valori.** D66 (niente funzioni che bloccano) · D68 (periferica nuova = nuova famiglia) · D93 (righe e segnali, avviso in coda).

**Non fare.** Realizzazioni ([[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC|HAL-02]] e seguenti); nomi di periferiche del micro nelle interfacce.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| tutti gli header | build `sim` con `test_hal_headers` | compila e il test passa |
| un `#include "driver/gpio.h"` messo apposta in `hal/pin/include/hal_pin.h` | configurazione | si ferma con l'errore di FND-06 |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-02 · Realizzare la piattaforma simulata al PC

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | alta | 3 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e0_fondamenta#FND-03 · Far girare build e test a ogni modifica\|FND-03]] | [[backlog_e1_hal_bsp#CTX-01 · Avviare i contesti all'accensione\|CTX-01]] · [[backlog_e1_hal_bsp#HAL-12 · Registrare gli interrupt con la parte immediata\|HAL-12]] · [[backlog_e2_bus_interno#LOG-01 · Scrivere il log minimo\|LOG-01]] · [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore\|BUS-01]] · [[backlog_e3_interprete_scheduler#VM-01 · Preparare contesto e codice del protothread\|VM-01]] · [[backlog_e5_righe_sicurezza#ROW-01 · Pilotare i gate delle righe in modo sicuro\|ROW-01]] |

**Obiettivo.** Al PC esiste una HAL completa e simulata: ora controllabile dal test, pin e bus finti, memoria in un file; serve per tutti i test al PC e per il gemello.

**Da leggere prima.** [[verifica_e_fatto]] · [[struttura_progetto#Cartelle]] · [[interfacce_blocchi#HAL (famiglie)]] · [[contesti_esecuzione]]

**Dove.** `platform/sim/`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/sim/sim_control.h` | funzioni che solo i test chiamano: `void sim_reset(void);` (ora 0, pin, dispositivi, code, memoria vuota) · `void sim_restart(void);` (come un riavvio: resta solo la memoria persistente e la zona di `hal_retained`) · `void sim_advance_us(uint64_t us);` (fa avanzare l'ora, manda gli avvisi dei timer e chiude le operazioni finite) · `void sim_step(ContextId id);` (esegue **un** giro del contesto) · `void sim_set_row_level(RowId row, uint8_t level);` · `uint8_t sim_get_row_level(RowId row);` · `void sim_set_row_mv(RowId row, uint16_t mv);` · `GateState sim_get_gates(RowId row);` · `ErrorCode sim_add_i2c_device(BusId bus, uint16_t address, uint8_t *registers, uint16_t size);` · `void sim_usb_connect(uint8_t connected);` · `void sim_usb_inject(const uint8_t *data, uint16_t len);` · `uint16_t sim_usb_take(uint8_t *data, uint16_t max);` · `void sim_can_inject(const CanFrame *frame);` · `int sim_can_take(CanFrame *frame);` · `void sim_trigger_edge(RowId row, uint8_t level);` · `void sim_set_reset_reason(ResetReason reason);`. I ticket successivi aggiungono qui i loro controlli: `sim_get_leds` ([[backlog_e5_righe_sicurezza#LED-01 · Colorare i LED delle righe\|LED-01]]), `sim_trigger_alert` ([[backlog_e5_righe_sicurezza#SAF-02 · Intervenire su corto e sovracorrente\|SAF-02]]), `sim_set_memory_free` ([[backlog_e8_sistema#HLT-02 · Controllare memoria e carico\|HLT-02]]), `sim_set_unique_id` ([[backlog_e10_piu_schede#TOP-02 · Applicare e salvare la topologia\|TOP-02]]) |
| `platform/sim/hal_<f>_sim.c`, uno per famiglia | le funzioni dell'header `hal_<f>.h` ([[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]]) su variabili in memoria. Regole: **ora** = un contatore `uint64_t` che si muove solo con `sim_advance_us`; **operazioni lunghe** = si mettono in una lista e finiscono al primo `sim_advance_us` che supera la loro durata (bus 100 µs, impulsi = somma delle durate, LED 500 µs), poi `HalCompletion` nella coda; **dispositivo I2C finto** = un array di registri: il primo byte scritto è il numero di registro, i byte seguenti si scrivono da lì, la lettura legge da lì; indirizzo senza dispositivo → `HAL_NO_ACK`; **memoria** = array grandi come le partizioni (`hal_storage_map` dà il puntatore all'array; `hal_big_alloc` = `malloc`) di [[scelte_implementazione#Memoria persistente (flash 4 MB)]] e chiave-valore in un array di 64 voci; **code** = anelli in memoria; `hal_queue_receive` con coda vuota restituisce subito `HAL_TIMEOUT` (al PC non si aspetta mai) |
| `platform/sim/hal_platform_services_sim.c` | `hal_context_create` salva solo la funzione `round` del contesto; `sim_step(id)` la chiama una volta. Con l'opzione `SBB_SIM_THREADS=ON` (per il gemello, [[backlog_e3_interprete_scheduler#VM-07 · Preparare i programmi di prova e il gemello\|VM-07]]) ogni contesto diventa un thread POSIX che chiama `round` di continuo e l'ora segue l'orologio del PC |
| `platform/sim/CMakeLists.txt` | libreria statica `platform_sim` con tutti gli `hal_*_sim.c` e `sim_control.c`, `include` pubblico = la cartella; legata (`PUBLIC`) a tutte le famiglie di `hal/` e al BSP. **Poi ogni famiglia di `hal/` si lega a `platform_sim`** (`target_link_libraries(<famiglia> INTERFACE platform_sim)`): senza questo il linker non trova le funzioni HAL chiamate dai moduli del middleware (provato). L'eseguibile `backbone_sim` resta com'è |
| `test/CMakeLists.txt` | ogni eseguibile di test si lega anche a `platform_sim` (per `sim_control.h`) |
| `test/platform_sim/test_platform_sim.c` | un test per riga di accettazione |

**Strutture.**
- Funzioni HAL: [[interfacce_blocchi#HAL (famiglie)]]

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `time_us` · `wait` | — · µs | ora simulata | — |
| controlli del test | avanza ora, imposta pin, risposta del chip finto | — | — |

**Algoritmo**

```mermaid
flowchart LR
    T["Test"] -- "avanza ora, imposta ingressi" --> S["HAL simulata"]
    S -- "uscite registrate" --> T
    F["Firmware al PC"] --> S
```

**Passi suggeriti.**
1. Cambia `platform/sim/CMakeLists.txt` come in tabella e crea `sim_control.h/.c` con `sim_reset` e `sim_advance_us`.
2. `hal_platform_services_sim.c`: ora, code, lucchetti (vuoti al PC senza thread), timer, contesti con `sim_step`.
3. `hal_pin_sim.c`, `hal_analog_sim.c`, `hal_rows_sim.c`: array per riga.
4. `hal_bus_sim.c` con i dispositivi I2C finti; SPI e UART rispondono con gli stessi registri.
5. `hal_storage_sim.c`, `hal_comm_sim.c`, `hal_system_sim.c` (anello degli interrupt e `sim_trigger_edge`), gli altri come operazioni lunghe che finiscono subito con `ERR_OK`.
6. Test.

**Valori.** —

**Non fare.** Simulare tempi elettrici reali; interfaccia grafica.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| `sim_reset`, poi `sim_advance_us(1500)` | `hal_time_us()` | 1500 |
| `sim_add_i2c_device(BUS_I2C_USER, 0x48, regs)` con `regs[0]=0x12` | `hal_bus_transfer` tx `{0x00}`, rx 1 byte, poi `sim_advance_us(100)` | `HalCompletion` con `ERR_OK`, byte `0x12` |
| nessun dispositivo a 0x49 | transazione verso 0x49 | `HAL_NO_ACK` |
| `hal_kv_set(0x11, …)`, `sim_restart()` | `hal_kv_get(0x11, …)` | stesso contenuto |
| timer da 1000 µs su una coda | `sim_advance_us(10000)` | 10 voci con `operation_id` `0xFFFF` |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-03 · Realizzare tempo, watchdog e riavvio sul micro

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | alta | 3 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] | [[backlog_e1_hal_bsp#CTX-01 · Avviare i contesti all'accensione\|CTX-01]] · [[backlog_e8_sistema#HLT-01 · Sorvegliare le parti e fare un riavvio pulito\|HLT-01]] |

**Obiettivo.** Sulla scheda funzionano ora in µs, attesa, watchdog, causa dell'ultimo riavvio e riavvio.

**Da leggere prima.** [[interfacce_blocchi#HAL (famiglie)]] · [[log_2_salute#Segni di vita]] · [[contesti_esecuzione]]

**Dove.** `platform/<micro>/` famiglie `platform_services` e `system`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/hal_platform_services_esp32s3.c` | `hal_time_us` = `esp_timer_get_time()`; `hal_context_create` = un task FreeRTOS fissato sul core del gruppo (tabella in testa al file: `GROUP_SYSTEM` → core 0, `GROUP_USER` → core 1) che chiama `round()` in un ciclo infinito; code = code FreeRTOS (in `hal_queue_send` si usa la variante da interrupt se si è dentro un interrupt: `xPortInIsrContext()`); lucchetti = mutex FreeRTOS; `hal_timer_start` = timer periodico `esp_timer` che manda la `HalCompletion` `0xFFFF` |
| `platform/esp32s3/hal_system_esp32s3.c` | watchdog = task watchdog di ESP-IDF (`esp_task_wdt_*`): `hal_watchdog_start` imposta il tempo e iscrive il task che chiama, `hal_watchdog_feed` lo azzera; `hal_reset_reason` traduce `esp_reset_reason()` (`ESP_RST_POWERON` → `RESET_POWER_ON`, `ESP_RST_TASK_WDT`/`INT_WDT`/`WDT` → `RESET_WATCHDOG`, `ESP_RST_PANIC` → `RESET_CRASH`, `ESP_RST_SW` → `RESET_COMMAND`, `ESP_RST_BROWNOUT` → `RESET_BROWNOUT`); `hal_restart` = `esp_restart()`; `hal_cpu_load` e `hal_memory_free` con le funzioni di FreeRTOS e `heap_caps_get_free_size`; `hal_big_alloc` = `heap_caps_malloc(size, MALLOC_CAP_SPIRAM)` |
| `platform/esp32s3/CMakeLists.txt` | `REQUIRES` aggiunge `platform_services system esp_timer` |
| `CMakeLists.txt` (radice), ramo `board` | dopo `project(backbone)`: per ogni cartella di `hal/` `target_link_libraries(__idf_<famiglia> INTERFACE __idf_${SBB_MICRO})`. È lo stesso problema del PC: senza, il linker non trova le funzioni HAL (provato) |
| `sdkconfig.defaults` | `CONFIG_SPIRAM=y`, `CONFIG_SPIRAM_MODE_QUAD=y` (N4R2 = PSRAM quad da 2 MB); `CONFIG_ESP_TASK_WDT_PANIC=y` (il watchdog riavvia invece di stampare solo un avviso) e `CONFIG_ESP_TASK_WDT_TIMEOUT_S=1` |
| `platform/esp32s3/bench/bench_system.c` + righe in `bench_table.c` | comandi `time` (stampa due `hal_time_us` a 1 s di distanza e la differenza), `reason`, `restart`, `wdt_starve` (avvia il watchdog e non lo nutre più), `timer N` (timer da 1 ms per N secondi, stampa quanti avvisi) |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `hal_time_us` | — | µs dall'avvio, 64 bit | — |
| `hal_watchdog_start` · `hal_watchdog_feed` | ms | — | — |
| `hal_reset_reason` · `hal_restart` | — | `POWER_ON`, `WATCHDOG`, `CRASH`, `COMMAND`, `BROWNOUT` | — |
| `hal_context_create` | funzione, `ContextId`, gruppo (sistema / utente), priorità, pila | — | `SYS_OUT_OF_MEMORY` |
| `hal_queue_create` · `hal_queue_send` · `hal_queue_receive` | posti, dimensione · voce · timeout µs | — · — · voce | `HAL_QUEUE_FULL`, `HAL_TIMEOUT` |
| `hal_lock_create` · `hal_lock` · `hal_unlock` | — | — | — |
| `hal_timer_start` | periodo µs, coda | avviso a ogni periodo | — |

**Algoritmo**

```mermaid
flowchart LR
    A(["Avvio"]) --> B["reset_reason"] --> C["watchdog_start 1 s"] --> D["Ciclo: watchdog_feed"]
    D -- "manca il feed" --> R(["Riavvio, causa = watchdog"])
```

**Passi suggeriti.**
1. `hal_platform_services_esp32s3.c`: ora, code, lucchetti, timer.
2. Contesti: task fissato sul core del gruppo, ciclo che chiama `round`.
3. `hal_system_esp32s3.c`: watchdog, causa, riavvio, carico e memoria.
4. Collegamento famiglie → piattaforma nel `CMakeLists.txt` di radice; `sdkconfig.defaults`.
5. Comandi del banco e prove della tabella di accettazione con il preset `bench`.

**Valori.** D13 (watchdog 1 s) · D83 (gruppi e priorità dei contesti).

**Non fare.** Supervisore salute ([[backlog_e8_sistema#HLT-01 · Sorvegliare le parti e fare un riavvio pulito|HLT-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| banco | `time` | differenza 1 000 000 ± 1000 |
| banco | `wdt_starve` | dopo ~1 s la scheda si riavvia; poi `reason` stampa `WATCHDOG` |
| banco | `restart`, poi `reason` | `COMMAND` |
| banco | `timer 10` | 10 000 ± 1 |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## CTX-01 · Avviare i contesti all'accensione

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E1 HAL e BSP di base | alta | 3 | [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC\|HAL-02]] · [[backlog_e1_hal_bsp#HAL-03 · Realizzare tempo, watchdog e riavvio sul micro\|HAL-03]] | [[backlog_e3_interprete_scheduler#VM-07 · Preparare i programmi di prova e il gemello\|VM-07]] · [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] |

**Obiettivo.** All'accensione `firmware_start` crea le code e i cinque contesti; ogni contesto fa il suo giro e chiama le funzioni `<modulo>_round` dei blocchi che ci vivono. I ticket seguenti aggiungono solo una riga nel giro giusto.

**Da leggere prima.** [[contesti_esecuzione#I contesti]] · [[contesti_esecuzione#Come si mettono i contesti sul micro]] · [[interfacce_blocchi#HAL (famiglie)]] (servizi di piattaforma)

**Dove.** `app/entry/`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/entry/contexts.h` (privato, nella cartella del modulo) | `extern HalQueue *queue_safety, *queue_runtime, *queue_comm, *queue_can, *queue_system;` |
| `app/entry/contexts.c` | le 5 code: `queue_safety` (16 × `HalCompletion`), `queue_runtime` (32 × `HalCompletion`), `queue_comm` (16 × `UsbEvent`), `queue_can` (32 × `CanFrame`), `queue_system` (8 × `HalCompletion`). Cinque funzioni `static void round_safety(void)`, `round_runtime`, `round_comm`, `round_can`, `round_system`: ognuna aspetta **una** voce sulla sua coda (timeout: safety e system dal timer, comm 10 ms, can 1 ms, runtime 1 ms) e poi chiama i `<modulo>_round` del suo contesto, nell'ordine di [[contesti_esecuzione#I contesti]]. All'inizio i giri sono vuoti |
| `app/entry/contexts.c` · instradamento degli avvisi | in `round_runtime`: una `HalCompletion` con `operation_id` < `0x8000` va a `scheduler_operation_done`; con il bit 15 acceso va al modulo indicato dai bit 8–14 (`OwnerId` del blocco) |
| `app/entry/entry.c` | `firmware_start`: stampa la versione ([[backlog_e0_fondamenta#FND-05 · Stampare la versione dal tag git all'avvio\|FND-05]]), chiama gli `_init` dei moduli nell'ordine di [[sequenze_7_sistema]], crea le code, avvia i timer (`hal_timer_start(1000, queue_safety)`, `hal_timer_start(10000, queue_system)`), crea i contesti con `hal_context_create` (gruppo e priorità della tabella), poi ritorna |
| `app/entry/CMakeLists.txt` | `REQUIRES common platform_services` e, man mano, i moduli che chiama |
| [[struttura_progetto#Regole di dipendenza]] | eccezione già scritta: `entry` è l'unico modulo di `app` che usa la HAL, solo per code, timer e contesti |
| `test/entry/test_entry.c` | con la piattaforma simulata: `firmware_start()`, poi `sim_step(CONTEXT_SAFETY)` dieci volte con `sim_advance_us(1000)` tra un passo e l'altro: nessun errore, il timer ha dato 10 avvisi |

**Strutture.**
- `ContextId`, `ContextGroup`, `HalQueue`, `HalCompletion`: `hal_types.h` e `hal_platform_services.h` (HAL-01)
- Gruppi, priorità e periodi: [[contesti_esecuzione#I contesti]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `firmware_start` | — | contesti avviati | `SYS_OUT_OF_MEMORY` (scritto nel log quando c'è) |
| `round_<contesto>` (privata) | — | — | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["firmware_start"]) --> B["Versione"] --> C["init dei moduli"] --> D["Code"] --> E["Timer 1 ms e 10 ms"] --> F["5 contesti"]
    F --> G["La piattaforma chiama round_X di continuo"]
    G --> H["round_X: aspetta una voce sulla coda"] --> I["chiama i _round dei blocchi"]
```

**Passi suggeriti.**
1. `contexts.c` con le cinque code e i cinque giri vuoti.
2. `firmware_start` crea code, timer e contesti.
3. Instradamento delle `HalCompletion` in `round_runtime` (per ora `scheduler_operation_done` è vuota).
4. Test al PC con `sim_step`; prova sulla scheda: il firmware parte e non si riavvia per 1 minuto.

**Valori.** D83 (gruppi e priorità) · pile: 8 KB, `runtime` 16 KB.

**Non fare.** Logica dei blocchi; scelta del core (la fa la piattaforma).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| firmware `sim` | 10 passi di `safety` con 1 ms tra l'uno e l'altro | 10 avvisi del timer ricevuti |
| firmware sulla scheda | 1 minuto acceso | nessun riavvio, `hal_cpu_load` < 5% |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-08 · Realizzare la comunicazione USB

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | alta | 3 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] | [[backlog_e4_canale_caricatore#COM-02 · Ricevere e smistare i messaggi di Flow\|COM-02]] · [[backlog_e4_canale_caricatore#COM-03 · Inviare risposte e notifiche con priorità\|COM-03]] |

**Obiettivo.** La scheda manda e riceve byte sulla USB come porta seriale; il collegamento e lo scollegamento si vedono.

**Da leggere prima.** [[interfacce_blocchi#HAL (famiglie)]] · [[standard_scheda]] · [[canale_1_collegamento#Strati del canale]]

**Dove.** `platform/<micro>/` famiglia `comm`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/hal_comm_esp32s3.c` | USB = periferica "USB Serial/JTAG" del micro (`usb_serial_jtag_driver_install`). `hal_usb_send` = `usb_serial_jtag_write_bytes` con timeout 0, `*accepted` = byte presi. Un task di piattaforma (gruppo sistema, priorità 3) legge con `usb_serial_jtag_read_bytes` (al massimo 64 byte, 10 ms) e manda `UsbEvent` `USB_DATA` nella coda impostata con `hal_usb_set_receiver`; ogni 10 ms controlla `usb_serial_jtag_is_connected()` e al cambio manda `USB_CONNECTED` o `USB_DISCONNECTED` |
| `sdkconfig.defaults` | **la console non deve più usare la USB**, altrimenti i `printf` si mescolano ai messaggi per Flow: `CONFIG_ESP_CONSOLE_UART_DEFAULT=y` e `CONFIG_ESP_CONSOLE_SECONDARY_NONE=y` |
| `sdkconfig.bench` + preset `bench` | il banco tiene la console sulla USB: `CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y`; nel preset `bench` `SDKCONFIG_DEFAULTS` = `sdkconfig.defaults;sdkconfig.bench` |
| `platform/esp32s3/CMakeLists.txt` | `REQUIRES` aggiunge `comm esp_driver_usb_serial_jtag` |
| `tools/usb_echo.py` | prova dal PC (pyserial): manda 10 KB casuali e controlla che tornino uguali; sulla scheda un firmware `board` con `firmware_start` di prova che rimanda indietro ogni `USB_DATA` (solo per questa prova, non si fa il commit) |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `hal_usb_send` | byte, quanti | quanti accettati | `HAL_QUEUE_FULL` |
| `hal_usb_set_receiver` | coda | pezzi arrivati, collegato / scollegato nella coda | — |

**Algoritmo**

```mermaid
flowchart LR
    A["Byte dal PC"] --> B["Buffer di ricezione"] --> C(["Avviso al Canale Flow"])
    D(["usb_send"]) --> E["Buffer di uscita"] --> F["PC"]
```

**Passi suggeriti.**
1. `hal_usb_send` e il task di ricezione.
2. Avvisi di collegamento e scollegamento.
3. `sdkconfig.defaults` e `sdkconfig.bench` (dopo questo ticket la riga della versione di [[backlog_e0_fondamenta#FND-05 · Stampare la versione dal tag git all'avvio|FND-05]] esce sulla UART0, non più sulla USB: è voluto).
4. Prova con `tools/usb_echo.py`.

**Valori.** —

**Non fare.** Delimitazione dei pacchetti e codifica ([[backlog_e4_canale_caricatore#COM-01 · Codificare i messaggi con Protocol Buffers e COBS|COM-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| `tools/usb_echo.py` | 10 KB mandati | 10 KB ricevuti uguali |
| cavo staccato e riattaccato | coda del ricevitore | `USB_DISCONNECTED` poi `USB_CONNECTED` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-10 · Realizzare la memoria persistente e gli slot

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | alta | 5 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] | [[backlog_e4_canale_caricatore#PRG-01 · Ricevere un pacchetto nello slot nuovo\|PRG-01]] · [[backlog_e8_sistema#SET-01 · Leggere e scrivere le impostazioni\|SET-01]] · [[backlog_e8_sistema#LOG-02 · Tenere la scatola nera\|LOG-02]] · [[backlog_e11_aggiornamento_firmware#FW-01 · Ricevere il firmware via USB\|FW-01]] |

**Obiettivo.** Si leggono e scrivono impostazioni chiave-valore e i due slot di pacchetto e firmware; si sceglie lo slot di avvio.

**Da leggere prima.** [[dati_4_salvataggio#Dove sta cosa]] · [[firmware_1_slot#Slot]] · [[caricatore_1_ricezione#Due slot]] · [[scelte_implementazione#Memoria persistente (flash 4 MB)]]

**Dove.** `platform/<micro>/` famiglia `storage`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `partitions.csv` (radice) | la tabella di [[scelte_implementazione#Memoria persistente (flash 4 MB)]] in formato ESP-IDF: `nvs` (data, nvs), `otadata` (data, ota), `phy_init`, `fw_0` (app, ota_0), `fw_1` (app, ota_1), `pkg_0`, `pkg_1`, `topology`, `blackbox` (data, sottotipo `0x40`) |
| `sdkconfig.defaults` | `CONFIG_PARTITION_TABLE_CUSTOM=y`, `CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="partitions.csv"`, `CONFIG_ESPTOOLPY_FLASHSIZE_4MB=y`, `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y` |
| `platform/esp32s3/hal_storage_esp32s3.c` | partizioni: `PartitionId` → etichetta (`pkg_0`…), `esp_partition_find_first`, `esp_partition_read` / `write` / `erase_range`; `hal_storage_map` = `esp_partition_mmap` (sola lettura, attraverso la cache); **prima di scrivere bisogna cancellare** (la flash passa solo da 1 a 0), offset fuori dalla partizione → `HAL_INVALID_PARAM`, errore della flash → `HAL_IO`. Chiave-valore: `nvs_flash_init` all'avvio, spazio dei nomi `sbb`, chiave `k` + 4 cifre esadecimali (`k0011`), `nvs_get_blob` / `nvs_set_blob` + `nvs_commit`. Slot del firmware: `hal_boot_slot` = `esp_ota_set_boot_partition` (con `trial` = 1 la nuova immagine parte "da provare": se non si chiama `hal_boot_confirm` = `esp_ota_mark_app_valid_cancel_rollback` prima del riavvio successivo, il bootloader torna indietro); `hal_boot_info` con `esp_ota_get_running_partition` e `esp_ota_get_state_partition` (`last_trial_failed` = l'altro slot è `ESP_OTA_IMG_INVALID` o `ABORTED`). `hal_retained`: array di 4096 byte con `RTC_NOINIT_ATTR` |
| `platform/esp32s3/CMakeLists.txt` | `REQUIRES` aggiunge `storage nvs_flash esp_partition app_update` |
| `platform/esp32s3/bench/bench_storage.c` + righe in `bench_table.c` | `kv_set KEY VAL`, `kv_get KEY`, `part_write P OFF TEXT`, `part_read P OFF N`, `boot_info`, `retained_write TEXT`, `retained_read`, `starve` (fa scattare il watchdog) |

**Strutture.**
- Cosa si salva e dove: [[dati_4_salvataggio#Dove sta cosa]]

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `hal_storage_read` · `hal_storage_write` · `hal_storage_erase` | `PartitionId`, offset, byte | byte · esito | `HAL_INVALID_PARAM`, `HAL_IO` |
| `hal_kv_get` · `hal_kv_set` · `hal_kv_erase_all` | chiave u16, byte | byte · esito | `HAL_IO` |
| `hal_boot_slot` · `hal_boot_confirm` · `hal_boot_info` | slot, da provare · — · — | — · — · slot attuale, da provare | — |
| `hal_retained` | — | zona di 4 KB che sopravvive al riavvio | — |

**Algoritmo**

```mermaid
flowchart LR
    A["Zone"] --> K["Chiave-valore"]
    A --> P["Pacchetto: slot 1 e 2"]
    A --> F["Firmware: slot 1 e 2"]
    A --> N["Scatola nera: zona che sopravvive al riavvio"]
```

**Passi suggeriti.**
1. `partitions.csv` e `sdkconfig.defaults`; controlla con `cmake --build --preset board --target partition-table` che la tabella sia accettata.
2. Partizioni: lettura, cancellazione, scrittura.
3. Chiave-valore su NVS.
4. Slot del firmware e conferma.
5. `hal_retained`.
6. Comandi del banco e prove.

**Valori.** D53 (due slot uguali) · D58 (scatola nera ~200 record) · D79 (bootloader con ritorno automatico) · D82 (partizioni).

**Non fare.** Regole delle chiavi ammesse ([[backlog_e8_sistema#SET-01 · Leggere e scrivere le impostazioni|SET-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| banco `kv_set 0x11 42` | spegni e riaccendi, `kv_get 0x11` | 42 |
| `part_write 1 0 ciao` | `part_read 1 0 4` | `ciao` |
| firmware scritto in `fw_1` e `hal_boot_slot(1, 1)` | riavvio senza conferma, poi altro riavvio | torna a `fw_0` |
| `retained_write abc`, poi `starve` | dopo il riavvio `retained_read` | `abc` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-11 · Scrivere le tabelle del BSP Backbone

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E1 HAL e BSP di base | alta | 3 | [[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]] | [[backlog_e1_hal_bsp#HAL-04 · Realizzare pin e analogico\|HAL-04]] · [[backlog_e1_hal_bsp#HAL-05 · Realizzare il bus I2C, SPI e UART senza bloccare\|HAL-05]] · [[backlog_e1_hal_bsp#HAL-06 · Realizzare l'invio e la ricezione di impulsi\|HAL-06]] · [[backlog_e1_hal_bsp#HAL-07 · Realizzare PWM e cattura dei fronti\|HAL-07]] · [[backlog_e1_hal_bsp#HAL-09 · Realizzare la comunicazione CAN\|HAL-09]] · [[backlog_e1_hal_bsp#HAL-13 · Realizzare la catena di LED\|HAL-13]] · [[backlog_e5_righe_sicurezza#ROW-01 · Pilotare i gate delle righe in modo sicuro\|ROW-01]] |

**Obiettivo.** Il BSP contiene solo dati: righe, pin, espansori, indirizzi, limiti. Se cambia la scheda cambia solo qui.

**Da leggere prima.** [[mappa_hardware_backbone]] · [[struttura_progetto#Regole di dipendenza]]

**Dove.** `bsp/backbone/`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `bsp/backbone/include/board.h` | i tipi delle tabelle e le dichiarazioni `extern`: `RowPin { const char *name; uint8_t expander_addr; uint8_t p_bit; uint8_t n_bit; uint8_t mcu_pin; uint8_t adc_unit; uint8_t adc_channel; }` · `extern const RowPin board_rows[16];` · `SignalPin { SignalId id; uint8_t mcu_pin; uint8_t active_level; }` · `extern const SignalPin board_signals[5];` · `BusPins { BusId id; uint8_t pin[4]; uint32_t hz; }` (I2C: SDA, SCL; SPI: SCLK, MOSI, MISO, CS; UART: TX, RX) · `extern const BusPins board_buses[4];` · `CanPins { uint8_t tx, rx; }` · `extern const CanPins board_can;` · `MatrixPins { uint8_t expander_addr; }` · `extern const MatrixPins board_matrix;` · `BoardLimits { uint16_t fixed_limit_ma, full_scale_ma, shunt_mohm, matrix_switch_ma, matrix_ron_ohm; }` · `extern const BoardLimits board_limits;` |
| `bsp/backbone/board.c` | le tabelle con i valori di [[mappa_hardware_backbone]]: 16 righe da `PORT_A0` a `UP8` (espansori `0x20` e `0x22`), segnali (`VPORT_SEL` IO12, `VPORT_EN` IO34, `GEN_PWM` IO40, `LED_DATA` IO48, `CURRENT_ALERT` IO36), bus, CAN, matrice (`0x21`), limiti (1700, 2048, 40, 15, 50) |
| `bsp/backbone/CMakeLists.txt` | `sbb_module(REQUIRES common)` |
| `test/bsp_backbone/test_bsp_backbone.c` | controlla: 16 righe, nomi unici, nessun bit P o N usato due volte sullo stesso espansore, nessun pin del micro usato due volte tra righe e segnali |

**Strutture.**
- Righe e gate: [[mappa_hardware_backbone#Righe]]
- Bus e indirizzi: [[mappa_hardware_backbone#Bus e indirizzi]]
- Segnali di controllo: [[mappa_hardware_backbone#Segnali di controllo]]
- Limiti: [[mappa_hardware_backbone#Limiti per le soglie]]
- Tabelle costanti in `bsp/backbone/board.c`:
  - `RowPins[16]`: `name`, `expander_addr`, `p_bit`, `n_bit`, `mcu_pin`, `adc_unit`, `adc_channel`
  - `SignalPins[]`: `SignalId`, `mcu_pin`, `active_level`
  - `BusPins[]`: `BusId`, pin (SDA/SCL o SCLK/MOSI/MISO/CS o TX/RX), frequenza
  - `Limits`: `fixed_limit_ma` (1700 finché non è misurato), `full_scale_ma` (2048), `shunt_mohm` (40), `matrix_switch_ma` (15), `matrix_ron_ohm` (50, da misurare)

**Funzioni.** Nessuna funzione nuova.

**Algoritmo**

```mermaid
flowchart LR
    M["mappa_hardware_backbone"] --> T["Tabelle BSP"] --> P["platform le legge"]
```

**Passi suggeriti.**
1. Tipi in `board.h`.
2. Tabella delle righe copiando [[mappa_hardware_backbone#Righe]] (nome, espansore, bit P, bit N, pin, ADC).
3. Segnali, bus, CAN, matrice, limiti.
4. Test di coerenza.

**Valori.** D2 · D5 · D6.

**Non fare.** Logica nel BSP (regola 5).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| `test_bsp_backbone` | build `sim` | passa |
| tabella righe | confronto con la mappa | 16 righe uguali, da `PORT_A0` a `UP8` |
| BSP | revisione | solo tabelle `const`, nessuna funzione |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-04 · Realizzare pin e analogico

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | alta | 3 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]] · [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] | [[backlog_e6_io_dispositivi#IO-02 · Leggere e scrivere pin e tensioni\|IO-02]] · [[backlog_e7_misura_generatore#MEAS-01 · Misurare livello e tensione su una riga\|MEAS-01]] |

**Obiettivo.** Sulla scheda si legge e scrive un pin e si legge una tensione su una riga.

**Da leggere prima.** [[interfacce_blocchi#HAL (famiglie)]] · [[mappa_hardware_backbone#Righe]] · [[mappa_hardware_backbone#Limiti per le soglie]]

**Dove.** `platform/<micro>/` famiglie `pin` e `analog`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/hal_pin_esp32s3.c` | le 5 funzioni di `hal_pin.h`: riga → `board_rows[row].mcu_pin`, segnale → `board_signals[]` (BSP, [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]]); driver GPIO di ESP-IDF (`gpio_config`, `gpio_set_level`, `gpio_get_level`); riga ≥ 16 o segnale sconosciuto → `HAL_UNKNOWN_ID` |
| `platform/esp32s3/hal_analog_esp32s3.c` | `hal_analog_read`: driver ADC "oneshot" con calibrazione a curva (`adc_oneshot_*`, `adc_cali_create_scheme_curve_fitting`), unità e canale da `board_rows[row]`, attenuazione 12 dB; ADC2 occupato dalla radio → `HAL_BUSY`. `hal_analog_stream`: driver ADC continuo (`adc_continuous_*`) alla frequenza chiesta, i campioni convertiti in mV nel buffer, poi `HalCompletion` con `length` = quanti; **da verificare al banco** se il continuo funziona anche sulle righe dell'ADC2: se no, `HAL_INVALID_PARAM` per quelle righe e nota nel ticket |
| `platform/esp32s3/CMakeLists.txt` | `REQUIRES` aggiunge `pin analog esp_driver_gpio esp_adc` e il BSP (`backbone`) |
| `platform/esp32s3/bench/bench_pin.c` + righe in `bench_table.c` | `pin_read R`, `pin_write R L`, `mv R` (stampa i mV), `stream R HZ N` (stampa quanti campioni e media) |

**Strutture.**
- Tabella righe → pin del micro: [[mappa_hardware_backbone#Righe]]

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `hal_pin_mode` · `hal_pin_write` · `hal_pin_read` | `RowId`, `INPUT` / `OUTPUT` / `INPUT_PULLUP` · `RowId`, livello · `RowId` | — · — · livello | `HAL_UNKNOWN_ID` |
| `hal_signal_write` · `hal_signal_read` | `SignalId`, livello · `SignalId` | — · livello | `HAL_UNKNOWN_ID` |
| `hal_analog_read` | `RowId` | mV (u16), calibrati | `HAL_UNKNOWN_ID`, `HAL_BUSY` (ADC2 con la radio) |
| `hal_analog_stream` | `RowId`, Hz, buffer u16[], quanti, `done` | campioni in mV | `HAL_INVALID_PARAM` |

**Algoritmo**

```mermaid
flowchart LR
    A(["analog_read riga"]) --> B["BSP: riga → pin"] --> C["Conversione"] --> D["Calibrazione"] --> E(["Volt"])
```

**Passi suggeriti.**
1. `hal_pin_esp32s3.c` con la tabella del BSP.
2. `hal_analog_read` con calibrazione.
3. `hal_analog_stream` con il driver continuo; prova anche su una riga `UP*` (ADC2) e scrivi il risultato.
4. Comandi del banco e prove.

**Valori.** D9 (misura analogica fino a 10 kS/s).

**Non fare.** Gate P/N delle righe (sono degli espansori, [[backlog_e5_righe_sicurezza#ROW-01 · Pilotare i gate delle righe in modo sicuro|ROW-01]]); nota sulle righe UP3…UP8 con la radio: solo un avviso nel log.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| `PORT_A0` collegata a 3,3 V | banco `pin_read 0` | 1 |
| `PORT_A1` a 1,65 V da alimentatore | banco `mv 1` | 1650 ± 30 |
| banco `stream 1 10000 10000` | fine | 10 000 campioni, media 1650 ± 30 |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-05 · Realizzare il bus I2C, SPI e UART senza bloccare

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | alta | 5 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]] · [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] | [[backlog_e5_righe_sicurezza#PWR-01 · Misurare tensione e corrente ogni millisecondo\|PWR-01]] · [[backlog_e5_righe_sicurezza#ROW-01 · Pilotare i gate delle righe in modo sicuro\|ROW-01]] · [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus\|IO-03]] |

**Obiettivo.** Una transazione su bus parte subito e avvisa quando finisce; chi la chiede non resta bloccato.

**Da leggere prima.** [[interfacce_blocchi#HAL (famiglie)]] · [[mappa_hardware_backbone#Bus e indirizzi]] · [[standard_scheda]]

**Dove.** `platform/<micro>/` famiglia `bus`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/hal_bus_esp32s3.c` | una coda di richieste e **un task di piattaforma per bus** (4 task, gruppo sistema, priorità 4): `hal_bus_transfer` controlla i parametri, mette la richiesta nella coda del suo bus e ritorna subito (`HAL_BUSY` se la coda, 4 posti, è piena); il task esegue la transazione con le funzioni bloccanti del driver e alla fine scrive la `HalCompletion` nella coda di `done`. I2C: driver "i2c master" (`i2c_new_master_bus`, `i2c_master_bus_add_device` per indirizzo, la prima volta che si usa, `i2c_master_transmit_receive` / `transmit` / `receive`, timeout 50 ms); NACK → `HAL_NO_ACK`, timeout → `HAL_TIMEOUT`. SPI: `spi_bus_initialize` + `spi_bus_add_device` (modo 0, 1 MHz, CS = indirizzo 0 → IO33), `spi_device_transmit`. UART: `uart_driver_install`, `uart_write_bytes`, `uart_read_bytes` con 50 ms |
| `platform/esp32s3/CMakeLists.txt` | `REQUIRES` aggiunge `bus esp_driver_i2c esp_driver_spi esp_driver_uart` |
| `platform/esp32s3/bench/bench_bus.c` + righe in `bench_table.c` | `i2c B ADDR REG N` (scrive il registro, legge N byte, li stampa), `bus_return_time` (misura quanto impiega `hal_bus_transfer` a ritornare durante una transazione lunga) |

**Strutture.**
- Bus disponibili e pin: [[mappa_hardware_backbone#Bus e indirizzi]]

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `hal_bus_transfer` | `BusId`, indirizzo, tx (byte, quanti), rx (buffer, quanti), `done` | — (subito) | `HAL_UNKNOWN_ID`, `HAL_BUSY` |
| `HalCompletion` | — | `ERR_OK`, `HAL_NO_ACK`, `HAL_TIMEOUT`; byte ricevuti | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["bus_transfer"]) --> B{"Bus libero?"}
    B -- no --> E(["Errore: occupato"])
    B -- sì --> C["Avvia con la periferica del micro"] --> D(["Ritorna subito"])
    I(["Fine dalla periferica"]) --> F["Avviso di fine con esito e byte"]
```

**Passi suggeriti.**
1. Coda e task per bus, `hal_bus_transfer` che ritorna subito.
2. I2C interno e utente (pin e frequenze da `board_buses[]`).
3. SPI di espansione.
4. UART.
5. Comandi del banco e prove.

**Valori.** D39 (I2C 400 kHz, SPI 1 MHz, UART 115200). · D84 (I2C interno usato solo dal contesto `safety`) · SPI: indirizzo = chip select (0 = IO33), modo 0 · UART: indirizzo ignorato, `rx` = quanti byte aspettare · timeout fisso della HAL 50 ms (quello del programma lo gestisce [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus|IO-03]])

**Non fare.** Coda di più richieste e timeout (sono di Accesso I/O, [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus|IO-03]]); formati dei chip.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| INA226 su I2C interno a 0x40 | banco `i2c 0 0x40 0xFF 2` | `0x22 0x60` (id del costruttore del datasheet) |
| indirizzo senza chip | banco `i2c 1 0x55 0x00 1` | `ERR 0x0F03` (`HAL_NO_ACK`) |
| transazione lunga in corso | banco `bus_return_time` | < 50 µs |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-06 · Realizzare l'invio e la ricezione di impulsi

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | media | 5 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]] · [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] | [[backlog_e6_io_dispositivi#IO-04 · Inviare e ricevere sequenze di impulsi\|IO-04]] |

**Obiettivo.** Una lista di coppie livello + durata viene mandata o ricevuta su una riga da una periferica hardware, senza usare il processore durante la sequenza.

**Da leggere prima.** [[interfacce_blocchi#HAL (famiglie)]] · [[interno_11_accesso_io#Sequenza di impulsi]] · [[dati_5_strutture_interne#Sequenza di impulsi]]

**Dove.** `platform/<micro>/` famiglia `pulse`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/hal_pulse_esp32s3.c` | periferica RMT a 10 MHz (1 tick = 100 ns, la stessa unità degli elementi). Invio: canale TX sul pin della riga (`rmt_new_tx_channel`, codificatore "copy"); ogni elemento (bit 31 livello, bit 0–30 durata) diventa mezzo `rmt_symbol_word_t`: **un mezzo simbolo tiene al massimo 32 767 tick (3,27 ms)**, le durate più lunghe si spezzano in più mezzi simboli con lo stesso livello. Ricezione: canale RX (`rmt_new_rx_channel`, `rmt_receive` con `signal_range_max_ns` = silenzio); i simboli ricevuti si riconvertiscono in elementi (due mezzi uguali consecutivi si uniscono). Fine (callback dell'RMT, dentro l'interrupt) → solo `hal_queue_send` della `HalCompletion`. Più di 256 elementi → `HAL_INVALID_PARAM`. Timeout con un `esp_timer` a colpo singolo → `HAL_TIMEOUT` |
| `platform/esp32s3/CMakeLists.txt` | `REQUIRES` aggiunge `pulse esp_driver_rmt` |
| `platform/esp32s3/bench/bench_pulse.c` + righe in `bench_table.c` | `pulse_square R N US` (N impulsi alti e bassi di US µs), `onewire_reset R` (impulso basso di 480 µs, poi ricezione per 1 ms, stampa gli elementi) |

**Strutture.**
- `PulseSequence`: [[dati_5_strutture_interne#Sequenza di impulsi]]
- Elemento (u32: bit 31 livello, bit 0–30 durata in 100 ns), max 256: [[dati_8_servizi#Elementi degli impulsi]]

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `hal_pulse_send` | `RowId`, elementi u32[], quanti, `done` | — | `HAL_INVALID_PARAM` (oltre 256) |
| `hal_pulse_receive` | `RowId`, buffer u32[], massimo, silenzio µs, timeout µs, `done` | quanti in `HalCompletion.length` | `HAL_TIMEOUT` |

**Algoritmo**

```mermaid
flowchart LR
    A(["pulse_send"]) --> B["Converti livello + durata<br/>nel formato della periferica"] --> C["Avvia"] --> D(["Avviso di fine"])
```

**Passi suggeriti.**
1. Conversione elemento ↔ mezzo simbolo, con lo spezzamento delle durate lunghe; provala prima al PC con un test della sola funzione di conversione (`test/platform_esp32s3_pulse/` compila solo quel file).
2. Invio sul canale TX.
3. Ricezione con silenzio e timeout.
4. Comandi del banco: prima l'onda quadra con l'oscilloscopio, poi un sensore a un filo (es. DS18B20 con resistenza da 4,7 kΩ).

**Valori.** D15 (timeout impulsi 1 s, usato da [[backlog_e6_io_dispositivi#IO-04 · Inviare e ricevere sequenze di impulsi|IO-04]]). · ricezione finita dopo il silenzio indicato (predefinito 100 µs) · periferica RMT del micro (solo in `platform`).

**Non fare.** Protocolli specifici (li fa il driver in bytecode).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| banco `pulse_square 0 10 500` | oscilloscopio | 1 kHz, 10 impulsi |
| elemento di 10 ms | conversione | 4 mezzi simboli, somma 100 000 tick |
| DS18B20 sulla riga 0 | banco `onewire_reset 0` | risposta di presenza (basso 60–240 µs) negli elementi |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-07 · Realizzare PWM e cattura dei fronti

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | media | 3 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]] · [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] | [[backlog_e7_misura_generatore#MEAS-02 · Misurare in continuo, fronti e frequenza\|MEAS-02]] · [[backlog_e7_misura_generatore#GEN-01 · Generare una tensione di riferimento\|GEN-01]] |

**Obiettivo.** Si genera un'onda quadra su un pin e si catturano i fronti di un segnale.

**Da leggere prima.** [[interfacce_blocchi#HAL (famiglie)]] · [[mappa_hardware_backbone#Segnali di controllo]] · [[misura_1_modello#Cosa si può generare]]

**Dove.** `platform/<micro>/` famiglia `pwm_capture`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/hal_pwm_capture_esp32s3.c` | PWM con LEDC (`ledc_timer_config`, `ledc_channel_config`): la risoluzione si sceglie per la frequenza (80 MHz / Hz, al massimo 13 bit; a 1 MHz restano 6 bit), duty ‰ arrotondato; `*real_hz` = frequenza davvero ottenuta; frequenza impossibile → `HAL_INVALID_PARAM`. Cattura con MCPWM capture (`mcpwm_new_capture_timer`, `mcpwm_new_capture_channel`, tutti e due i fronti): nella callback si salva ora e livello nel buffer; a fine finestra (`esp_timer`) `HalCompletion` con `length` = quanti fronti; cattura già attiva → `HAL_BUSY` |
| `platform/esp32s3/hal_analog_esp32s3.c` | `hal_analog_write(SIGNAL_GEN_PWM, mv)`: modulatore sigma-delta su IO40 (`sdm_new_channel`, `sdm_channel_set_pulse_density`), densità = mV × 255 / 3300 − 128 |
| `platform/esp32s3/CMakeLists.txt` | `REQUIRES` aggiunge `pwm_capture esp_driver_ledc esp_driver_mcpwm esp_driver_sdm` |
| `platform/esp32s3/bench/bench_pwm.c` + righe in `bench_table.c` | `pwm R HZ PERMILLE` (stampa la frequenza reale), `pwm_stop R`, `capture R MS` (stampa quanti fronti), `ref MV` |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `hal_pwm_start` · `hal_pwm_stop` | `RowId` o `SignalId`, Hz, duty ‰ · id | Hz reali | `HAL_INVALID_PARAM` |
| `hal_capture_edges` | `RowId`, finestra µs, buffer `Edge[]` (ora µs u32 + livello u8), massimo, `done` | quanti | `HAL_BUSY` |

**Algoritmo**

```mermaid
flowchart LR
    A(["pwm_start"]) --> B{"Frequenza ottenibile?"}
    B -- no --> E(["Errore"])
    B -- sì --> C["Configura timer"] --> D(["Frequenza reale"])
```

**Passi suggeriti.**
1. `hal_pwm_start` / `hal_pwm_stop` con la scelta della risoluzione.
2. `hal_capture_edges`.
3. `hal_analog_write` con il sigma-delta.
4. Comandi del banco e prove con oscilloscopio e generatore di funzioni.

**Valori.** D9 (onda quadra fino a 1 MHz, digitale 1 MS/s).

**Non fare.** Limite di corrente verso la matrice ([[backlog_e7_misura_generatore#GEN-01 · Generare una tensione di riferimento|GEN-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| banco `pwm 0 1000 500` | oscilloscopio | 1 kHz ± 0,1%, duty 50% |
| banco `pwm 0 1000000 500` | oscilloscopio | 1 MHz |
| 10 kHz da generatore sulla riga 1 | banco `capture 1 10` | 200 ± 2 fronti |
| banco `ref 1650` | multimetro sull'uscita del filtro | 1650 mV ± 50 |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-09 · Realizzare la comunicazione CAN

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | media | 3 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]] · [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] | [[backlog_e10_piu_schede#CAN-01 · Avviare Cyphal con identità e presenza\|CAN-01]] |

**Obiettivo.** La scheda manda e riceve frame CAN alla velocità decisa.

**Da leggere prima.** [[interfacce_blocchi#HAL (famiglie)]] · [[mappa_hardware_backbone#CAN]] · [[dati_3_protocollo_can#Bus]]

**Dove.** `platform/<micro>/` famiglia `comm`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/hal_comm_esp32s3.c` | CAN = periferica TWAI del micro: `twai_driver_install` con 500 kbit/s (`TWAI_TIMING_CONFIG_500KBITS`), filtro "accetta tutto", pin da `board_can` ([[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]]), poi `twai_start`. `hal_can_send`: `twai_transmit` con timeout 0, id esteso (`TWAI_MSG_FLAG_EXTD`); coda piena → `HAL_QUEUE_FULL`; bus spento → `HAL_IO`. Un task di piattaforma (gruppo sistema, priorità 3) fa `twai_receive` e manda `CanFrame` (con `hal_time_us`) nella coda del ricevitore; se lo stato è "bus off" avvia `twai_initiate_recovery`. `hal_can_state` legge `twai_get_status_info` |
| `platform/esp32s3/CMakeLists.txt` | `REQUIRES` aggiunge `driver` (dove sta TWAI in ESP-IDF 5.3) |
| `platform/esp32s3/bench/bench_can.c` + righe in `bench_table.c` | `can_send N` (N frame con un contatore), `can_count` (frame ricevuti), `can_state` |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `hal_can_send` | id 29 bit, dati (≤ 8 B, solo CAN classico) | — | `HAL_QUEUE_FULL`, `HAL_IO` |
| `hal_can_set_receiver` · `hal_can_state` | coda · — | frame nella coda · attivo, passivo, spento | — |

**Algoritmo**

```mermaid
flowchart LR
    A(["can_send"]) --> B["Coda hardware"] --> C["Bus"]
    C --> D["Frame ricevuto"] --> E(["Avviso al Ponte CAN"])
```

**Passi suggeriti.**
1. Avvio del TWAI con i pin del BSP.
2. Invio e task di ricezione.
3. Stato del bus e ripresa dopo "bus off".
4. Prova con due schede: una `can_send 1000`, l'altra `can_count`.

**Valori.** D46 (500 kbit/s). · D91 (CAN classico 8 B; nessun filtro hardware: filtra libcanard).

**Non fare.** Protocollo Cyphal ([[backlog_e10_piu_schede#CAN-01 · Avviare Cyphal con identità e presenza|CAN-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| due schede collegate | `can_send 1000` sulla prima | `can_count` sulla seconda = 1000 |
| cavo staccato | `can_send 1` | `ERR` con codice, la scheda risponde ancora a `hello` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-12 · Registrare gli interrupt con la parte immediata

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | alta | 3 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC\|HAL-02]] · [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] | [[backlog_e2_bus_interno#BUS-04 · Smistare gli eventi degli interrupt\|BUS-04]] · [[backlog_e5_righe_sicurezza#SAF-02 · Intervenire su corto e sovracorrente\|SAF-02]] |

**Obiettivo.** Un interrupt hardware esegue solo una parte immediata breve che scrive l'evento con l'ora in un anello; il resto si fa fuori dall'interrupt.

**Da leggere prima.** [[segnali_2_consegna#Interrupt]] · [[segnali_2_consegna#I tre passi]]

**Dove.** `platform/<micro>/` famiglia `system` (`interrupt_register`)

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/hal_system_esp32s3.c` | anello statico di 64 `IrqEvent` con `head` e `tail` (`uint8_t`, letti e scritti in modo atomico) e contatore `irq_lost`. `hal_interrupt_register`: `gpio_install_isr_service` (una volta), poi `gpio_set_intr_type` e `gpio_isr_handler_add` con una funzione in IRAM; l'argomento della funzione porta il numero di rete. **Parte immediata** (`IRAM_ATTR`): legge `esp_timer_get_time()` per prima cosa, legge il livello, scrive l'`IrqEvent` se c'è posto (altrimenti `irq_lost++`), manda una `HalCompletion` con `operation_id` 0 nella coda di `hal_irq_set_notify`, salva la sua durata massima. `hal_irq_take` toglie la voce più vecchia (`HAL_EMPTY` se vuoto) |
| `platform/sim/hal_system_sim.c` | stesso anello; `sim_trigger_edge` fa la parte immediata |
| [[catalogo_errori]] | `HAL_EMPTY` (`0x0F09`) già aggiunto |
| `platform/esp32s3/bench/bench_irq.c` + righe in `bench_table.c` | `irq R` (registra la riga, poi stampa ogni evento che arriva per 10 s), `irq_stats` (persi e durata massima della parte immediata in µs) |
| `test/platform_sim/test_platform_sim.c` | test dell'anello: 100 fronti senza leggere → 64 tenuti, `irq_lost` = 36 |

**Strutture.**
- `IrqEvent` e anello: [[dati_5_strutture_interne#Anello degli interrupt]]

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `hal_interrupt_register` | `RowId` o `SignalId`, fronte, numero di rete del topic | — | `HAL_UNKNOWN_ID` |

**Algoritmo**

```mermaid
flowchart LR
    I(["Interrupt"]) --> A["Leggi l'ora"] --> B["Scrivi evento + ora nell'anello"] --> C["Sveglia lo smistatore"] --> D(["Esci"])
```

**Passi suggeriti.**
1. Anello e `hal_irq_take` / `hal_irq_lost`, prima al PC con `sim_trigger_edge`.
2. `hal_interrupt_register` e la parte immediata sulla scheda.
3. Avviso di sveglia e misura della durata.
4. Comandi del banco e prove con pulsante e generatore.

**Valori.** D26 (anello 64) · D22 (azione di sistema ≤ 100 µs).

**Non fare.** Smistamento agli iscritti ([[backlog_e2_bus_interno#BUS-04 · Smistare gli eventi degli interrupt|BUS-04]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| pulsante sulla riga 2 | banco `irq 2` e pressione | evento con `network` `0x0012` e ora |
| generatore a 100 kHz per 1 ms, nessuno legge | `irq_stats` | persi > 0, nell'anello 64 |
| banco `irq_stats` | dopo 1000 fronti | durata massima < 5 µs |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HAL-13 · Realizzare la catena di LED

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E1 HAL e BSP di base | media | 2 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]] · [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] | [[backlog_e5_righe_sicurezza#LED-01 · Colorare i LED delle righe\|LED-01]] |

**Obiettivo.** I 16 LED WS2812 si accendono con i colori chiesti, senza tenere occupato il processore.

**Da leggere prima.** [[interfacce_blocchi#HAL (famiglie)]] · [[mappa_hardware_backbone#Bus e indirizzi]]

**Dove.** `platform/<micro>/` famiglia `led_strip`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/hal_led_strip_esp32s3.c` | RMT TX a 10 MHz su `LED_DATA` con un codificatore a byte (`rmt_new_bytes_encoder`): bit 0 = 4 tick alto + 8 basso, bit 1 = 8 alto + 4 basso (circa 800 kHz); ordine **GRB**; dopo i 48 byte un livello basso di **almeno 300 µs** (reset dei WS2812B recenti; 50 µs non bastano). Un invio ancora in corso → `HAL_BUSY`. Fine → `HalCompletion` |
| `platform/esp32s3/CMakeLists.txt` | `REQUIRES` aggiunge `led_strip esp_driver_rmt` |
| `platform/esp32s3/bench/bench_led.c` + righe in `bench_table.c` | `leds R G B` (tutti dello stesso colore), `leds_rainbow S` (arcobaleno che scorre per S secondi a 50 scritture al secondo, stampa il carico del processore) |

**Strutture.**
- Colori: 16 × RGB u8

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `hal_led_strip_write` | colori [16][3], `done` | — | `HAL_BUSY` |

**Algoritmo**

```mermaid
flowchart LR
    A(["hal_led_strip_write"]) --> B["RGB → GRB, bit → impulsi 800 kHz"] --> C["Periferica impulsi su LED_DATA (IO48)"] --> D(["HalCompletion"])
```

**Passi suggeriti.**
1. Codificatore a byte con i tempi della tabella e il reset da 300 µs.
2. `hal_led_strip_write` con avviso di fine.
3. Comandi del banco e prove.

**Valori.** D93 (famiglia Catena LED).

**Non fare.** Colori per stato e animazioni ([[backlog_e5_righe_sicurezza#LED-01 · Colorare i LED delle righe|LED-01]], [[backlog_e5_righe_sicurezza#LED-02 · Mostrare la modalità con i LED|LED-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| banco `leds 255 0 0` | guarda la scheda | 16 LED rossi |
| banco `leds_rainbow 10` | 10 s | nessun tremolio, carico < 5% |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].
