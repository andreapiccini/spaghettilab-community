---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-12
tags: [backlog, firmware, implementazione, epic/e6]
---

# 12.7 · Backlog · E6 Accesso I/O e dispositivi

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e5_righe_sicurezza]] · Avanti: [[backlog_e7_misura_generatore]]

> **Milestone:** un sensore I2C letto da un driver in bytecode, valore visto al PC.

**Prima di questo epic:** [[backlog_e3_interprete_scheduler|E3 Interprete e scheduler]] · [[backlog_e4_canale_caricatore|E4 Canale Flow e caricatore]] · [[backlog_e5_righe_sicurezza|E5 Righe, sicurezza, alimentazione, LED]]. Ticket: 8 · punti: 25.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 62 | [[backlog_e6_io_dispositivi#IO-01 · Controllare risorse e righe prima di ogni accesso\|IO-01]] · Controllare risorse e righe prima di ogni accesso | story | alta | 2 | VM-05 · ROW-02 |
| 63 | [[backlog_e6_io_dispositivi#IO-02 · Leggere e scrivere pin e tensioni\|IO-02]] · Leggere e scrivere pin e tensioni | story | alta | 2 | IO-01 · HAL-04 |
| 64 | [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus\|IO-03]] · Fare una transazione su bus | story | alta | 5 | IO-01 · HAL-05 · SCH-03 |
| 65 | [[backlog_e6_io_dispositivi#IO-04 · Inviare e ricevere sequenze di impulsi\|IO-04]] · Inviare e ricevere sequenze di impulsi | story | media | 3 | IO-01 · HAL-06 · SCH-03 |
| 66 | [[backlog_e6_io_dispositivi#DEV-01 · Costruire il registro dei dispositivi locali\|DEV-01]] · Costruire il registro dei dispositivi locali | story | alta | 3 | PRG-03 · BUS-01 |
| 67 | [[backlog_e6_io_dispositivi#DEV-02 · Mandare comandi ai dispositivi\|DEV-02]] · Mandare comandi ai dispositivi | story | alta | 3 | DEV-01 · VM-05 |
| 68 | [[backlog_e6_io_dispositivi#DEV-03 · Gestire stato e ritentativi dei dispositivi\|DEV-03]] · Gestire stato e ritentativi dei dispositivi | story | media | 2 | DEV-01 · BUS-05 |
| 69 | [[backlog_e6_io_dispositivi#DRV-01 · Far girare il primo driver I2C in bytecode\|DRV-01]] · Far girare il primo driver I2C in bytecode | story | alta | 5 | IO-03 · DEV-02 · VM-00 |

## Dipendenze

```mermaid
flowchart LR
    IO_01["IO-01"]
    IO_02["IO-02"]
    IO_03["IO-03"]
    IO_04["IO-04"]
    DEV_01["DEV-01"]
    DEV_02["DEV-02"]
    DEV_03["DEV-03"]
    DRV_01["DRV-01"]
    VM_05 --> IO_01
    ROW_02 --> IO_01
    IO_01 --> IO_02
    HAL_04 --> IO_02
    IO_01 --> IO_03
    HAL_05 --> IO_03
    SCH_03 --> IO_03
    IO_01 --> IO_04
    HAL_06 --> IO_04
    SCH_03 --> IO_04
    PRG_03 --> DEV_01
    BUS_01 --> DEV_01
    DEV_01 --> DEV_02
    VM_05 --> DEV_02
    DEV_01 --> DEV_03
    BUS_05 --> DEV_03
    IO_03 --> DRV_01
    DEV_02 --> DRV_01
    VM_00 --> DRV_01
    BUS_01["BUS-01"]:::fuori
    BUS_05["BUS-05"]:::fuori
    HAL_04["HAL-04"]:::fuori
    HAL_05["HAL-05"]:::fuori
    HAL_06["HAL-06"]:::fuori
    PRG_03["PRG-03"]:::fuori
    ROW_02["ROW-02"]:::fuori
    SCH_03["SCH-03"]:::fuori
    VM_00["VM-00"]:::fuori
    VM_05["VM-05"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## IO-01 · Controllare risorse e righe prima di ogni accesso

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E6 Accesso I/O e dispositivi | alta | 2 | [[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL\|VM-05]] · [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] | [[backlog_e6_io_dispositivi#IO-02 · Leggere e scrivere pin e tensioni\|IO-02]] · [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus\|IO-03]] · [[backlog_e6_io_dispositivi#IO-04 · Inviare e ricevere sequenze di impulsi\|IO-04]] · [[backlog_e7_misura_generatore#MEAS-01 · Misurare livello e tensione su una riga\|MEAS-01]] |

**Obiettivo.** Ogni accesso a pin, bus o impulsi controlla che le righe siano dichiarate nel pacchetto, nel modo giusto, e che la risorsa sia libera.

**Da leggere prima.** [[interno_11_accesso_io#Ingresso comune]] · [[dati_1_bytecode#Formato del pacchetto]] · [[dati_5_strutture_interne#Tabella delle risorse]] · [[dati_7_codifica_bytecode#Pacchetto]]

**Dove.** `middleware/io_access`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/io_access/include/io_access.h` | `typedef enum { RES_ROW = 1, RES_BUS = 2, RES_SUBSCRIBE = 3, RES_PULSE = 4 } ResourceKind;` · `ErrorCode io_access_init(HalQueue *runtime_queue);` · `ErrorCode io_access_load(const uint8_t *resources, uint16_t count);` (sezione Risorse del pacchetto; la chiama lo scambio di [[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro\|PRG-03]]) · `ErrorCode io_access_check_row(uint8_t pt, uint16_t chapter, RowId row, RowMode needed);` (`IO_NOT_DECLARED` o `IO_ROW_MODE`, confrontando anche lo stato attuale con `row_manager_row_state`) · `ErrorCode io_access_acquire(uint8_t pt, uint16_t chapter, ResourceKind kind, uint8_t a, uint16_t b, uint16_t wake_operation_id);` (`ERR_OK` = presa; `IO_BUSY` = occupata, il protothread è in coda e verrà svegliato con `wake_operation_id`) · `ErrorCode io_access_release(uint8_t pt, ResourceKind kind, uint8_t a, uint16_t b);` |
| `middleware/io_access/io_access.c` | `ResourceTable` di [[dati_5_strutture_interne#Tabella delle risorse]]: per ogni risorsa dichiarata `holder` (0xFF = libera) e anello di 8 `{ pt; operation_id }` in attesa. `release`: se c'è qualcuno in attesa, lo fa `holder` e mette nella coda di `runtime` una `HalCompletion` con il suo `operation_id` e `ERR_OK` (così lo scheduler lo risveglia, [[backlog_e3_interprete_scheduler#SCH-03 · Aspettare un'operazione con timeout\|SCH-03]]) |
| `app/interpreter/services.c` | **riprova della `SYSCALL`**: se un servizio riceve `IO_BUSY`, rimette `pc` all'inizio della `SYSCALL` (gli argomenti restano sulla pila) e mette il protothread in attesa dell'operazione: al risveglio la `SYSCALL` si esegue di nuovo e questa volta trova la risorsa |
| [[catalogo_errori]] | `IO_BUSY` (`0x0506`, interno: non arriva mai al programma) già aggiunto |
| `middleware/io_access/CMakeLists.txt` | `REQUIRES common generated row_manager pin analog bus pulse platform_services diagnostics` |
| `test/io_access/test_io_access.c` | test di accettazione con una sezione Risorse costruita a mano |

**Strutture.**
- `ResourceTable`: [[dati_5_strutture_interne#Tabella delle risorse]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| controllo comune | protothread, risorsa, righe | ok, in attesa, errore | `IO_NOT_DECLARED`, `IO_ROW_MODE` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Servizio pin, bus, impulsi"]) --> B{"Righe dichiarate?"}
    B -- no --> E(["IO_NOT_DECLARED"])
    B -- sì --> C{"Righe nel modo giusto?"}
    C -- no --> E2(["IO_ROW_MODE"])
    C -- sì --> D{"Risorsa libera?"}
    D -- no --> W["In attesa"] --> D
    D -- sì --> OK(["Procedi"])
```

**Passi suggeriti.**
1. `io_access_load` dalla sezione Risorse.
2. `io_access_check_row`.
3. `acquire` / `release` con la coda d'attesa e l'avviso nella coda di `runtime`.
4. Riprova della `SYSCALL` nell'interprete.

**Valori.** —

**Non fare.** Le famiglie ([[backlog_e6_io_dispositivi#IO-02 · Leggere e scrivere pin e tensioni|IO-02]], [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus|IO-03]], [[backlog_e6_io_dispositivi#IO-04 · Inviare e ricevere sequenze di impulsi|IO-04]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| riga 5 non dichiarata | lettura pin | `IO_NOT_DECLARED` |
| bus occupato da A | B chiede | B in attesa, poi procede |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## IO-02 · Leggere e scrivere pin e tensioni

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E6 Accesso I/O e dispositivi | alta | 2 | [[backlog_e6_io_dispositivi#IO-01 · Controllare risorse e righe prima di ogni accesso\|IO-01]] · [[backlog_e1_hal_bsp#HAL-04 · Realizzare pin e analogico\|HAL-04]] | — |

**Obiettivo.** Un programma scrive un livello, legge un livello o una tensione su una riga dichiarata.

**Da leggere prima.** [[interno_11_accesso_io#Ingresso comune]] · [[dati_8_servizi#Tabella]] (`0x0100–0x0102`)

**Dove.** `middleware/io_access`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/io_access/include/io_access.h` | `ErrorCode io_access_pin_write(uint8_t pt, uint16_t chapter, RowId row, uint8_t level);` · `ErrorCode io_access_pin_read(uint8_t pt, uint16_t chapter, RowId row, uint8_t *level);` · `ErrorCode io_access_pin_voltage(uint8_t pt, uint16_t chapter, RowId row, float *volts);` |
| `middleware/io_access/io_access.c` | ognuna: `io_access_check_row` (OUTPUT per scrivere; INPUT o OUTPUT per leggere; INPUT per la tensione), poi `hal_pin_write` / `hal_pin_read` / `hal_analog_read` (mV → V) |
| `app/interpreter/svc_io.c` + righe nello `switch` | servizi `0x0100`–`0x0102`; `IO_NOT_DECLARED` e `IO_ROW_MODE` sono trap (D88) |
| `test/io_access/test_io_access.c` | test di accettazione con `sim_set_row_mv` |
| `app/interpreter/CMakeLists.txt` | `REQUIRES` aggiunge `io_access` |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `pin_write` · `pin_read` · `pin_voltage` | riga, livello | valore | `IO_NOT_DECLARED`, `IO_ROW_MODE` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Servizio Pin"]) --> B["Controllo comune"] --> C["HAL pin o analog"] --> D(["Risultato sulla pila"])
```

**Passi suggeriti.**
1. Le tre funzioni.
2. Servizi in `svc_io.c`.
3. Test al PC; poi al banco un LED e un potenziometro con un pacchetto di prova.

**Valori.** —

**Non fare.** Misure del Misuratore ([[backlog_e7_misura_generatore#MEAS-01 · Misurare livello e tensione su una riga|MEAS-01]], con risorsa e pubblicazione).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| riga in ingresso a 2 V | `pin_voltage` | 2 V ± 30 mV |
| riga in VCC | `pin_write` | `IO_ROW_MODE` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## IO-03 · Fare una transazione su bus

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E6 Accesso I/O e dispositivi | alta | 5 | [[backlog_e6_io_dispositivi#IO-01 · Controllare risorse e righe prima di ogni accesso\|IO-01]] · [[backlog_e1_hal_bsp#HAL-05 · Realizzare il bus I2C, SPI e UART senza bloccare\|HAL-05]] · [[backlog_e3_interprete_scheduler#SCH-03 · Aspettare un'operazione con timeout\|SCH-03]] | [[backlog_e6_io_dispositivi#DRV-01 · Far girare il primo driver I2C in bytecode\|DRV-01]] |

**Obiettivo.** Un driver manda e riceve byte su un bus (I2C, SPI, UART) senza bloccare gli altri protothread.

**Da leggere prima.** [[interno_11_accesso_io#Transazione su bus]] · [[scheduler_3_attese#Attesa di un'operazione]] · [[mappa_hardware_backbone#Bus e indirizzi]] · [[dati_8_servizi#Tabella]]

**Dove.** `middleware/io_access`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/io_access/include/io_access.h` | `ErrorCode io_access_bus_transfer(uint8_t pt, uint16_t chapter, BusId bus, uint16_t address, const uint8_t *tx, uint16_t tx_len, uint8_t *rx, uint16_t rx_len, uint16_t operation_id);` (parte e ritorna; la fine arriva allo scheduler con `operation_id`) |
| `middleware/io_access/io_access.c` | controlla la risorsa `RES_BUS` (bus + indirizzo dichiarati), `io_access_acquire` del bus (un bus = una risorsa, qualunque indirizzo), poi `hal_bus_transfer` con `done` = (coda `runtime`, `operation_id`). Al ritorno dell'esito (`io_access_on_done(pt)`, chiamata dal servizio quando il protothread si risveglia) → `io_access_release`. `HAL_NO_ACK` → `IO_NO_ACK`, `HAL_TIMEOUT` o timeout dello scheduler → `IO_TIMEOUT` |
| `app/interpreter/svc_io.c` | servizio `0x0200`: prende i 7 argomenti, chiede un `operation_id`, chiama `io_access_bus_transfer`, attesa `OPERATION` con il timeout del programma (predefinito 100 ms, D15). Al risveglio: `status` sulla pila, rilascio del bus. Il buffer `rx` è un buffer del programma: i byte ci arrivano direttamente |
| `test/io_access/test_io_access.c` | chip simulato a 0x48; "chip lento" = nessun `sim_advance_us` fino al timeout; due protothread sullo stesso bus |

**Strutture.**
- Risorse dichiarate nel pacchetto: [[dati_1_bytecode#Formato del pacchetto]]
- Motivo dell'attesa ed esito: [[dati_5_strutture_interne#Contesto del protothread]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `bus_transfer` | bus, indirizzo, byte da mandare, quanti ricevere, timeout | byte ricevuti | `IO_NOT_DECLARED`, `IO_TIMEOUT`, `IO_NO_ACK` |

**Algoritmo**

```mermaid
flowchart TB
    A(["bus_transfer"]) --> B{"Bus dichiarato?"}
    B -- no --> E(["IO_NOT_DECLARED"])
    B -- sì --> C{"Bus libero?"}
    C -- no --> Q["In coda sul bus"]
    C -- sì --> D["Riserva il bus, avvia con la HAL"]
    D --> W["Protothread in attesa: operazione + timeout"]
    W --> R{"Fine o timeout"}
    R --> L["Esito nel contesto, libera il bus, passa al prossimo in coda"]
    L --> S(["Risveglia il protothread"])
```

**Passi suggeriti.**
1. Controllo della risorsa e prenotazione del bus.
2. Servizio `0x0200` con un solo protothread.
3. Timeout e rilascio in tutti i casi (successo, errore, timeout).
4. Due protothread sullo stesso bus (riprova della `SYSCALL` di [[backlog_e6_io_dispositivi#IO-01 · Controllare risorse e righe prima di ogni accesso|IO-01]]).
5. Banco: sensore reale su Qwiic, 100 letture con un pacchetto di prova.

**Valori.** D15 (timeout 100 ms) · D39 (I2C 400 kHz, SPI 1 MHz, UART 115200).

**Non fare.** Registri o formati del chip (li sa il driver), ripetizioni automatiche, attese bloccanti.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| bus non dichiarato | transazione | trap `IO_NOT_DECLARED` |
| chip simulato che risponde | transazione | byte giusti, protothread risvegliato |
| chip simulato lento | transazione | `IO_TIMEOUT`, bus liberato |
| due protothread sullo stesso bus | transazioni insieme | una alla volta, nessuna persa |
| sensore reale su Qwiic | 100 letture | tutte con valore plausibile |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## IO-04 · Inviare e ricevere sequenze di impulsi

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E6 Accesso I/O e dispositivi | media | 3 | [[backlog_e6_io_dispositivi#IO-01 · Controllare risorse e righe prima di ogni accesso\|IO-01]] · [[backlog_e1_hal_bsp#HAL-06 · Realizzare l'invio e la ricezione di impulsi\|HAL-06]] · [[backlog_e3_interprete_scheduler#SCH-03 · Aspettare un'operazione con timeout\|SCH-03]] | — |

**Obiettivo.** Un driver manda o riceve una lista di livello + durata su una riga, per i protocolli a impulsi, senza bloccare.

**Da leggere prima.** [[interno_11_accesso_io#Sequenza di impulsi]] · [[dati_8_servizi#Tabella]] · [[dati_8_servizi#Elementi degli impulsi]]

**Dove.** `middleware/io_access`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/io_access/include/io_access.h` | `ErrorCode io_access_pulse_send(uint8_t pt, uint16_t chapter, RowId row, const uint32_t *items, uint16_t count, uint16_t operation_id);` · `ErrorCode io_access_pulse_receive(uint8_t pt, uint16_t chapter, RowId row, uint32_t *buffer, uint16_t max, uint32_t idle_us, uint32_t timeout_us, uint16_t operation_id);` |
| `middleware/io_access/io_access.c` | `count` o `max` > 256 → `IO_SEQUENCE_TOO_LONG`; risorsa `RES_PULSE` sulla riga; `hal_pulse_send` / `hal_pulse_receive` con `done` = (coda `runtime`, `operation_id`); rilascio al risveglio come [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus\|IO-03]] |
| `app/interpreter/svc_io.c` | servizi `0x0300`–`0x0301`; timeout predefinito 1 s (D15); `pulse_receive` mette sulla pila `quanti` (= `HalCompletion.length`) e `status` |
| `test/io_access/test_io_access.c` | sequenza troppo lunga; ricezione simulata |

**Strutture.**
- `PulseSequence`: [[dati_5_strutture_interne#Sequenza di impulsi]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `pulse_send` · `pulse_receive` | riga, sequenza | sequenza | `IO_SEQUENCE_TOO_LONG`, `IO_TIMEOUT` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Lista"]) --> B{"Lunghezza nel limite?"}
    B -- no --> E(["IO_SEQUENCE_TOO_LONG"])
    B -- sì --> C["Riserva la periferica"] --> D["HAL"] --> F["Attesa"] --> G["Fine"] --> H(["Risveglia con il risultato"])
```

**Passi suggeriti.**
1. Le due funzioni con i controlli.
2. Servizi in `svc_io.c`.
3. Test al PC; banco con un DS18B20 e un pacchetto di prova che fa reset + lettura della ROM.

**Valori.** D15 (timeout impulsi 1 s).

**Non fare.** Protocollo del sensore.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| lista troppo lunga | invio | `IO_SEQUENCE_TOO_LONG` |
| sensore a un filo | lettura | dati validi |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## DEV-01 · Costruire il registro dei dispositivi locali

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E6 Accesso I/O e dispositivi | alta | 3 | [[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro\|PRG-03]] · [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore\|BUS-01]] | [[backlog_e6_io_dispositivi#DEV-02 · Mandare comandi ai dispositivi\|DEV-02]] · [[backlog_e6_io_dispositivi#DEV-03 · Gestire stato e ritentativi dei dispositivi\|DEV-03]] · [[backlog_e10_piu_schede#TOP-02 · Applicare e salvare la topologia\|TOP-02]] |

**Obiettivo.** Quando arriva un pacchetto o una topologia, il registro crea una voce per ogni dispositivo locale e avvia il protothread del suo driver.

**Da leggere prima.** [[interno_8_registro_dispositivi#Costruzione del registro]] · [[registro_1_modello#Voce del registro]] · [[registro_1_modello#Regole]] · [[dati_6_classi_dispositivo#Il firmware non conosce le classi]] · [[dati_8_servizi#Tabella]] (`binding` 0x0903)

**Dove.** `middleware/device_registry`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/device_registry/include/device_registry.h` | `DeviceEntry` e `Command` come in [[dati_5_strutture_interne#Voce del registro dispositivi]] · `typedef struct { uint16_t device_id; uint16_t class_id; uint64_t board; uint16_t driver_chapter; uint8_t bus; uint16_t address; uint8_t rows[3]; uint16_t first_topic_network; uint8_t topic_count; } DeviceDescription;` (una riga della topologia, già tradotta da `sbb_DeviceEntryMsg`) · `ErrorCode device_registry_init(void);` · `ErrorCode device_registry_build(const DeviceDescription *devices, uint8_t count, uint64_t this_board);` · `ErrorCode device_registry_set_instance(uint16_t device_id, uint8_t pt);` · `ErrorCode device_registry_locate(uint16_t device_id, uint64_t *board, uint8_t *instance);` · `ErrorCode device_registry_status(uint16_t device_id, DeviceState *state);` · `ErrorCode device_registry_binding(uint8_t pt, uint8_t field, uint32_t *value);` |
| `middleware/device_registry/device_registry.c` | `DeviceEntry devices[32]`. `build`: svuota; per ogni dispositivo con `board` = questa scheda (o 0) → voce locale, stato `INIT`, `instance` da riempire; gli altri → voce remota (`instance` = 0xFF). `binding(pt, field)`: cerca la voce con `instance` = pt |
| `app/interpreter/svc_dev.c` + riga nello `switch` | servizio `binding` (`0x0903`): solo da un capitolo driver |
| `app/program_manager/swap.c` | dopo `device_registry_build`: per ogni voce locale `interpreter_add_instance(driver_chapter, device_id, &pt)` e `device_registry_set_instance(device_id, pt)`. Lo fa `program_manager` perché `device_registry` è nel middleware e non può chiamare `interpreter` (app) |
| `test/device_registry/test_device_registry.c` | topologia di prova come array di `DeviceDescription` |
| `app/interpreter/CMakeLists.txt` | `REQUIRES` aggiunge `device_registry` |
| `middleware/device_registry/CMakeLists.txt` | `REQUIRES common generated internal_bus platform_services diagnostics` |

**Strutture.**
- `DeviceEntry`: [[dati_5_strutture_interne#Voce del registro dispositivi]]
- `DeviceState`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `device_registry_build` | dispositivi della topologia, id di questa scheda | voci | `DEV_UNKNOWN` |
| `device_registry_set_instance` | device_id, protothread | — | `DEV_UNKNOWN` |
| `device_registry_locate` · `device_registry_status` | device_id | scheda e istanza · stato | `DEV_UNKNOWN` |
| `device_registry_binding` | protothread, campo | valore | `DEV_UNKNOWN` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Pacchetto o topologia"]) --> B["Svuota il registro"] --> C["Per ogni dispositivo"] --> D{"Su questa scheda?"}
    D -- sì --> E["Voce locale + avvia il driver"]
    D -- no --> G["Voce remota (DEV-04)"]
    E & G --> I(["Registro pronto"])
```

**Passi suggeriti.**
1. Voci e `device_registry_build`.
2. `set_instance` e il pezzo in `program_manager` che crea le istanze dei driver.
3. `locate`, `status`, `binding` e il servizio `0x0903`.
4. Test con una topologia di prova.

**Valori.** D62 (il firmware non conosce le classi: solo numeri, tipi, unità).

**Non fare.** Dispositivi remoti ([[backlog_e10_piu_schede#DEV-04 · Usare dispositivi su altre schede|DEV-04]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| topologia con 2 sensori locali | `build` | 2 voci, 2 driver avviati |
| id logico sconosciuto | `locate` | `DEV_UNKNOWN` |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## DEV-02 · Mandare comandi ai dispositivi

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E6 Accesso I/O e dispositivi | alta | 3 | [[backlog_e6_io_dispositivi#DEV-01 · Costruire il registro dei dispositivi locali\|DEV-01]] · [[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL\|VM-05]] | [[backlog_e6_io_dispositivi#DRV-01 · Far girare il primo driver I2C in bytecode\|DRV-01]] · [[backlog_e10_piu_schede#DEV-04 · Usare dispositivi su altre schede\|DEV-04]] |

**Obiettivo.** Un programma manda un comando a un dispositivo con il servizio `SYSCALL`; il driver lo riceve dalla sua coda e risponde.

**Da leggere prima.** [[registro_3_richieste#Comando]] · [[registro_3_richieste#Errori]] · [[dati_6_classi_dispositivo#Come si usa]] · [[dati_8_servizi#Tabella]] (`0x0900–0x0902`)

**Dove.** `middleware/device_registry`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/device_registry/include/device_registry.h` | `ErrorCode device_registry_command(uint16_t device_id, uint16_t command, int32_t argument, uint16_t token);` · `ErrorCode device_registry_next_command(uint8_t pt, Command *command);` (coda vuota → `DEV_NO_COMMAND`) · `ErrorCode device_registry_reply(uint16_t token, int32_t result, ErrorCode status);` · `ErrorCode device_registry_allowed(uint16_t chapter, uint16_t command);` |
| `middleware/device_registry/device_registry.c` | coda di 4 `Command` per voce; comando non nella sezione Comandi del pacchetto per quel capitolo → `DEV_COMMAND_REJECTED`; coda piena → `DEV_COMMAND_REJECTED`. `token` = protothread che aspetta + 1 (0 riservato). `reply` mette nella coda di `runtime` una `HalCompletion` con l'`operation_id` di chi aspetta e il risultato salvato nella voce |
| `app/interpreter/svc_dev.c` | servizi `0x0900` (`device_command`: attesa `OPERATION`), `0x0901` (`next_command`: se la coda è vuota il driver aspetta con timeout, risvegliato da `device_registry_command` con un avviso), `0x0902` |
| [[catalogo_errori]] | `DEV_NO_COMMAND` (`0x0605`, interno) già aggiunto |
| `test/device_registry/test_device_registry.c` | test di accettazione con un driver di prova in `.sbs` |

**Strutture.**
- `Command`: [[dati_5_strutture_interne#Coda dei comandi del driver]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `command` | id logico, numero comando, argomenti | esito | `DEV_COMMAND_REJECTED`, `DEV_UNREACHABLE` |

**Algoritmo**

```mermaid
flowchart LR
    A(["SYSCALL comando"]) --> B["Registro: dove sta?"] --> C["Coda del driver"] --> D["Driver legge con attesa"] --> E["Esito"] --> F(["Risveglia il chiamante"])
```

**Passi suggeriti.**
1. Coda dei comandi e controllo con la sezione Comandi.
2. `device_command` con attesa del chiamante.
3. `next_command` e `command_reply` nel driver.
4. Test.

**Valori.** D37 · D38.

**Non fare.** Comandi remoti ([[backlog_e10_piu_schede#DEV-04 · Usare dispositivi su altre schede|DEV-04]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| LED con comando `on` | `command` | driver esegue, esito ok |
| comando non nel descrittore | `command` | `DEV_COMMAND_REJECTED` |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## DEV-03 · Gestire stato e ritentativi dei dispositivi

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E6 Accesso I/O e dispositivi | media | 2 | [[backlog_e6_io_dispositivi#DEV-01 · Costruire il registro dei dispositivi locali\|DEV-01]] · [[backlog_e2_bus_interno#BUS-05 · Calcolare la qualità dei valori\|BUS-05]] | — |

**Obiettivo.** Un dispositivo che sbaglia viene riprovato 3 volte, poi va in errore; quando torna un valore buono torna pronto.

**Da leggere prima.** [[interno_8_registro_dispositivi#Stato e ritentativi]] · [[registro_1_modello#Stati del dispositivo]] · [[registro_4_esempi]]

**Dove.** `middleware/device_registry`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/device_registry/device_registry.c` | `device_registry_report_error(pt, code)`: `retries++`; < 3 → comando `0xFFFF` nella coda del driver; = 3 → stato `ERROR`, `last_error`. Un `publish` buono di un topic del dispositivo (iscritto `SYSTEM_ACTION` ai suoi topic) → `retries` = 0, stato `READY`. A ogni cambio → evento `0x0009` |
| `app/interpreter/svc_dev.c` | servizio `report_error` (`0x0904`) |
| `test/device_registry/test_device_registry.c` | test di accettazione |

**Strutture.**
- `DeviceState`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| stato del dispositivo | errore del driver, valore vecchio | stato + evento | `DEV_DRIVER_ERROR` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Errore o valore vecchio"]) --> B["Tentativi +1"] --> C{"Oltre 3?"}
    C -- no --> D["Chiedi al driver di riprovare"]
    C -- sì --> G["Errore"] --> H(["Evento"])
    I(["Valore buono"]) --> J["Tentativi = 0, pronto"]
```

**Passi suggeriti.**
1. Contatore e comando di reinit.
2. Ritorno a pronto con il valore buono.
3. Evento `device_state`; banco con un sensore staccato e riattaccato.

**Valori.** D35 (3 tentativi).

**Non fare.** Scheda sparita ([[backlog_e10_piu_schede#CAN-03 · Ricevere i segnali da altre schede|CAN-03]], [[backlog_e10_piu_schede#TOP-01 · Tenere l'elenco delle schede|TOP-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| sensore scollegato a caldo | 4 errori | stato errore, evento |
| sensore ricollegato | valore buono | pronto |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## DRV-01 · Far girare il primo driver I2C in bytecode

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E6 Accesso I/O e dispositivi | alta | 5 | [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus\|IO-03]] · [[backlog_e6_io_dispositivi#DEV-02 · Mandare comandi ai dispositivi\|DEV-02]] · [[backlog_e3_interprete_scheduler#VM-00 · Scrivere l'assembler dei pacchetti di prova\|VM-00]] | [[backlog_e10_piu_schede#CAN-05 · Provare l'esempio temperatura su A, LED su B\|CAN-05]] |

**Obiettivo.** Un driver scritto in bytecode legge un sensore di temperatura su Qwiic e pubblica il valore; Flow lo vede. È la milestone di E6.

**Da leggere prima.** [[dati_6_classi_dispositivo#Classe e driver]] · [[esempio_temperatura_led]] · [[schede_componenti#Driver (bytecode)]] · [[sequenze_4_dispositivi]]

**Dove.** `test/programs/`, `tools/flow_cli.py` · nessun codice nuovo nei moduli

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `test/programs/tmp102_driver.sbs` | capitolo driver: legge `binding` (bus, indirizzo), ciclo: `bus_transfer` tx `{0x00}` rx 2 byte, valore = `((b0 << 8) | b1) >> 4` con segno su 12 bit, × 0,0625, `publish` sul suo primo topic, `wait_ms interval`; errore → `report_error` |
| `test/programs/tmp102_app.sbs` | capitolo protothread che legge il topic con `wait_topic` |
| `test/programs/tmp102_topology.c` | la topologia di prova (un `DeviceDescription`) caricata nei test e nel preset `demo` |
| `tools/flow_cli.py` | piccolo client Python (pyserial + i file generati da `flow.proto` con `protoc --python_out`): `load <file.sbp>`, `start`, `subscribe <topic>`, stampa i `Values`. Serve finché Flow non parla con il nuovo firmware |
| `test/system/test_tmp102.c` | al PC con il chip simulato a 0x48 |

**Strutture.**
- Descrittore del driver: [[dati_1_bytecode#Formato del pacchetto]]
- Classe `Temperature`: [[dati_6_classi_dispositivo#Sensori]]

**Funzioni**

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| driver di prova | — | segnale `temperature` ogni `interval_ms` | codici driver 0x80–0xFF |

**Algoritmo**

```mermaid
flowchart LR
    A(["Driver: init"]) --> B["Configura il chip"] --> C["Ciclo: bus_transfer"] --> D["Converti in °C"] --> E["publish temperature"] --> F["attendi interval_ms"] --> C
```

**Passi suggeriti.**
1. Driver e programma in `.sbs`.
2. Test al PC con il chip simulato.
3. `tools/flow_cli.py`.
4. Banco: TMP102 su Qwiic, caricamento con `flow_cli.py`, iscrizione e lettura.

**Valori.** D64 (°C).

**Non fare.** Driver nel firmware (vietato, D62).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| sensore su Qwiic | pacchetto caricato | temperatura plausibile visibile al PC ogni intervallo |
| sensore staccato | — | stato errore dopo 3 tentativi |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].


### 15 dicembre: ASan funzionante e correzione degli impulsi non allineati

Riprodotto su un programma minimo un blocco del vecchio runtime ASan prima del
main; lo stack effettivo mostra la ricorsione dell'allocatore nell'inizializzazione.
Il compilatore CLT21 già installato, con il suo SDK26,5 esplicito, esegue il
controllo sano e segnala correttamente un overflow introdotto apposta. Nessuna
installazione o modifica agli strumenti predefiniti. Ricetta e fonte upstream
in tools/SANITIZERS.md della repo.

Il nuovo controllo ha trovato un difetto reale nel percorso impulsi: buffer VM
non allineati erano passati come puntatori a parole. Ora il confine accetta byte;
la HAL continua a usare lo stesso staging allineato e le stesse capacità. Prove
di invio/ricezione a offset1/2/3 verificano guardie, snapshot e scrittura soltanto
al completamento. Il programma VM concorrente originario rimane invariato.

Corretti anche i test: spazio per CRC nella ricomposizione CAN602byte, salute
reinizializzata dopo riavvio parziale, confine quota senza doppioni, impostazioni
ADC nel misuratore, vere prove temporali del peer remoto. I test Client mantengono
sequenza e snapshot applicativi e ammettono soltanto i normali ping al gateway
durante il codec C più lento con ASan. Nessun controllo di firmware disabilitato.

Suite ASan/UBSan completa126/126 passata in553,60s; regressione ordinaria5/5
(5,33s). Tre compilazioni ESP32 riuscite:15e770/65650/15d360. PulseJob32byte,
16canali512byte prima/dopo, altre dimensioni di controllo invariate. Nessun
buffer, capacità, formato, limite temporale o riserva ridotti.

Aggiunta prova nativa della scomparsa INA226 con riga alimentata e VPORT acceso:
richiede PWR_READING_FAILED, inibizione e taglio VPORT, quindi reset senza
attendere prima la pulizia Runtime. I vecchi episodi intermittenti senza traccia
non sono automaticamente spiegati da una nuova prova riuscita. Restano le
verifiche fisiche finali di memoria/CPU/RF/ADC2/stack/cache/IRQ/ACK/rollback.
Contatore102/106 invariato; nessun flash, eFuse, commit o push.

Verifica finale:26/26 gruppi concorrenti ordinari (97,66s) e26/26 con ASan/UBSan
(98,77s), compresa la nuova perdita I2C. Tutti i join osservati sono completati.
Questi sono i casi concorrenti registrati, non una certificazione di ogni race
o una spiegazione retrospettiva di tutti gli episodi storici. Restano i gate
fisici finali; nessun controllo è stato disabilitato.
