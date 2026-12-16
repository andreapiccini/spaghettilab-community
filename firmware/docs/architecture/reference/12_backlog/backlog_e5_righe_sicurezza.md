---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-12
tags: [backlog, firmware, implementazione, epic/e5]
---

# 12.6 · Backlog · E5 Righe, sicurezza, alimentazione, LED

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e4_canale_caricatore]] · Avanti: [[backlog_e6_io_dispositivi]]

> **Milestone:** righe pilotate sulla scheda, corto staccato, LED per stato e modalità.

**Prima di questo epic:** [[backlog_e1_hal_bsp|E1 HAL e BSP di base]] · [[backlog_e2_bus_interno|E2 Bus interno]]. Ticket: 11 · punti: 36.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 51 | [[backlog_e5_righe_sicurezza#PWR-01 · Misurare tensione e corrente ogni millisecondo\|PWR-01]] · Misurare tensione e corrente ogni millisecondo | story | alta | 3 | HAL-05 · BUS-01 |
| 52 | [[backlog_e5_righe_sicurezza#SAF-01 · Valutare le soglie nel ciclo di sicurezza\|SAF-01]] · Valutare le soglie nel ciclo di sicurezza | story | alta | 5 | PWR-01 |
| 53 | [[backlog_e5_righe_sicurezza#SAF-03 · Permettere o vietare un cambio di riga\|SAF-03]] · Permettere o vietare un cambio di riga | story | alta | 3 | SAF-01 |
| 54 | [[backlog_e5_righe_sicurezza#ROW-01 · Pilotare i gate delle righe in modo sicuro\|ROW-01]] · Pilotare i gate delle righe in modo sicuro | story | alta | 3 | HAL-05 · HAL-11 · HAL-02 |
| 55 | [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] · Cambiare il modo di una riga | story | alta | 5 | ROW-01 · SAF-03 · BUS-01 · CTX-01 |
| 56 | [[backlog_e5_righe_sicurezza#ROW-03 · Gestire reti di righe e matrice\|ROW-03]] · Gestire reti di righe e matrice | story | media | 3 | ROW-02 · SAF-03 |
| 57 | [[backlog_e5_righe_sicurezza#ROW-04 · Scegliere e abilitare VPORT\|ROW-04]] · Scegliere e abilitare VPORT | story | alta | 2 | ROW-02 |
| 58 | [[backlog_e5_righe_sicurezza#LED-01 · Colorare i LED delle righe\|LED-01]] · Colorare i LED delle righe | story | media | 3 | ROW-02 · HAL-13 |
| 59 | [[backlog_e5_righe_sicurezza#SAF-02 · Intervenire su corto e sovracorrente\|SAF-02]] · Intervenire su corto e sovracorrente | story | alta | 5 | SAF-01 · HAL-12 · ROW-02 · LED-01 |
| 60 | [[backlog_e5_righe_sicurezza#SAF-04 · Ripartire dopo un intervento e impostare il limite utente\|SAF-04]] · Ripartire dopo un intervento e impostare il limite utente | story | alta | 2 | SAF-02 · ROW-02 |
| 61 | [[backlog_e5_righe_sicurezza#LED-02 · Mostrare la modalità con i LED\|LED-02]] · Mostrare la modalità con i LED | story | media | 2 | LED-01 |

## Dipendenze

```mermaid
flowchart LR
    PWR_01["PWR-01"]
    SAF_01["SAF-01"]
    SAF_03["SAF-03"]
    ROW_01["ROW-01"]
    ROW_02["ROW-02"]
    ROW_03["ROW-03"]
    ROW_04["ROW-04"]
    LED_01["LED-01"]
    SAF_02["SAF-02"]
    SAF_04["SAF-04"]
    LED_02["LED-02"]
    HAL_05 --> PWR_01
    BUS_01 --> PWR_01
    PWR_01 --> SAF_01
    SAF_01 --> SAF_03
    HAL_05 --> ROW_01
    HAL_11 --> ROW_01
    HAL_02 --> ROW_01
    ROW_01 --> ROW_02
    SAF_03 --> ROW_02
    BUS_01 --> ROW_02
    CTX_01 --> ROW_02
    ROW_02 --> ROW_03
    SAF_03 --> ROW_03
    ROW_02 --> ROW_04
    ROW_02 --> LED_01
    HAL_13 --> LED_01
    SAF_01 --> SAF_02
    HAL_12 --> SAF_02
    ROW_02 --> SAF_02
    LED_01 --> SAF_02
    SAF_02 --> SAF_04
    ROW_02 --> SAF_04
    LED_01 --> LED_02
    BUS_01["BUS-01"]:::fuori
    CTX_01["CTX-01"]:::fuori
    HAL_02["HAL-02"]:::fuori
    HAL_05["HAL-05"]:::fuori
    HAL_11["HAL-11"]:::fuori
    HAL_12["HAL-12"]:::fuori
    HAL_13["HAL-13"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## PWR-01 · Misurare tensione e corrente ogni millisecondo

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | alta | 3 | [[backlog_e1_hal_bsp#HAL-05 · Realizzare il bus I2C, SPI e UART senza bloccare\|HAL-05]] · [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore\|BUS-01]] | [[backlog_e5_righe_sicurezza#SAF-01 · Valutare le soglie nel ciclo di sicurezza\|SAF-01]] · [[backlog_e8_sistema#SYS-02 · Controllare l'hardware all'avvio\|SYS-02]] |

**Obiettivo.** Ogni 1 ms la scheda ha la tensione e la corrente di VPORT, calibrate, pronte per Sicurezza; a frequenza ridotta le pubblica sul bus interno.

**Da leggere prima.** [[interno_13_alimentazione#Misura alimentazione]] · [[sicurezza_1_modello#Cosa protegge]] · [[mappa_hardware_backbone#Limiti per le soglie]] · [[mappa_hardware_backbone#Bus e indirizzi]] · [[contesti_esecuzione]] · [[dati_9_tabelle_sistema#Topic di sistema]] · [[dati_9_tabelle_sistema#Chiavi delle impostazioni]]

**Dove.** `middleware/power`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/power/include/power.h` | `typedef struct { float volts; float amps; uint64_t timestamp_us; ErrorCode status; } PowerReading;` · `ErrorCode power_init(HalQueue *safety_queue);` · `ErrorCode power_round(void);` (a ogni tick di 1 ms) · `ErrorCode power_on_completion(const HalCompletion *done);` · `ErrorCode power_last_reading(PowerReading *reading);` |
| `middleware/power/power.c` | `power_init`: configura l'INA226 su `BUS_I2C_INTERNAL` 0x40 (registro `0x00` config: media 1, 332 µs, continuo; registro `0x05` CAL = 2048), aspettando ogni fine sulla coda (prima che partano i contesti si può aspettare, timeout 10 ms). `power_round`: avvia la lettura dei registri `0x02` (bus) e `0x04` (corrente) con `hal_bus_transfer` e `operation_id` = `0x8000 | (OwnerId << 8) | numero`; `power_on_completion`: converte (bus 1,25 mV/bit; corrente 62,5 µA/bit, con segno), applica la calibrazione (chiavi `0x0060`–`0x0062` lette all'init con `hal_kv_get`; mancanti = guadagno 1, offset 0), salva l'ultima lettura con l'ora. Due letture fallite di fila → `status` = `PWR_READING_FAILED`. Ogni 100 ms pubblica `0x0001` e `0x0002` |
| `app/entry/contexts.c` | `round_safety`: alla `HalCompletion` `0xFFFF` (tick) → `power_round()` e poi `safety_supervisor_round()`; a una con il proprietario `power` → `power_on_completion` |
| `middleware/power/CMakeLists.txt` | `REQUIRES common generated bus storage platform_services internal_bus diagnostics` |
| `test/power/test_power.c` | INA226 finto con `sim_add_i2c_device(BUS_I2C_INTERNAL, 0x40, regs)`: registri con 100 mA → lettura 0,100 A; dispositivo tolto → `PWR_READING_FAILED` |

**Strutture.**
- Calibrazione: [[dati_4_salvataggio#Impostazioni]] (gruppo calibrazione)

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `last_reading` | uscita | V, I, ora | `PWR_READING_FAILED` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Ogni 1 ms"]) --> B["HAL: leggi V e I"] --> C{"Lettura riuscita?"}
    C -- no --> D["PWR_READING_FAILED: Sicurezza in prudenza"]
    C -- sì --> E["Calibrazione"] --> F["Ultima misura per Sicurezza"] --> G["Pubblica a frequenza ridotta"]
```

**Passi suggeriti.**
1. Configurazione all'init.
2. Lettura a ogni tick e conversione.
3. Calibrazione e pubblicazione ogni 100 ms.
4. Collegamento in `round_safety`; test al PC, poi confronto con il multimetro sulla scheda.

**Valori.** D1 (ciclo 1 ms).

**Non fare.** Soglie ([[backlog_e5_righe_sicurezza#SAF-01 · Valutare le soglie nel ciclo di sicurezza|SAF-01]]), budget tra schede ([[backlog_e10_piu_schede#PWR-02 · Dividere la corrente tra più schede|PWR-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| carico da 100 mA su VPORT | lettura | 100 mA ± 2 mA rispetto al multimetro |
| misura V/I scollegata (simulata) | ciclo | `PWR_READING_FAILED`, Sicurezza avvisata |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SAF-01 · Valutare le soglie nel ciclo di sicurezza

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | alta | 5 | [[backlog_e5_righe_sicurezza#PWR-01 · Misurare tensione e corrente ogni millisecondo\|PWR-01]] | [[backlog_e5_righe_sicurezza#SAF-03 · Permettere o vietare un cambio di riga\|SAF-03]] · [[backlog_e5_righe_sicurezza#SAF-02 · Intervenire su corto e sovracorrente\|SAF-02]] |

**Obiettivo.** Ogni 1 ms Sicurezza confronta la corrente con il limite più basso tra fisso e utente; avvisa all'80% e interviene se il superamento dura più del filtro.

**Da leggere prima.** [[interno_6_supervisore_sicurezza#Ciclo di controllo]] · [[interno_6_supervisore_sicurezza#Valuta soglie]] · [[sicurezza_1_modello#Limiti a due livelli]] · [[sicurezza_1_modello#Stati di un'uscita]] · [[sicurezza_1_modello#Regole]] · [[dati_9_tabelle_sistema#Topic di sistema]] · [[contesti_esecuzione]]

**Dove.** `middleware/safety_supervisor`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/safety_supervisor/include/safety_supervisor.h` | `typedef enum { SAFETY_NORMAL, SAFETY_WARNING, SAFETY_TRIPPED } SafetyState;` · `ErrorCode safety_supervisor_init(HalQueue *safety_queue);` · `ErrorCode safety_supervisor_round(void);` · `ErrorCode safety_supervisor_state(SafetyState *state);` |
| `middleware/safety_supervisor/safety_supervisor.c` | limite = il più basso tra `board_limits.fixed_limit_ma` (letto tramite una funzione della HAL, vedi sotto) e la chiave `0x0011` (predefinito 300). A ogni giro: `power_last_reading`; corrente > 80% → `WARNING`; corrente > 100% → si conta da quando; oltre 10 ms di fila → `TRIPPED` (l'azione la fa [[backlog_e5_righe_sicurezza#SAF-02 · Intervenire su corto e sovracorrente\|SAF-02]]). A ogni cambio di stato pubblica `0x0003` |
| `hal/system/include/hal_system.h` + realizzazioni | `ErrorCode hal_board_limits(uint16_t *fixed_limit_ma, uint16_t *matrix_switch_ma);` (il middleware non legge il BSP: regola 3) |
| `app/entry/contexts.c` | `safety_supervisor_round()` dopo `power_round()` (già scritto in [[backlog_e5_righe_sicurezza#PWR-01 · Misurare tensione e corrente ogni millisecondo\|PWR-01]]) |
| `middleware/safety_supervisor/CMakeLists.txt` | `REQUIRES common generated power internal_bus storage system diagnostics` |
| `test/safety_supervisor/test_safety_supervisor.c` | `power` finto: si mette la corrente nell'INA226 simulato e si fanno girare i giri con `sim_advance_us(1000)` |

**Strutture.**
- Stati dell'uscita: [[sicurezza_1_modello#Stati di un'uscita]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| ciclo di controllo | ultima misura | stato: normale, avviso, intervento | `SAF_WARNING`, `SAF_OVERCURRENT` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Misura"]) --> B["Limite = minimo tra fisso e utente"] --> C{"Oltre l'intervento?"}
    C -- sì --> D["Durata +1"] --> E{"Oltre 10 ms?"}
    E -- sì --> INT(["Intervento"])
    E -- no --> AVV(["Avviso"])
    C -- no --> F["Durata = 0"] --> G{"Oltre l'80%?"}
    G -- sì --> AVV
    G -- no --> OK(["Normale"])
```

**Passi suggeriti.**
1. `hal_board_limits`.
2. Calcolo del limite.
3. Stati con il filtro di 10 ms.
4. Topic `safety_state` e test.

**Valori.** D1 (ciclo 1 ms, filtro 10 ms) · D2 (limite utente 300 mA, avviso 80%).

**Non fare.** Distacco delle righe ([[backlog_e5_righe_sicurezza#SAF-02 · Intervenire su corto e sovracorrente|SAF-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| limite 300 mA | 350 mA per 5 ms | avviso, nessun intervento |
| limite 300 mA | 350 mA per 12 ms | intervento |
| limite 300 mA | 250 mA | avviso (oltre 240 mA) |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SAF-03 · Permettere o vietare un cambio di riga

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | alta | 3 | [[backlog_e5_righe_sicurezza#SAF-01 · Valutare le soglie nel ciclo di sicurezza\|SAF-01]] | [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] · [[backlog_e5_righe_sicurezza#ROW-03 · Gestire reti di righe e matrice\|ROW-03]] · [[backlog_e10_piu_schede#PWR-02 · Dividere la corrente tra più schede\|PWR-02]] |

**Obiettivo.** Prima di ogni cambio di riga Sicurezza risponde sì o no: niente se l'uscita è in intervento, se la riga è bloccata o se non c'è budget.

**Da leggere prima.** [[interno_6_supervisore_sicurezza#Controllo di un cambio di riga]] · [[sicurezza_2_intervento#Controllo prima di un cambio di riga]] · [[righe_3_esempi]]

**Dove.** `middleware/safety_supervisor`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/safety_supervisor/include/safety_supervisor.h` | `ErrorCode safety_supervisor_allow_change(RowId row, RowMode mode);` (`ERR_OK` = sì; altrimenti il motivo) · `typedef struct { RowId row; GateState gates; Completion done; } GateRequest;` · `ErrorCode safety_supervisor_request_gates(const GateRequest *request);` (coda `i2c_internal_requests`, 16 posti: chi non è in `safety` chiede così ogni scrittura dei gate o della matrice) |
| `middleware/safety_supervisor/safety_supervisor.c` | `allow_change`: `TRIPPED` → `SAF_OVERCURRENT`; riga in `locked_rows` → `ROW_LOCKED`; budget → per ora sempre sì ([[backlog_e10_piu_schede#PWR-02 · Dividere la corrente tra più schede\|PWR-02]]). In `safety_supervisor_round`: svuota la coda delle richieste chiamando `hal_row_set_gates` con il `done` di chi ha chiesto |
| `test/safety_supervisor/test_safety_supervisor.c` | test di accettazione |

**Strutture.**
- Combinazioni vietate: [[righe_1_modello#Modi di una riga]] · [[mappa_hardware_backbone#Righe]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `allow_change` | riga, modo | sì / no con motivo | `SAF_OVERCURRENT` (intervento), `ROW_LOCKED`, `PWR_QUOTA_DENIED` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Richiesta"]) --> B{"Uscita in intervento?"}
    B -- sì --> N(["No: SAF_OVERCURRENT"])
    B -- no --> C{"Riga bloccata?"}
    C -- sì --> N2(["No: ROW_LOCKED"])
    C -- no --> D{"Budget sufficiente?"}
    D -- no --> N3(["No: PWR_QUOTA_DENIED"])
    D -- sì --> S(["Sì"])
```

**Passi suggeriti.**
1. `allow_change` con le tre domande.
2. Coda delle richieste dei gate ed esecuzione nel giro di `safety`.
3. Test.

**Valori.** —

**Non fare.** Esecuzione del cambio ([[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga|ROW-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| uscita in intervento | qualsiasi cambio | no, `SAF_OVERCURRENT` |
| riga 2 bloccata | cambio della riga 2 | no, `ROW_LOCKED` |
| tutto normale | cambio | sì |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## ROW-01 · Pilotare i gate delle righe in modo sicuro

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | alta | 3 | [[backlog_e1_hal_bsp#HAL-05 · Realizzare il bus I2C, SPI e UART senza bloccare\|HAL-05]] · [[backlog_e1_hal_bsp#HAL-11 · Scrivere le tabelle del BSP Backbone\|HAL-11]] · [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC\|HAL-02]] | [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] · [[backlog_e8_sistema#SYS-02 · Controllare l'hardware all'avvio\|SYS-02]] |

**Obiettivo.** La piattaforma porta una riga in VCC, GND o Hi-Z scrivendo i gate sugli espansori, senza mai accendere P e N insieme.

**Da leggere prima.** [[mappa_hardware_backbone#Righe]] · [[mappa_hardware_backbone#Bus e indirizzi]] · [[righe_1_modello#Modi di una riga]] · [[contesti_esecuzione]] · [[interfacce_blocchi#HAL (famiglie)]]

**Dove.** `platform/esp32s3/` e `platform/sim/` famiglia `rows`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `platform/esp32s3/hal_rows_esp32s3.c` | gli espansori TCA9555 si parlano con lo stesso I2C interno di [[backlog_e1_hal_bsp#HAL-05 · Realizzare il bus I2C, SPI e UART senza bloccare\|HAL-05]] (stessa coda e stesso task del bus: le operazioni restano in ordine). Copia in memoria dei due registri di uscita di `0x20` e `0x22`. `hal_row_set_gates`: P+N insieme → `HAL_FORBIDDEN`; altrimenti **due scritture** del registro di uscita: prima il bit che spegne, poi quello che accende; `done` alla fine della seconda. `hal_row_read_gates` rilegge il registro di uscita. All'avvio (prima volta che si usa): scrivi le uscite con tutti i gate spenti, **poi** il registro di direzione |
| `platform/sim/hal_rows_sim.c` | stessa logica su un array; `sim_get_gates` e un registro di tutte le scritture per controllare l'ordine nei test |
| `platform/esp32s3/bench/bench_rows.c` + righe in `bench_table.c` | `gates R vcc/gnd/hiz`, `gates_read R` |
| `test/platform_sim/test_platform_sim.c` | ordine delle scritture: mai P e N accesi insieme in nessuna scrittura |

**Strutture.**
- Tabella gate: [[mappa_hardware_backbone#Righe]]

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `row_set_gates` (HAL, famiglia `rows`) | riga, VCC / GND / Hi-Z | — | combinazione vietata |

**Algoritmo**

```mermaid
flowchart TB
    A(["Nuovo modo"]) --> B{"P basso e N alto insieme?"}
    B -- sì --> E(["Rifiuta: vietato"])
    B -- no --> C["Scrivi prima il gate che spegne"] --> D["Poi il gate che accende"] --> OK(["Fatto"])
```

**Passi suggeriti.**
1. Copia dei registri e scrittura in due passi (prima al PC, con il test sull'ordine).
2. Avvio sicuro degli espansori.
3. Rilettura.
4. Banco: multimetro e oscilloscopio.

**Valori.** —

**Non fare.** Macchina a stati della riga ([[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga|ROW-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| riga A0 | VCC, poi GND, poi Hi-Z | multimetro: 5 V / 0 V / flottante |
| qualsiasi sequenza | oscilloscopio sui gate | mai P e N accesi insieme |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## ROW-02 · Cambiare il modo di una riga

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | alta | 5 | [[backlog_e5_righe_sicurezza#ROW-01 · Pilotare i gate delle righe in modo sicuro\|ROW-01]] · [[backlog_e5_righe_sicurezza#SAF-03 · Permettere o vietare un cambio di riga\|SAF-03]] · [[backlog_e2_bus_interno#BUS-01 · Dichiarare e pubblicare un valore\|BUS-01]] · [[backlog_e1_hal_bsp#CTX-01 · Avviare i contesti all'accensione\|CTX-01]] | [[backlog_e5_righe_sicurezza#ROW-03 · Gestire reti di righe e matrice\|ROW-03]] · [[backlog_e5_righe_sicurezza#ROW-04 · Scegliere e abilitare VPORT\|ROW-04]] · [[backlog_e5_righe_sicurezza#LED-01 · Colorare i LED delle righe\|LED-01]] · [[backlog_e5_righe_sicurezza#SAF-02 · Intervenire su corto e sovracorrente\|SAF-02]] · [[backlog_e5_righe_sicurezza#SAF-04 · Ripartire dopo un intervento e impostare il limite utente\|SAF-04]] · [[backlog_e6_io_dispositivi#IO-01 · Controllare risorse e righe prima di ogni accesso\|IO-01]] |

**Obiettivo.** Il Gestore righe cambia il modo di una riga passando sempre da Hi-Z, aspetta l'assestamento, rilegge e conferma o segna guasto.

**Da leggere prima.** [[interno_9_gestore_righe#Cambio di modo]] · [[righe_2_cambio#Cambio di modo: prima stacca, poi collega]] · [[righe_2_cambio#Cambio di più righe insieme]] · [[righe_1_modello#Stati della riga]] · [[dati_5_strutture_interne#Enum comuni]] · [[dati_9_tabelle_sistema#Topic di sistema]] · [[contesti_esecuzione]]

**Dove.** `middleware/row_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/row_manager/include/row_manager.h` | `RowStatus` come in [[dati_5_strutture_interne#Stato della riga]] · `ErrorCode row_manager_init(void);` · `ErrorCode row_manager_configure_row(RowId row, RowMode mode, OwnerId who, uint16_t operation_id);` (parte e ritorna; la fine arriva come `HalCompletion` con `operation_id` a chi ha chiesto: protothread o Flow) · `ErrorCode row_manager_row_state(RowId row, RowStatus *status);` · `ErrorCode row_manager_detach(uint16_t rows_mask);` · `ErrorCode row_manager_detach_all(void);` · `ErrorCode row_manager_on_completion(const HalCompletion *done);` · `ErrorCode row_manager_round(void);` |
| `middleware/row_manager/row_manager.c` | `RowStatus rows[16]`; per riga un piccolo stato del cambio: `REQUESTED` → (`safety_supervisor_allow_change`) → gate Hi-Z con `safety_supervisor_request_gates` → attesa 1 ms (D8) → gate nuovi → attesa 1 ms → rilettura (`hal_row_read_gates` tramite Sicurezza + `hal_analog_read`: POWER ≥ 90% di VPORT, GROUND ≤ 10%) → `CONNECTED` oppure `FAULT` con Hi-Z. `row_manager_round` (in `runtime`) fa avanzare le attese con l'ora. INPUT e OUTPUT: gate Hi-Z, poi `hal_pin_mode`. Iscritto `SYSTEM_ACTION` a `0x0004`: righe del guasto → stato bloccata. A ogni fine pubblica `0x0005` |
| `app/interpreter/svc_rows.c` + riga nello `switch` di `services.c` | servizi `0x0500`–`0x0502` di [[dati_8_servizi#Tabella]]: controllano la risorsa dichiarata, chiamano `row_manager_configure_row` con l'`operation_id` del protothread e lo mettono in attesa |
| `app/entry/contexts.c` | `round_runtime`: `row_manager_round()` dopo `scheduler_round()`; instradamento: proprietario `row_manager` → `row_manager_on_completion` |
| `middleware/row_manager/CMakeLists.txt` | `REQUIRES common generated safety_supervisor internal_bus pin analog rows diagnostics platform_services` |
| `test/row_manager/test_row_manager.c` | test di accettazione; "rilegge sbagliato" = `sim_set_row_mv` a 0 mentre si chiede POWER |
| `app/interpreter/CMakeLists.txt` | `REQUIRES` aggiunge `row_manager` |

**Strutture.**
- `RowStatus`: [[dati_5_strutture_interne#Stato della riga]]
- `RowState`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `configure_row` | riga, modo | esito | `ROW_UNKNOWN`, `ROW_FORBIDDEN`, `ROW_CHANGE_FAILED`, `ROW_LOCKED` |
| `row_state` · `detach` | riga · righe | stato · — | `ROW_UNKNOWN` |
| servizio Righe `0x05xx` | riga, modo | esito | come sopra |

**Algoritmo**

```mermaid
flowchart TB
    A(["configure_row"]) --> B{"Bloccata?"}
    B -- sì --> E(["ROW_LOCKED"])
    B -- no --> C{"allow_change?"}
    C -- no --> E2(["ROW_FORBIDDEN"])
    C -- sì --> F["In cambio"] --> G["Hi-Z"] --> H["Attendi 1 ms"] --> I["Nuovo modo"] --> J{"Riletta come atteso?"}
    J -- sì --> L["Collegata"]
    J -- no --> M["Hi-Z, guasto: ROW_CHANGE_FAILED"]
    L & M --> N(["LED + evento"])
```

**Passi suggeriti.**
1. `RowStatus` e `row_manager_row_state`.
2. Stati del cambio con le attese di 1 ms (non bloccanti, avanzano in `row_manager_round`).
3. Gate attraverso `safety_supervisor_request_gates`; fine instradata da `contexts.c`.
4. Rilettura e guasto.
5. INPUT/OUTPUT con `hal_pin_mode`; più righe insieme: tutte in Hi-Z prima.
6. Iscrizione a `safety_fault`, evento `row_changed`, servizi `svc_rows.c`.

**Valori.** D8 (assestamento 1 ms).

**Non fare.** Reti e matrice ([[backlog_e5_righe_sicurezza#ROW-03 · Gestire reti di righe e matrice|ROW-03]]), colori ([[backlog_e5_righe_sicurezza#LED-01 · Colorare i LED delle righe|LED-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| riga libera | `configure_row` VCC | collegata, evento |
| riga che rilegge sbagliato (simulata) | cambio | guasto, Hi-Z, `ROW_CHANGE_FAILED` |
| riga bloccata | cambio | `ROW_LOCKED` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## ROW-03 · Gestire reti di righe e matrice

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | media | 3 | [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] · [[backlog_e5_righe_sicurezza#SAF-03 · Permettere o vietare un cambio di riga\|SAF-03]] | [[backlog_e7_misura_generatore#GEN-01 · Generare una tensione di riferimento\|GEN-01]] |

**Obiettivo.** Il Gestore righe sa quali righe sono collegate insieme (in v1 una sola rete: quella della colonna Y7 del generatore, `net` = 1) e impedisce due piloti sulla stessa rete.

**Da leggere prima.** [[interno_9_gestore_righe#Reti di righe]] · [[righe_1_modello#La matrice]] · [[righe_2_cambio#Reti]] · [[mappa_hardware_backbone#Matrice]]

**Dove.** `middleware/row_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/row_manager/row_manager.c` | richiesta `NET`: gate Hi-Z, poi `hal_matrix_connect(row, 7, 1, done)` tramite la coda di Sicurezza (`GateRequest` con un campo in più `matrix`, vedi sotto); `net` = 1. Regola: una riga con `net` = 1 non può passare a POWER, GROUND, OUTPUT → `ROW_FORBIDDEN`; prima va staccata dalla matrice |
| `middleware/safety_supervisor/include/safety_supervisor.h` | `GateRequest` diventa `{ RowId row; uint8_t kind; uint8_t value; Completion done; }` con `kind` 0 = gate, 1 = matrice (colonna 7, `value` collega/stacca) |
| `platform/esp32s3/hal_rows_esp32s3.c` | `hal_matrix_connect` tramite l'espansore `0x21`: la sequenza dei segnali del CH446Q (indirizzo X/Y, dati, strobe) **va letta sul datasheet e scritta qui come tabella prima di programmare**; poi al banco |
| `test/row_manager/test_row_manager.c` | test di accettazione |

**Strutture.**
- Campo `net` di `RowStatus`: [[dati_5_strutture_interne#Stato della riga]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| reti | — | gruppi di righe con colore | — |
| matrice | riga, colonna Y7, collega / stacca | esito | `ROW_FORBIDDEN` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Riga collegata o staccata"]) --> B["Ricalcola le reti"] --> C["Colore per rete"] --> D(["Avvisa Sicurezza e LED"])
```

**Passi suggeriti.**
1. Leggi il datasheet del CH446Q e scrivi nel ticket la sequenza (tabella segnale → livello).
2. `hal_matrix_connect` al PC e sulla scheda.
3. `NET` e la regola del pilota unico nel Gestore righe.
4. Banco.

**Valori.** D6 (solo Y7 in v1) · D5.

**Non fare.** Generatore ([[backlog_e7_misura_generatore#GEN-01 · Generare una tensione di riferimento|GEN-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| riga 3 collegata a Y7 | stato | rete con il generatore |
| due piloti sulla stessa rete | richiesta | `ROW_FORBIDDEN` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## ROW-04 · Scegliere e abilitare VPORT

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | alta | 2 | [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] | — |

**Obiettivo.** VPORT si accende e si sceglie tra 5 V e 3,3 V solo con tutte le righe in Hi-Z.

**Da leggere prima.** [[mappa_hardware_backbone#Alimentazioni]] · [[mappa_hardware_backbone#Segnali di controllo]] · [[mappa_hardware_backbone#Limiti per le soglie]] · [[dati_9_tabelle_sistema#Chiavi delle impostazioni]]

**Dove.** `middleware/row_manager` (conosce lo stato delle righe; in `power` creerebbe una dipendenza circolare)

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/row_manager/include/row_manager.h` | `typedef enum { VPORT_3V3, VPORT_5V } VportSource;` · `ErrorCode row_manager_set_vport(VportSource source, uint8_t enabled);` |
| `middleware/row_manager/row_manager.c` | se una riga non è libera → `ROW_FORBIDDEN`; altrimenti: `hal_signal_write(SIGNAL_VPORT_EN, 0)`, `hal_signal_write(SIGNAL_VPORT_SEL, …)`, attesa 1 ms (non bloccante), `VPORT_EN` = `enabled`; `hal_kv_set(0x0010)`. All'init si applica la chiave (predefinito 3,3 V) |
| `test/row_manager/test_row_manager.c` | test di accettazione |

**Strutture.**
- Chiave sorgente: [[dati_4_salvataggio#Impostazioni]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| scelta VPORT | 5 V / 3,3 V | esito | `ROW_FORBIDDEN` se righe non in Hi-Z |

**Algoritmo**

```mermaid
flowchart LR
    A(["Cambio sorgente"]) --> B{"Tutte le righe in Hi-Z?"}
    B -- no --> E(["ROW_FORBIDDEN"])
    B -- sì --> C["EN basso, attendi 5 ms"] --> D["VPORT_SEL, attendi 5 ms"] --> F["EN alto, attendi 10 ms"] --> G{"Tensione entro ±5%?"}
    G -- sì --> OK(["Conferma, salva chiave 0x0010"])
    G -- no --> X(["EN basso, PWR_READING_FAILED"])
```

**Passi suggeriti.**
1. Controllo delle righe.
2. Sequenza dei due segnali.
3. Chiave e applicazione all'avvio.
4. Banco con il multimetro.

**Valori.** —

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| righe in Hi-Z | 3,3 V | VPORT 3,3 V misurato |
| una riga collegata | cambio sorgente | rifiutato |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## LED-01 · Colorare i LED delle righe

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | media | 3 | [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] · [[backlog_e1_hal_bsp#HAL-13 · Realizzare la catena di LED\|HAL-13]] | [[backlog_e5_righe_sicurezza#SAF-02 · Intervenire su corto e sovracorrente\|SAF-02]] · [[backlog_e5_righe_sicurezza#LED-02 · Mostrare la modalità con i LED\|LED-02]] |

**Obiettivo.** Ogni LED mostra lo stato della sua riga: libera tenue, colore del modo o della rete, guasto arancio lampeggiante, con tetto di luminosità.

**Da leggere prima.** [[interno_9_gestore_righe#Gestore LED]] · [[righe_2_cambio#LED delle righe]] · [[mappa_hardware_backbone#Bus e indirizzi]] · [[dati_9_tabelle_sistema#Chiavi delle impostazioni]] · [[contesti_esecuzione]]

**Dove.** `middleware/led_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/led_manager/include/led_manager.h` | `ErrorCode led_manager_init(HalQueue *system_queue);` · `ErrorCode led_manager_round(void);` (ogni 20 ms) · `ErrorCode led_manager_on_completion(const HalCompletion *done);` |
| `middleware/led_manager/led_manager.c` | ogni 20 ms: per ogni riga `row_manager_row_state` → colore (chiave `0x0022`, 16 colori RGB; mancante = colori di [[righe_2_cambio#LED delle righe]]); guasto = arancio acceso 250 ms / spento 250 ms; luminosità `0x0020`; tetto `0x0021`: somma di `colore × 20 mA / 255` su tutti i canali, se oltre il tetto si scala tutto; poi `hal_led_strip_write` (se la precedente non è finita, si salta questo giro) |
| `app/entry/contexts.c` | `round_system`: ogni 2 giri `led_manager_round()` |
| `middleware/led_manager/CMakeLists.txt` | `REQUIRES common generated row_manager led_strip storage platform_services` |
| `test/led_manager/test_led_manager.c` | colori scritti letti con una funzione di `sim_control` (`sim_get_leds`) |

**Strutture.**
- Chiavi LED: [[dati_4_salvataggio#Impostazioni]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `update_leds` | riga, stato | — | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Periodo o cambio"]) --> B["Per ogni riga"] --> C{"Stato"}
    C -- guasto --> D["Arancio lampeggiante"]
    C -- collegata --> E["Colore del modo o della rete"]
    C -- libera --> F["Bianco tenue"]
    D & E & F --> G["Tetto di luminosità e corrente"] --> H(["Scrivi i 16 LED"])
```

**Passi suggeriti.**
1. Colori per stato.
2. Lampeggio del guasto.
3. Luminosità e tetto.
4. Giro di `system` e test; banco con il multimetro sull'alimentazione dei LED.

**Valori.** D56 (colori) · D57 (10%).

**Non fare.** LED per modalità ([[backlog_e5_righe_sicurezza#LED-02 · Mostrare la modalità con i LED|LED-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| riga in guasto | — | arancio lampeggiante |
| tetto 10% | tutti bianchi | corrente LED misurata sotto il tetto |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SAF-02 · Intervenire su corto e sovracorrente

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | alta | 5 | [[backlog_e5_righe_sicurezza#SAF-01 · Valutare le soglie nel ciclo di sicurezza\|SAF-01]] · [[backlog_e1_hal_bsp#HAL-12 · Registrare gli interrupt con la parte immediata\|HAL-12]] · [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] · [[backlog_e5_righe_sicurezza#LED-01 · Colorare i LED delle righe\|LED-01]] | [[backlog_e5_righe_sicurezza#SAF-04 · Ripartire dopo un intervento e impostare il limite utente\|SAF-04]] |

**Obiettivo.** All'intervento Sicurezza stacca e blocca le righe, accende il LED di errore e avvisa; l'allarme hardware fa valutare subito senza aspettare il ciclo.

**Da leggere prima.** [[interno_6_supervisore_sicurezza#Azione]] · [[sicurezza_2_intervento#Due strade]] · [[sicurezza_3_esempi]] · [[mappa_hardware_backbone#Segnali di controllo]] · [[dati_9_tabelle_sistema#Topic di sistema]] · [[dati_5_strutture_interne#Registro interventi]]

**Dove.** `middleware/safety_supervisor`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `hal/system/include/hal_system.h` + realizzazioni | `ErrorCode hal_safety_alert_arm(HalQueue *queue);`: alla discesa di `CURRENT_ALERT` la **parte immediata** porta `VPORT_EN` basso e mette una `HalCompletion` `0xFFFE` nella coda (sul micro in `hal_system_esp32s3.c`, `IRAM_ATTR`; al PC `sim_trigger_alert()`) |
| `middleware/safety_supervisor/safety_supervisor.c` | all'init: registri INA226 `0x06` MASK = SOL e `0x07` ALERT = 1,3 × limite × 40 mΩ / 2,5 µV, `hal_safety_alert_arm(safety_queue)`; ricalcolo quando cambia la chiave `0x0011`. **Intervento** (da `TRIPPED` o da `0xFFFE`): tutte le righe non libere → `hal_row_set_gates(r, GATES_HIZ, done)` con `operation_id` = `0x8000 | (OwnerId << 8) | numero`, maschera `locked_rows`, record `Intervention` nell'anello di 16, evento `0x0004` (codice `SAF_SHORT_CIRCUIT` se è arrivato `0xFFFE`, altrimenti `SAF_OVERCURRENT`; righe; mA), `diagnostics_log(..., 0xF008, codice, mA)`. Lo stato delle righe lo aggiorna il Gestore righe, iscritto a `0x0004` ([[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]]): Sicurezza non chiama `row_manager` (niente dipendenza circolare) |
| `app/entry/contexts.c` | in `round_safety`: `0xFFFE` → `safety_supervisor_on_alert()` |
| `middleware/safety_supervisor/include/safety_supervisor.h` | `ErrorCode safety_supervisor_on_alert(void);` · `ErrorCode safety_supervisor_on_completion(const HalCompletion *done);` · `ErrorCode safety_supervisor_locked_rows(uint16_t *mask);` |
| `test/safety_supervisor/test_safety_supervisor.c` | intervento da sovracorrente e da allarme; righe in Hi-Z (`sim_get_gates`) |

**Strutture.**
- `RowState` (Bloccata): [[macchine_a_stati]]
- `Intervention`: [[dati_5_strutture_interne#Registro interventi]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| azione di intervento | uscita | righe staccate e bloccate | `SAF_SHORT_CIRCUIT`, `SAF_OVERCURRENT` |

**Algoritmo**

```mermaid
flowchart TB
    I(["Allarme hardware IO36"]) --> V["Valuta subito"]
    A(["Intervento"]) --> B["Gestore righe: detach e blocca"] --> C["LED errore"] --> D["Registro interventi"] --> E["Evento sul bus interno"] --> F(["Attendi ripartenza"])
```

**Passi suggeriti.**
1. `hal_safety_alert_arm` nelle due piattaforme.
2. Registri di allarme dell'INA226.
3. Azione di intervento.
4. Test al PC, poi corto vero al banco (alimentatore da laboratorio con limite di corrente).

**Valori.** D2 (Alert a 1,3×) · D22 (azione di sistema ≤ 100 µs).

**Non fare.** Ripartenza ([[backlog_e5_righe_sicurezza#SAF-04 · Ripartire dopo un intervento e impostare il limite utente|SAF-04]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| corto vero su una riga in VCC | — | riga staccata entro ~1 ms dall'allarme, `SAF_SHORT_CIRCUIT` |
| dopo l'intervento | `configure_row` sulla riga | `ROW_LOCKED` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SAF-04 · Ripartire dopo un intervento e impostare il limite utente

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | alta | 2 | [[backlog_e5_righe_sicurezza#SAF-02 · Intervenire su corto e sovracorrente\|SAF-02]] · [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]] | — |

**Obiettivo.** Dopo un intervento si può ripartire al massimo 3 volte in 60 s; oltre serve Flow. Flow può cambiare il limite utente fino al limite fisso.

**Da leggere prima.** [[sicurezza_2_intervento#Ripartenza]] · [[sicurezza_1_modello#Limiti a due livelli]]

**Dove.** `middleware/safety_supervisor`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/safety_supervisor/include/safety_supervisor.h` | `ErrorCode safety_supervisor_recover(OwnerId who);` · `ErrorCode safety_supervisor_set_user_limit(uint16_t ma);` |
| `middleware/safety_supervisor/safety_supervisor.c` | `recover`: anello delle ore delle ultime 3 ripartenze; la 4ª entro 60 s → `SAF_RECOVER_REFUSED`, tranne con `who` = `OWNER_FLOW`; ripartenza = `locked_rows` = 0, stato `NORMAL`, `VPORT_EN` alto. `set_user_limit`: 0 o oltre il limite fisso → `SYS_INVALID_VALUE`; `hal_kv_set(0x0011)` e ricalcolo del registro di allarme |
| `app/interpreter/svc_rows.c` | servizio `recover` (`0x0502`) → `safety_supervisor_recover(OWNER_PROTOTHREAD(pt))`, esito sulla pila |
| `test/safety_supervisor/test_safety_supervisor.c` | test di accettazione |
| `app/interpreter/CMakeLists.txt` | `REQUIRES` aggiunge `safety_supervisor` |

**Strutture.**
- Chiave limite utente: [[dati_4_salvataggio#Impostazioni]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `recover` | chi chiede: programma o Flow | esito | `SAF_RECOVER_REFUSED` |
| `set_user_limit` | valore | esito | `SYS_INVALID_VALUE` |

**Algoritmo**

```mermaid
flowchart TB
    A(["recover"]) --> B{"Ripartenze in 60 s < 3?"}
    B -- sì --> C["Sblocca le righe"] --> OK(["Ok"])
    B -- no --> D{"Chiede Flow?"}
    D -- sì --> C
    D -- no --> E(["SAF_RECOVER_REFUSED"])
```

**Passi suggeriti.**
1. Finestra di 60 s.
2. `recover` con l'eccezione di Flow.
3. `set_user_limit`.

**Valori.** D3 (3 in 60 s) · D4 (oltre il limite solo Flow) · D2.

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| 3 ripartenze in 40 s | 4ª dal programma | `SAF_RECOVER_REFUSED` |
| stessa situazione | ripartenza da Flow | ok |
| limite utente 3 A | `set_user_limit` | `SYS_INVALID_VALUE` (oltre il fisso) |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## LED-02 · Mostrare la modalità con i LED

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E5 Righe, sicurezza, alimentazione, LED | media | 2 | [[backlog_e5_righe_sicurezza#LED-01 · Colorare i LED delle righe\|LED-01]] | [[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio\|SYS-01]] · [[backlog_e11_aggiornamento_firmware#FW-01 · Ricevere il firmware via USB\|FW-01]] |

**Obiettivo.** Ogni modalità si riconosce senza PC: Idle arcobaleno che scorre, sicura rosso pulsante lento, recupero rosso fisso, aggiornamento blu che avanza.

**Da leggere prima.** [[avvio_1_modalita#LED per modalità]] · [[avvio_1_modalita#Modalità]]

**Dove.** `middleware/led_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/led_manager/include/led_manager.h` | `ErrorCode led_manager_show_mode(BoardMode mode, uint8_t percent);` |
| `middleware/led_manager/led_manager.c` | se la modalità non è Normale, `led_manager_round` usa l'animazione al posto dei colori delle righe: Idle = tinta `(ora_ms / 4000 + i / 16)` giro completo, conversione HSV → RGB; Sicura = rosso con luminosità `(1 − cos(2π t / 2 s)) / 2`; Recupero = rosso fisso; Aggiornamento = `percent × 16 / 100` LED blu |
| `test/led_manager/test_led_manager.c` | test di accettazione |

**Strutture.**
- `BoardMode`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `show_mode` | modalità, avanzamento | — | — |

**Algoritmo**

```mermaid
flowchart LR
    A(["Modalità"]) --> B{"Quale?"}
    B -- Idle --> C["Arcobaleno che scorre"]
    B -- Sicura --> D["Rosso pulsante lento"]
    B -- Recupero --> E["Rosso fisso"]
    B -- Aggiornamento --> F["Blu che avanza con la percentuale"]
    B -- Normale --> G["Colori delle righe (LED-01)"]
```

**Passi suggeriti.**
1. `led_manager_show_mode` e priorità sulle righe.
2. Le quattro animazioni.
3. Test e prova a occhio sulla scheda.

**Valori.** D73 · D74 · D57.

**Non fare.** Cambio di modalità ([[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio|SYS-01]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| Idle | 4 s | ogni LED fa un giro di colori; LED vicini sfasati |
| aggiornamento al 50% | — | 8 LED blu |
| modalità sicura | — | rosso che respira, periodo 2 s |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].
