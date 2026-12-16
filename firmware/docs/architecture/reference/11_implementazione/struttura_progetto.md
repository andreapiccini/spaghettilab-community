---
tipo: architettura
livello: 11
area: []
aggiornato: 2026-12-12
tags: [architettura, firmware, implementazione, struttura]
---

# 11.5 · Implementazione · Struttura del progetto

[[00_indice|Indice]] · [[moc_implementazione|Cap. 11 · Implementazione]] · Indietro: [[catalogo_errori]] · Avanti: [[scelte_implementazione]]

Un modulo per blocco di [[blocchi_software]]. I nomi non dipendono dal fornitore né dal linguaggio. Nomi di file, moduli, funzioni e tipi sono in **inglese**; il testo del manuale resta in italiano (corrispondenze in [[glossario#Nomi nel codice]]).

```mermaid
flowchart TB
    DEF["definitions/<br/><small>classi, messaggi, errori, servizi</small>"]
    APP["app/"]
    MW["middleware/"]
    HAL["hal/<br/><small>solo interfacce</small>"]
    PLAT["platform/&lt;micro&gt;/"]
    SIM["platform/sim/<br/><small>PC e gemello</small>"]
    BSP["bsp/&lt;board&gt;/"]
    APP --> MW --> HAL
    PLAT -. realizza .-> HAL
    SIM -. realizza .-> HAL
    PLAT --> BSP
    SIM --> BSP
    DEF -. generate .-> APP & MW
```

## Cartelle

| Cartella | Strato | Moduli |
|----------|--------|--------|
| `definitions/` | condiviso con Flow | messaggi Flow e CAN, codici errore, id dei servizi `SYSCALL`; il catalogo delle classi vive in Flow e non serve al firmware |
| `app/` | Application | `entry` (avvio), `program_manager`, `interpreter`, `scheduler`, `debug_control`, `mode_manager` |
| `middleware/` | Middleware | `row_manager`, `led_manager`, `safety_supervisor`, `power`, `meter`, `generator`, `io_access`, `device_registry`, `internal_bus`, `flow_channel`, `message_codec`, `can_bridge`, `topology_discovery`, `settings`, `firmware_update`, `health_supervisor`, `diagnostics`, `row_adc` (guadagno ADC di fabbrica condiviso) |
| `hal/` | HAL | un'interfaccia per famiglia: `pin`, `analog`, `bus`, `pulse`, `pwm_capture`, `rows`, `led_strip`, `comm`, `radio` (Wi-Fi/BLE), `storage`, `platform_services`, `system` |
| `platform/<micro>/` | Platform | realizzazione della HAL per un micro, usa il suo SDK |
| `platform/sim/` | Platform | realizzazione della HAL al PC: hardware simulato per test e gemello digitale |
| `bsp/<board>/` | BSP | tabelle della scheda: righe, pin, indirizzi, limiti ([[mappa_hardware_backbone]]) |
| `lib/` | sotto `middleware`, senza SDK | `common` (tipo `ErrorCode`, poi i tipi comuni) e librerie portabili: nanopb, libcanard, o1heap, CRC-32, SHA-256, COBS |
| `tools/` | — | generatore delle definizioni, assembler dei pacchetti di prova (Python) |
| `test/` | — | test per modulo e test di sistema |

## Regole di dipendenza

| # | Regola |
|---|--------|
| 1 | `app` usa solo le interfacce pubbliche di `middleware`; unica eccezione `app/entry`, che usa la HAL solo per creare code, timer e contesti all'avvio (CTX-01) |
| 2 | `middleware` usa solo `hal` e le interfacce di altri moduli `middleware` |
| 3 | Nessun modulo sopra `hal` include file dell'SDK o di `platform` / `bsp` |
| 4 | `platform` può usare l'SDK e `bsp`; mai `middleware` o `app` |
| 5 | `bsp` contiene solo dati, nessuna logica |
| 6 | Ogni modulo espone solo le funzioni di [[interfacce_blocchi]]; il resto è privato |
| 7 | Niente dipendenze circolari tra moduli; gli eventi passano dal `internal_bus` |
| 8 | Le tabelle di `definitions/` si generano, non si scrivono a mano |
| 9 | La scelta di `platform` e `bsp` si fa nella configurazione di build, non nel codice |

## Un modulo

Ogni modulo è **una cartella con il nome del modulo**, sempre con gli stessi file. `<g>` è il gruppo (`app`, `middleware`, `lib`), `<m>` il nome del modulo.

| File | Contenuto all'inizio (FND-01) | Contenuto dopo |
|------|-------------------------------|----------------|
| `<g>/<m>/CMakeLists.txt` | due righe: include di `cmake/sbb_module.cmake` e chiamata `sbb_module(REQUIRES common)` | si aggiungono in `REQUIRES` i moduli che usa |
| `<g>/<m>/include/<m>.h` | guardia `#pragma once`, include di `error_code.h`, una sola dichiarazione: `ErrorCode <m>_init(void);` | le funzioni pubbliche del modulo ([[interfacce_blocchi]]) |
| `<g>/<m>/<m>.c` | `<m>_init` che restituisce `ERR_OK` | l'implementazione; tutto ciò che non è nell'header è `static` |
| `test/<m>/test_<m>.c` | un test Unity che chiama `<m>_init` e controlla `ERR_OK` | i test del ticket, uno per riga di accettazione |

Una famiglia della HAL è uguale ma **senza `.c`** e con l'header `hal/<f>/include/hal_<f>.h` (le funzioni le realizzano `platform/sim` e `platform/<micro>`).

### Come si scrive una funzione pubblica

| Regola | Esempio |
|--------|---------|
| Nome `<modulo>_<funzione>` | `internal_bus_publish` |
| Restituisce sempre `ErrorCode` (`ERR_OK` = 0) | |
| Gli ingressi vengono prima, nell'ordine della colonna "Ingressi" del ticket | `(uint16_t network, OwnerId owner, const uint8_t *value, uint8_t len)` |
| Le uscite sono puntatori in fondo, nell'ordine della colonna "Uscite" | `internal_bus_read(uint16_t network, uint8_t *value, uint64_t *timestamp_us, Quality *quality)` |
| Tipi: quelli di [[dati_5_strutture_interne]]; numeri di rete `uint16_t`, righe `RowId` | |

### Dove stanno i tipi

| Tipo | File |
|------|------|
| `ErrorCode`, `ERR_OK` | `lib/common/include/error_code.h` |
| tipi comuni della HAL (`RowId`, `SignalId`, `PinRef`, `BusId`, `PartitionId`, `HalQueue`, `Completion`, `HalCompletion`) | `lib/common/include/hal_types.h` (HAL-01) |
| tipi di una sola famiglia HAL (`GateState`, `Edge`, `UsbEvent`, `CanFrame`, `IrqEvent`, …) | header della famiglia, `hal/<f>/include/hal_<f>.h` |
| enum comuni di [[dati_5_strutture_interne#Enum comuni]] (`TopicKind`, `Quality`, `RowMode`, `OwnerId`, …) | `lib/common/include/sbb_types.h` (BUS-01) |
| codici errore, id dei servizi, topic e chiavi di sistema, costanti D# | `lib/generated/include/` (generati, FND-02) |
| una struttura usata da un solo modulo (`Topic`, `ProtothreadContext`, …) | dentro il `.c` del modulo, `static`; se il modulo ha più `.c`, in `<g>/<m>/<m>_private.h` (fuori da `include/`) |
| una struttura che altri moduli leggono (`Event`, `RowStatus`, …) | header pubblico del modulo che la possiede |

### Un modulo dentro un contesto

Un modulo che lavora a ogni giro del suo contesto ha `ErrorCode <m>_round(void);` nel suo header, e `app/entry/contexts.c` la chiama nel giro giusto ([[contesti_esecuzione#I contesti]], CTX-01). Un modulo che usa la coda del suo contesto la riceve in `<m>_init(HalQueue *queue)`.

### Chi usa chi

Il `REQUIRES` finale di ogni modulo (ricavato dai ticket, controllato: **nessuna dipendenza circolare**). Tre scelte lo rendono possibile: `diagnostics` è una foglia (tutti scrivono nel log, lui non usa nessun modulo); i blocchi di `app` registrano i loro gestori in `flow_channel` (`flow_channel_register`) invece di essere chiamati; dove un modulo più in basso deve avvisarne uno più in alto si usa un gancio (`internal_bus_set_wake_hook`, `interpreter_set_debug_hook`, `flow_channel_set_tunnel`, `flow_channel_on_link`) o un evento sul bus interno.

| Modulo | Moduli che usa | Famiglie HAL | `lib` |
|--------|----------------|--------------|-------|
| `program_manager` | `device_registry`, `diagnostics`, `flow_channel`, `internal_bus`, `interpreter`, `io_access`, `row_manager`, `scheduler` | storage | checksum, common, generated |
| `interpreter` | `device_registry`, `diagnostics`, `generator`, `internal_bus`, `io_access`, `meter`, `row_manager`, `safety_supervisor` | platform_services | common, generated |
| `scheduler` | `diagnostics`, `internal_bus`, `interpreter`, `row_manager` | platform_services | common |
| `debug_control` | `diagnostics`, `flow_channel`, `internal_bus`, `interpreter`, `meter`, `scheduler` | — | common, generated |
| `mode_manager` | `diagnostics`, `firmware_update`, `flow_channel`, `internal_bus`, `led_manager`, `program_manager` | storage | common, generated |
| `flow_channel` | `diagnostics`, `internal_bus`, `message_codec` | comm, platform_services, system | common, generated |
| `message_codec` | — | — | checksum, common, generated, nanopb |
| `internal_bus` | `diagnostics` | platform_services, system | common, generated |
| `diagnostics` | — | platform_services | common, generated |
| `row_manager` | `diagnostics`, `internal_bus`, `safety_supervisor`, `settings` | analog, pin, platform_services, rows | common, generated |
| `safety_supervisor` | `diagnostics`, `internal_bus`, `power`, `settings` | storage, system | common, generated |
| `power` | `can_bridge`, `diagnostics`, `internal_bus`, `settings` | bus, platform_services, storage | common, generated |
| `led_manager` | `row_manager`, `settings` | led_strip, platform_services, storage | common, generated |
| `io_access` | `diagnostics`, `row_manager` | analog, bus, pin, platform_services, pulse | common, generated |
| `device_registry` | `can_bridge`, `diagnostics`, `internal_bus` | platform_services | common, generated |
| `meter` | `flow_channel`, `internal_bus`, `row_manager` | analog, platform_services, pwm_capture | common, generated |
| `generator` | `internal_bus`, `row_manager` | analog, system | common, generated |
| `settings` | `flow_channel`, `internal_bus` | storage | common, generated |
| `can_bridge` | `diagnostics`, `flow_channel`, `internal_bus`, `settings` | comm, platform_services, system | checksum, common, generated, libcanard, o1heap |
| `topology_discovery` | `can_bridge`, `device_registry`, `flow_channel`, `internal_bus`, `settings` | storage | common, generated |
| `firmware_update` | `can_bridge`, `diagnostics`, `flow_channel`, `internal_bus`, `led_manager` | storage, system | checksum, common, generated |
| `health_supervisor` | `diagnostics` | platform_services, system | common, generated |
| `entry` | tutti quelli che inizializza | `platform_services` (code, timer, contesti) | `common` |

### File nella radice

| File | Cosa fa |
|------|---------|
| `CMakeLists.txt` | include `cmake/version.cmake`; lancia `tools/check_includes.py` e si ferma se fallisce; se `SBB_TARGET` = `board` costruisce con ESP-IDF, altrimenti con CMake normale (FND-04) |
| `CMakePresets.json` | preset `sim` e `board` (FND-04) |
| `cmake/sbb_module.cmake` | la macro `sbb_module` che rende ogni cartella un modulo sia per CMake normale sia per ESP-IDF (FND-04) |
| `cmake/version.cmake` | ricava `FW_VERSION` dal tag git (FND-05) |
| `tools/check_includes.py` | controllo della regola 3 (FND-06) |
| `sdkconfig.defaults` | impostazioni ESP-IDF di partenza: console sulla USB (FND-05) |
| `.gitignore` | `build/`, `sdkconfig`, `sdkconfig.old` |
| `app/entry/` | modulo di avvio: `firmware_start()`, chiamato dal `main` di `platform/sim` e dall'`app_main` di `platform/esp32s3` |

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D54 · Linguaggio, build, definizioni: **definizioni in YAML; linguaggio e strumenti in [[scelte_implementazione]] (D78)**

Registro completo: [[00_indice#Registro delle decisioni|indice]]


### Aggiornamento factory ADC —15 dicembre2026

La struttura attuale comprende18 moduli middleware: ai17 dello scheletro iniziale
si aggiunge row_adc, servizio portabile senza SDK che legge lo snapshot del
coefficiente di fabbrica da settings e applica il guadagno una sola volta.
Lo usano io_access, meter, generator e row_manager. Dipendenze dichiarate:
settings, HAL analog, common e generated. Non possiede task o cache duplicata.
Il controllo del grafo CMake corrente non trova cicli fra moduli app/middleware;
il legame implementazione HAL/platform è distinto da questo grafo.
