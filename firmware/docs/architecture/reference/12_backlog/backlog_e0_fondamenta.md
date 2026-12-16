---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-12
tags: [backlog, firmware, implementazione, epic/e0]
---

# 12.1 · Backlog · E0 Fondamenta

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[moc_backlog]] · Avanti: [[backlog_e1_hal_bsp]]

> **Milestone:** il progetto compila al PC e sulla scheda, i test girano, le tabelle di `definitions/` si generano.

**Prima di questo epic:** niente, si parte da qui. Ticket: 7 · punti: 16.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 1 | [[backlog_e0_fondamenta#FND-01 · Creare le cartelle e i moduli vuoti\|FND-01]] · Creare le cartelle e i moduli vuoti | task | alta | 2 | — |
| 2 | [[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]] · Configurare la build al PC e per la scheda | task | alta | 3 | FND-01 |
| 3 | [[backlog_e0_fondamenta#FND-05 · Stampare la versione dal tag git all'avvio\|FND-05]] · Stampare la versione dal tag git all'avvio | task | alta | 1 | FND-04 |
| 4 | [[backlog_e0_fondamenta#FND-06 · Bloccare gli include dell'SDK sopra la HAL\|FND-06]] · Bloccare gli include dell'SDK sopra la HAL | task | alta | 1 | FND-04 |
| 5 | [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] · Preparare il banco di prova sulla scheda | task | alta | 2 | FND-04 |
| 6 | [[backlog_e0_fondamenta#FND-02 · Generare le definizioni condivise con Flow\|FND-02]] · Generare le definizioni condivise con Flow | story | alta | 5 | FND-04 |
| 7 | [[backlog_e0_fondamenta#FND-03 · Far girare build e test a ogni modifica\|FND-03]] · Far girare build e test a ogni modifica | task | alta | 2 | FND-04 |

## Dipendenze

```mermaid
flowchart LR
    FND_01["FND-01"]
    FND_04["FND-04"]
    FND_05["FND-05"]
    FND_06["FND-06"]
    FND_07["FND-07"]
    FND_02["FND-02"]
    FND_03["FND-03"]
    FND_01 --> FND_04
    FND_04 --> FND_05
    FND_04 --> FND_06
    FND_04 --> FND_07
    FND_04 --> FND_02
    FND_04 --> FND_03
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## FND-01 · Creare le cartelle e i moduli vuoti

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E0 Fondamenta | alta | 2 | — | [[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]] |

**Obiettivo.** Esiste il repository con tutte le cartelle e un modulo vuoto per ogni blocco, tutti con gli stessi file. Niente build ancora (FND-04).

**Da leggere prima.** [[struttura_progetto#Cartelle]] · [[struttura_progetto#Un modulo]] · [[struttura_progetto#Regole di dipendenza]] · [[glossario#Moduli]]

**Dove.** radice del repository (una cartella nuova e vuota, es. `firmware/`)

**File da creare o modificare.**

| Cartella o file | Cosa contiene adesso |
|-----------------|---------------------|
| `app/<m>/` per `<m>` = program_manager, interpreter, scheduler, debug_control, mode_manager | i 4 file del modello di modulo ([[struttura_progetto#Un modulo]]) |
| `middleware/<m>/` per `<m>` = row_manager, led_manager, safety_supervisor, power, meter, generator, io_access, device_registry, internal_bus, flow_channel, message_codec, can_bridge, topology_discovery, settings, firmware_update, health_supervisor, diagnostics | i 4 file del modello di modulo |
| `hal/<f>/` per `<f>` = pin, analog, bus, pulse, pwm_capture, rows, led_strip, comm, radio, storage, platform_services, system | `CMakeLists.txt` (come un modulo) e `include/hal_<f>.h` con solo `#pragma once` e l'include di `error_code.h`; nessun `.c` |
| `lib/common/` | `CMakeLists.txt` con `sbb_module()` senza `REQUIRES`; `include/error_code.h`: tipo `ErrorCode` = `uint16_t` e costante `ERR_OK` = 0 |
| `app/entry/` | `CMakeLists.txt`, `include/entry.h` con `void firmware_start(void);`, `entry.c` con `firmware_start` vuota (la riempie [[backlog_e0_fondamenta#FND-05 · Stampare la versione dal tag git all'avvio\|FND-05]]) |
| `bsp/backbone/` | `CMakeLists.txt` con `sbb_module()`, `include/board.h` vuoto (le tabelle le scrive [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]]) |
| `platform/sim/`, `platform/esp32s3/` | vuote ([[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]]) |
| `test/<m>/test_<m>.c` | un test per ogni modulo di `app/` e `middleware/` ([[struttura_progetto#Un modulo]]) |
| `cmake/`, `tools/`, `definitions/` | vuote |
| `.gitignore` | `build/`, `sdkconfig`, `sdkconfig.old` |

**Strutture.**
- Modello di modulo: [[struttura_progetto#Un modulo]]

**Funzioni**

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `<m>_init` (uno per modulo) | — | — | sempre `ERR_OK` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Cartella vuota"]) --> B["git init"] --> C["Cartelle di gruppo"] --> D["Un modulo per nome, 4 file ciascuno"] --> E["lib/common, app/entry, bsp/backbone"] --> F(["Primo commit"])
```

**Passi suggeriti.**
1. `git init` in una cartella vuota; crea `.gitignore`.
2. Crea `lib/common/` con `error_code.h`.
3. Per ogni nome della tabella crea la cartella e i 4 file copiando il modello ([[struttura_progetto#Un modulo]]): cambia solo il nome. Conviene uno script `tools/new_module.py <gruppo> <nome>` che li scrive.
4. Crea le 12 cartelle di `hal/` (senza `.c`), `app/entry/`, `bsp/backbone/`.
5. Primo commit.

**Valori.** D77 (nomi in inglese) · D78 (C11).

**Non fare.** Nessuna logica nei moduli; niente CMake di radice né preset ([[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda|FND-04]]); niente versione ([[backlog_e0_fondamenta#FND-05 · Stampare la versione dal tag git all'avvio|FND-05]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| repository | conta le cartelle in `app/` | 6 (5 moduli + `entry`) |
| repository | conta le cartelle in `middleware/` | 17 |
| repository | conta le cartelle in `hal/` | 12 |
| ogni modulo di `app/` e `middleware/` | elenco dei file | esattamente i 4 del modello, nome giusto |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## FND-04 · Configurare la build al PC e per la scheda

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E0 Fondamenta | alta | 3 | [[backlog_e0_fondamenta#FND-01 · Creare le cartelle e i moduli vuoti\|FND-01]] | [[backlog_e0_fondamenta#FND-05 · Stampare la versione dal tag git all'avvio\|FND-05]] · [[backlog_e0_fondamenta#FND-06 · Bloccare gli include dell'SDK sopra la HAL\|FND-06]] · [[backlog_e0_fondamenta#FND-07 · Preparare il banco di prova sulla scheda\|FND-07]] · [[backlog_e0_fondamenta#FND-02 · Generare le definizioni condivise con Flow\|FND-02]] · [[backlog_e0_fondamenta#FND-03 · Far girare build e test a ogni modifica\|FND-03]] · [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] · [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]] |

**Obiettivo.** Con un comando si costruisce tutto al PC (`sim`) e con un altro per la scheda (`board`, ESP-IDF); i test vuoti di FND-01 girano con `ctest`.

**Da leggere prima.** [[scelte_implementazione#Linguaggio e strumenti]] · [[struttura_progetto#File nella radice]] · [[struttura_progetto#Regole di dipendenza]] (regola 9)

**Dove.** radice, `cmake/`, `platform/sim/`, `platform/esp32s3/`, `test/`

**File da creare o modificare.**

| File | Cosa contiene |
|------|---------------|
| `cmake/sbb_module.cmake` | una **macro** (non una funzione: ESP-IDF legge gli argomenti di `idf_component_register` nello scope di chi chiama) `sbb_module(REQUIRES … PRIV_REQUIRES … DEFINES …)`. Nome del modulo = nome della cartella; sorgenti = tutti i `*.c` della cartella. Se `ESP_PLATFORM` è definito: `idf_component_register` con `INCLUDE_DIRS include`, e i `DEFINES` solo se `CMAKE_BUILD_EARLY_EXPANSION` non è definito. Altrimenti: libreria statica (o `INTERFACE` se non ci sono `.c`) con `include` pubblico |
| `CMakeLists.txt` (radice) | `cmake_minimum_required(VERSION 3.16)`. Se `SBB_TARGET` = `board`: `EXTRA_COMPONENT_DIRS` = `app middleware hal lib bsp/${SBB_BOARD} platform/${SBB_MICRO}`, poi `include($ENV{IDF_PATH}/tools/cmake/project.cmake)` e `project(backbone)`. Altrimenti: `project(backbone C)`, C11, `enable_testing()`, `add_subdirectory` di ogni cartella di `app/ middleware/ hal/ lib/` che ha un `CMakeLists.txt`, poi `bsp/${SBB_BOARD}`, `platform/sim`, `test` |
| `CMakePresets.json` | versione 3; preset di configurazione `sim` (Ninja, `build/sim`, `SBB_TARGET=sim`, `SBB_BOARD=backbone`) e `board` (Ninja, `build/board`, `SBB_TARGET=board`, `SBB_BOARD=backbone`, `SBB_MICRO=esp32s3`, `IDF_TARGET=esp32s3`); preset di build `sim` e `board`; preset di test `sim` con `outputOnFailure` |
| `platform/sim/CMakeLists.txt` · `main_sim.c` | eseguibile `backbone_sim` legato a `entry`; `main` chiama `firmware_start()` e restituisce 0 |
| `platform/esp32s3/CMakeLists.txt` · `main_esp32s3.c` | componente con `idf_component_register(SRCS main_esp32s3.c REQUIRES entry)`; `app_main` chiama `firmware_start()` |
| `test/CMakeLists.txt` | Unity con `FetchContent` (`https://github.com/ThrowTheSwitch/Unity.git`, tag `v2.6.0`); per ogni cartella `test/<m>/`: eseguibile `test_<m>` legato a `<m>` e `unity`, e `add_test(NAME <m> …)` |

**Strutture.** Nessuna struttura nuova.

**Funzioni.** Nessuna funzione nuova.

**Algoritmo**

```mermaid
flowchart TB
    A(["cmake --preset"]) --> B{"SBB_TARGET"}
    B -- sim --> C["CMake normale: ogni cartella = libreria"] --> D["backbone_sim + test_<m>"]
    B -- board --> E["ESP-IDF: ogni cartella = componente"] --> F["backbone.bin"]
```

**Passi suggeriti.**
1. Installa ESP-IDF 5.3 (guida ufficiale Espressif) e, sul PC, CMake ≥ 3.24, Ninja, un compilatore C.
2. Scrivi `cmake/sbb_module.cmake` e cambia i `CMakeLists.txt` dei moduli perché lo usino (sono già così se hai seguito il modello).
3. Scrivi `CMakeLists.txt` di radice e `CMakePresets.json`.
4. Scrivi `platform/sim` e `test/CMakeLists.txt`; prova: `cmake --preset sim && cmake --build --preset sim && ctest --preset sim`.
5. Scrivi `platform/esp32s3`; in un terminale con ESP-IDF attivo (`. $IDF_PATH/export.sh`): `cmake --preset board && cmake --build --preset board`. Per caricare: `cmake --build --preset board --target flash`.

**Valori.** D78 (C11, CMake, preset `sim` e `board`, Unity) · D79 (ESP-IDF solo in `platform/esp32s3`).

**Non fare.** Versione e stampa ([[backlog_e0_fondamenta#FND-05 · Stampare la versione dal tag git all'avvio|FND-05]]); controllo degli include ([[backlog_e0_fondamenta#FND-06 · Bloccare gli include dell'SDK sopra la HAL|FND-06]]); integrazione continua ([[backlog_e0_fondamenta#FND-03 · Far girare build e test a ogni modifica|FND-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| repository di FND-01 | `cmake --preset sim`, build, `ctest --preset sim` | 22 test, tutti verdi |
| stesso repository, ESP-IDF attivo | `cmake --preset board`, build | `build/board/backbone.bin` prodotto |
| un modulo con un `.c` in più | build `sim` | il file è compilato senza toccare CMake |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## FND-05 · Stampare la versione dal tag git all'avvio

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E0 Fondamenta | alta | 1 | [[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]] | — |

**Obiettivo.** All'avvio, al PC e sulla scheda, il firmware stampa `backbone firmware MAJOR.MINOR.PATCH`, con il numero preso dall'ultimo tag git.

**Da leggere prima.** [[scelte_implementazione#Linguaggio e strumenti]] (riga Versione)

**Dove.** `cmake/version.cmake`, `app/entry/`, `sdkconfig.defaults`

**File da creare o modificare.**

| File | Cosa contiene |
|------|---------------|
| `cmake/version.cmake` | `git describe --tags --match "v[0-9]*" --abbrev=0`; se il risultato è `vX.Y.Z` mette `FW_VERSION` = `X.Y.Z`, altrimenti `0.0.0` |
| `CMakeLists.txt` (radice) | `include(cmake/version.cmake)` come prima riga dopo `cmake_minimum_required` |
| `app/entry/CMakeLists.txt` | `sbb_module(REQUIRES common DEFINES FW_VERSION="${FW_VERSION}")` |
| `app/entry/entry.c` | `firmware_start` stampa con `printf` la riga `backbone firmware <FW_VERSION>` |
| `sdkconfig.defaults` | `CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y` (la console va sulla USB del micro) |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `firmware_start` | — | riga stampata | — |

**Algoritmo**

```mermaid
flowchart LR
    A["git tag v0.1.0"] --> B["version.cmake: FW_VERSION = 0.1.0"] --> C["entry compilato con FW_VERSION"] --> D(["Avvio: stampa la riga"])
```

**Passi suggeriti.**
1. `cmake/version.cmake` e include nella radice.
2. `DEFINES` nel `CMakeLists.txt` di `entry`; stampa in `firmware_start`.
3. `sdkconfig.defaults`; cancella `sdkconfig` se esiste già, così viene rigenerato.
4. `git tag v0.1.0`, rifai la configurazione (la versione si legge quando si configura).

**Valori.** —

**Non fare.** Versione nel messaggio `Info` ([[backlog_e4_canale_caricatore#COM-02 · Ricevere e smistare i messaggi di Flow|COM-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| tag `v0.1.0` | `build/sim/platform/sim/backbone_sim` | stampa `backbone firmware 0.1.0` |
| nessun tag | configura e avvia | stampa `backbone firmware 0.0.0` |
| scheda caricata, monitor seriale (`idf.py -B build/board monitor`) | avvio | riga `backbone firmware 0.1.0` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## FND-06 · Bloccare gli include dell'SDK sopra la HAL

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E0 Fondamenta | alta | 1 | [[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]] | — |

**Obiettivo.** Se un file di `app/`, `middleware/`, `hal/` o `lib/` include un file dell'SDK, la configurazione si ferma e dice quale file e quale riga.

**Da leggere prima.** [[struttura_progetto#Regole di dipendenza]] (regola 3) · [[scelte_implementazione#Controlli automatici della build]]

**Dove.** `tools/check_includes.py`, `CMakeLists.txt` di radice

**File da creare o modificare.**

| File | Cosa contiene |
|------|---------------|
| `tools/check_includes.py` | legge tutti i `*.c` e `*.h` sotto `app/ middleware/ hal/ lib/`; una riga è vietata se contiene `#include` seguito da `esp_`, `freertos/`, `driver/`, `soc/` o `sdkconfig`; stampa `percorso:riga: SDK include not allowed above hal: <riga>` per ognuna; esce con 1 se ne trova, 0 se no |
| `CMakeLists.txt` (radice) | subito dopo la versione: `execute_process` dello script; se il risultato non è 0, `message(FATAL_ERROR …)` |

**Strutture.** Nessuna struttura nuova.

**Funzioni**

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `check_includes.py` | cartelle | elenco delle righe vietate | esce con 1 |

**Algoritmo**

```mermaid
flowchart TB
    A(["cmake --preset sim o board"]) --> B["check_includes.py"] --> C{"Righe vietate?"}
    C -- sì --> E(["Stop con file e riga"])
    C -- no --> F(["Continua la configurazione"])
```

**Passi suggeriti.**
1. Script Python 3 senza librerie esterne.
2. Chiamata dal `CMakeLists.txt` di radice, così vale per `sim` e per `board`.

**Valori.** —

**Non fare.** Controlli di stile (`clang-format`); controlli in `platform/` (lì l'SDK è permesso).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| `#include "esp_log.h"` aggiunto in `middleware/power/power.c` | `cmake --preset sim` | stop con `middleware/power/power.c:<riga>` |
| la riga tolta | `cmake --preset sim` | configurazione riuscita |
| `#include "esp_log.h"` in `platform/esp32s3/` | `cmake --preset board` | nessun errore |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## FND-07 · Preparare il banco di prova sulla scheda

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E0 Fondamenta | alta | 2 | [[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]] | [[backlog_e1_hal_bsp#HAL-03 · Realizzare tempo, watchdog e riavvio sul micro\|HAL-03]] · [[backlog_e1_hal_bsp#HAL-10 · Realizzare la memoria persistente e gli slot\|HAL-10]] · [[backlog_e1_hal_bsp#HAL-04 · Realizzare pin e analogico\|HAL-04]] · [[backlog_e1_hal_bsp#HAL-05 · Realizzare il bus I2C, SPI e UART senza bloccare\|HAL-05]] · [[backlog_e1_hal_bsp#HAL-06 · Realizzare l'invio e la ricezione di impulsi\|HAL-06]] · [[backlog_e1_hal_bsp#HAL-07 · Realizzare PWM e cattura dei fronti\|HAL-07]] · [[backlog_e1_hal_bsp#HAL-09 · Realizzare la comunicazione CAN\|HAL-09]] · [[backlog_e1_hal_bsp#HAL-12 · Registrare gli interrupt con la parte immediata\|HAL-12]] · [[backlog_e1_hal_bsp#HAL-13 · Realizzare la catena di LED\|HAL-13]] |

**Obiettivo.** Esiste un firmware di prova (preset `bench`) che sulla scheda legge comandi di testo dalla USB e li esegue; ogni ticket della HAL aggiunge i suoi comandi per le prove al banco.

**Da leggere prima.** [[verifica_e_fatto#Come si testa ogni blocco]] · [[struttura_progetto#Regole di dipendenza]] (regola 4)

**Dove.** `platform/esp32s3/bench/`, `CMakePresets.json`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/bench/bench.h` | tipo `typedef ErrorCode (*BenchCommand)(int argc, char **argv);` · tipo `BenchEntry { const char *name; const char *help; BenchCommand run; }` · `void bench_main(void);` |
| `platform/esp32s3/bench/bench_main.c` | `bench_main`: stampa `bench ready`, poi per sempre legge una riga da `stdin`, la divide in parole (al massimo 8), cerca la prima parola in `bench_commands[]`, la esegue e stampa `OK` oppure `ERR 0x<codice>`; parola sconosciuta → `ERR unknown`; comando `help` elenca nomi e aiuto |
| `platform/esp32s3/bench/bench_table.c` | `const BenchEntry bench_commands[]` e `const int bench_command_count`; all'inizio solo `hello` (risponde `OK`). Ogni ticket HAL aggiunge qui le sue righe |
| `platform/esp32s3/main_esp32s3.c` | se è definito `SBB_BENCH` `app_main` chiama `bench_main()`, altrimenti `firmware_start()` |
| `platform/esp32s3/CMakeLists.txt` | aggiunge a `SRCS` tutti i `bench/*.c`, `INCLUDE_DIRS bench`; se `SBB_BENCH` è acceso e `CMAKE_BUILD_EARLY_EXPANSION` non è definito, `SBB_BENCH=1` tra le definizioni del componente |
| `CMakePresets.json` | preset di configurazione `bench`: `inherits: board`, `binaryDir: build/bench`, `SBB_BENCH=ON`; preset di build `bench` |

**Strutture.**
- `BenchEntry` (sopra)

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `bench_main` | righe di testo dalla USB | `OK` / `ERR 0x....` | — |

**Algoritmo**

```mermaid
flowchart LR
    A(["Riga dalla USB"]) --> B["Dividi in parole"] --> C{"Comando noto?"}
    C -- no --> E(["ERR unknown"])
    C -- sì --> D["Esegui"] --> F(["OK o ERR codice"])
```

**Passi suggeriti.**
1. Scrivi `bench.h`, `bench_main.c`, `bench_table.c` con il solo `hello`.
2. Modifica `main_esp32s3.c` e il `CMakeLists.txt` della piattaforma.
3. Aggiungi il preset `bench`; prova: `cmake --preset bench`, `cmake --build --preset bench --target flash`, poi un terminale seriale sulla porta USB (115200) e scrivi `hello`.

**Valori.** D80 (SDK solo in `platform/`).

**Non fare.** Logica del firmware nel banco; il banco non va mai nel preset `board`.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| firmware `bench` sulla scheda | scrivi `hello` | `OK` |
| | scrivi `pippo` | `ERR unknown` |
| firmware `board` | cerca la stringa `bench ready` nel `.bin` | assente |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## FND-02 · Generare le definizioni condivise con Flow

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E0 Fondamenta | alta | 5 | [[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]] | [[backlog_e2_bus_interno#LOG-01 · Scrivere il log minimo\|LOG-01]] · [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore\|BUS-01]] · [[backlog_e3_interprete_scheduler#VM-00 · Scrivere l'assembler dei pacchetti di prova\|VM-00]] · [[backlog_e3_interprete_scheduler#VM-01 · Preparare contesto e codice del protothread\|VM-01]] · [[backlog_e4_canale_caricatore#COM-01 · Codificare i messaggi con Protocol Buffers e COBS\|COM-01]] |

**Obiettivo.** Da file YAML si generano automaticamente le tabelle condivise con Flow: messaggi Flow e CAN, codici errore, id dei servizi `SYSCALL`, costanti delle decisioni.

**Da leggere prima.** [[struttura_progetto#Cartelle]] · [[dati_8_servizi]] · [[dati_9_tabelle_sistema]] · [[dati_10_campi_messaggi]] · [[catalogo_errori]] · [[dati_1_bytecode]]

**Dove.** `definitions/` (YAML sorgente + generatore) → file generati usati da `app/` e `middleware/`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `definitions/errors.yaml` | tutto [[catalogo_errori]]: una voce per codice con `code` (es. `0x0F01`), `name`, `group`, `severity` (`rifiuta`, `esito`, …), `reaction` |
| `definitions/services.yaml` | [[dati_8_servizi#Tabella]]: `id`, `name`, `args` (lista di `int`/`real`/`buf`), `results`, `waits` (sì/no), `resource` |
| `definitions/system.yaml` | quattro liste: `topics`, `settings` (`id`, `name`, `type`, `min`, `max`, `default`, `writer`), `log_sources`, `log_messages`, più `units` ([[dati_9_tabelle_sistema]]) |
| `definitions/flow.proto` · `definitions/flow.options` | i messaggi di [[dati_10_campi_messaggi#Flow]]; in `flow.options` **ogni** campo `bytes`, `string` o `repeated` ha `max_size` o `max_count`, altrimenti nanopb genera funzioni di callback al posto degli array |
| `definitions/can.yaml` | id e campi di [[dati_10_campi_messaggi#CAN]] |
| `definitions/decisions.yaml` | `id` (es. `D15`), `name` (es. `BUS_TIMEOUT_MS`), `value`, `unit` |
| `definitions/published.lock` | testo, una riga per id pubblicato: `error 0x0F01 HAL_UNKNOWN_ID`, `service 12 bus_transfer`, `message 62 ExitSafeMode` |
| `tools/gen/gen_definitions.py` | Python 3 con PyYAML. Argomenti: `--out lib/generated` e `--update-lock`. Legge i YAML, controlla, scrive i file qui sotto; esce con codice 1 e messaggio `file:riga: errore` al primo problema |
| `lib/generated/CMakeLists.txt` (scritto a mano, in git) | `sbb_module(REQUIRES common nanopb)` |
| `lib/generated/include/error_codes.h` · `error_codes.c` (generati) | una `#define <NAME> ((ErrorCode)0x....)` per codice; tipo `ErrorInfo { ErrorCode code; const char *name; uint8_t severity; }`, tabella `error_table[]` e `ErrorCode error_codes_find(ErrorCode code, const ErrorInfo **info);` |
| `lib/generated/include/services.h` · `services.c` (generati) | `enum ServiceId { SERVICE_<NAME> = <id>, … }`; tipo `ServiceInfo { uint16_t id; uint8_t arg_count; uint8_t result_count; uint8_t waits; uint8_t resource; }`; tabella `service_table[]` ordinata per id e `service_count` |
| `lib/generated/include/system_tables.h` · `system_tables.c` (generati) | `enum SystemTopic { TOPIC_<NAME> = 0x00.., … }`; tipo `SettingInfo { uint16_t id; uint8_t type; int32_t min, max, def; uint8_t writer; }` e `setting_table[]`; `enum LogSource`, `enum LogMessage`, `enum Unit` |
| `lib/generated/include/can_ids.h` (generato) | costanti `CAN_<NAME>` dei subject e dei servizi |
| `lib/generated/include/decisions.h` (generato) | `#define D15_BUS_TIMEOUT_MS 1000` e simili |
| `lib/generated/flow.pb.h` · `flow.pb.c` (generati da nanopb) | strutture e descrittori dei messaggi |
| `lib/nanopb/` | modulo con i sorgenti di runtime di nanopb 0.4.9 (`pb_encode.c`, `pb_decode.c`, `pb_common.c` e i loro `.h` in `include/`); `sbb_module()` |
| `CMakeLists.txt` (radice) | prima di tutto il resto: `execute_process` di `tools/gen/gen_definitions.py --out lib/generated`; se fallisce `FATAL_ERROR` |
| `.gitignore` | `lib/generated/include/`, `lib/generated/*.c`, `lib/generated/*.h` |
| `test/generated/test_generated.c` | un test per riga di accettazione che si controlla in C; le altre righe (YAML sbagliati) sono test Python in `tools/gen/test_gen.py` con file YAML di prova in `tools/gen/cases/` |

**Strutture.**
- File YAML in `definitions/`, ognuno una lista di voci con campi fissi:
  - `errors.yaml`: `code`, `name`, `group`, `severity`, `reaction` ([[catalogo_errori]])
  - `services.yaml`: `id`, `name`, `args` (lista di tipi), `results`, `waits`, `resource` ([[dati_8_servizi#Tabella]])
  - `system.yaml`: topic di sistema, chiavi delle impostazioni (`id`, `name`, `type`, `min`, `max`, `default`, `writer`), sorgenti e messaggi del log, unità ([[dati_9_tabelle_sistema]])
  - `flow.proto` scritto a mano da [[dati_10_campi_messaggi#Flow]] (è già lo schema); `can.yaml`: id e layout di [[dati_10_campi_messaggi#CAN]]
  - `decisions.yaml`: `id` (es. D15), `name`, `value`, `unit`
- `definitions/published.lock`: elenco versionato degli id già pubblicati, per il controllo di compatibilità

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| generatore | file YAML | tabelle per il firmware (e per Flow) | YAML non valido, id duplicato |

**Algoritmo**

```mermaid
flowchart TB
    A(["YAML: messaggi, errori, servizi, decisioni"]) --> B{"Schema valido?"}
    B -- no --> E(["Errore con file e riga"])
    B -- sì --> C{"Id e codici unici?<br/>nessun id pubblicato cambiato?"}
    C -- no --> E
    C -- sì --> D["Genera le tabelle"] --> F(["File generati, mai scritti a mano"])
```

**Passi suggeriti.**
1. Installa gli strumenti: `pip install pyyaml nanopb==0.4.9` (nanopb porta con sé `protoc`).
2. Copia il runtime di nanopb in `lib/nanopb/` e crea `lib/generated/CMakeLists.txt`.
3. Scrivi `errors.yaml` copiando la tabella di [[catalogo_errori]] e la parte del generatore che produce `error_codes.h/.c`; aggiungi il controllo "codice duplicato".
4. Allo stesso modo `services.yaml` → `services.h/.c`, `system.yaml` → `system_tables.h/.c` (controllo: predefinito dentro `min`–`max`), `can.yaml` → `can_ids.h`, `decisions.yaml` → `decisions.h`.
5. `flow.proto` + `flow.options`; il generatore chiama `nanopb_generator.py -D lib/generated definitions/flow.proto`.
6. Controllo di compatibilità: ogni riga di `published.lock` deve esistere uguale nei YAML; `--update-lock` aggiunge le righe nuove.
7. Collega il generatore al `CMakeLists.txt` di radice e scrivi i test.

**Valori.** D50 (una famiglia ogni 256) · D54 (YAML) · D69–D71 (catalogo errori, gravità fissa, 0x80–0xFF ai driver).

**Non fare.** Il catalogo delle classi (vive in Flow, D62); codifica dei messaggi a runtime ([[backlog_e4_canale_caricatore#COM-01 · Codificare i messaggi con Protocol Buffers e COBS|COM-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| YAML degli errori completo | generazione | ogni codice del catalogo esiste con nome e gravità |
| due errori con lo stesso codice | generazione | errore che indica i due nomi |
| un id di servizio pubblicato cambiato | generazione | errore di compatibilità |
| D15 nel YAML | generazione | costante con nome che cita D15 |
| chiave con predefinito fuori dall'intervallo | generazione | errore con nome della chiave |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## FND-03 · Far girare build e test a ogni modifica

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E0 Fondamenta | alta | 2 | [[backlog_e0_fondamenta#FND-04 · Configurare la build al PC e per la scheda\|FND-04]] | [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC\|HAL-02]] |

**Obiettivo.** Ogni modifica spinta sul repository costruisce al PC e per la scheda e fa girare tutti i test; se uno fallisce si vede quale.

**Da leggere prima.** [[verifica_e_fatto#Come si testa ogni blocco]] · [[verifica_e_fatto#Fatto quando (vale per ogni task)]] · [[scelte_implementazione]]

**Dove.** `test/` e configurazione dell'integrazione continua

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `.github/workflows/ci.yml` | due job. **`sim`**: `runs-on: ubuntu-latest`; passi: checkout con `fetch-depth: 0` (serve per il tag della versione), `apt-get install cmake ninja-build`, `pip install pyyaml nanopb==0.4.9`, `cmake --preset sim`, `cmake --build --preset sim`, `ctest --preset sim`. **`board`**: `container: espressif/idf:v5.3.2`; stessi checkout e `pip`, poi `cmake --preset board` e `cmake --build --preset board`; carica `build/board/backbone.bin` come artefatto |
| `test/support/test_support.h` · `test_support.c` | `void test_reset_all(void);`: chiama `sim_reset()` e l'`_init` di ogni modulo usato dal test; ogni `setUp` dei test la chiama, così un test non dipende da quello prima |
| `test/CMakeLists.txt` | libreria `test_support` legata da ogni eseguibile di test |

**Strutture.**
- Livelli di test: [[verifica_e_fatto]]

**Funzioni.** Nessuna funzione nuova.

**Algoritmo**

```mermaid
flowchart LR
    A["Modifica"] --> B["Build PC"] --> C["Test dei moduli"] --> D["Test di integrazione"] --> E{"Verdi?"}
    E -- sì --> OK(["Si può unire"])
    E -- no --> KO(["Bloccato con il test che fallisce"])
```

**Passi suggeriti.**
1. Scrivi `ci.yml` con il job `sim` e spingi un ramo: deve diventare verde.
2. Aggiungi il job `board` (immagine ufficiale ESP-IDF, stessa versione usata in locale).
3. Fai fallire apposta un test, spingi, controlla che il job `sim` sia rosso e mostri il nome del test; poi riparalo.
4. Aggiungi `test_support` (serve da [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC|HAL-02]] in poi).

**Valori.** D78 (Unity, CTest, GitHub Actions).

**Non fare.** Test sulla scheda automatici (si fanno al banco).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| un test che fallisce | push | job `sim` rosso, nel log il nome del test e la riga |
| tutto verde | push | job `sim` e `board` verdi, `backbone.bin` scaricabile |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].
