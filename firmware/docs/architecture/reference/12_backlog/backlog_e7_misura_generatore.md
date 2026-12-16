---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-12
tags: [backlog, firmware, implementazione, epic/e7]
---

# 12.8 · Backlog · E7 Misura e generatore

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e6_io_dispositivi]] · Avanti: [[backlog_e8_sistema]]

> **Milestone:** tensione letta, cattura con trigger, riferimento e onda quadra.

**Prima di questo epic:** [[backlog_e5_righe_sicurezza|E5 Righe, sicurezza, alimentazione, LED]] · [[backlog_e6_io_dispositivi|E6 Accesso I/O e dispositivi]]. Ticket: 5 · punti: 16.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 70 | [[backlog_e7_misura_generatore#MEAS-01 · Misurare livello e tensione su una riga\|MEAS-01]] · Misurare livello e tensione su una riga | story | alta | 3 | IO-01 · HAL-04 |
| 71 | [[backlog_e7_misura_generatore#MEAS-02 · Misurare in continuo, fronti e frequenza\|MEAS-02]] · Misurare in continuo, fronti e frequenza | story | media | 3 | MEAS-01 · HAL-07 |
| 72 | [[backlog_e7_misura_generatore#MEAS-03 · Catturare con trigger e mandare a Flow\|MEAS-03]] · Catturare con trigger e mandare a Flow | story | media | 5 | MEAS-02 · COM-04 |
| 73 | [[backlog_e7_misura_generatore#GEN-01 · Generare una tensione di riferimento\|GEN-01]] · Generare una tensione di riferimento | story | media | 3 | ROW-03 · MEAS-01 · HAL-07 |
| 74 | [[backlog_e7_misura_generatore#GEN-02 · Generare un'onda quadra\|GEN-02]] · Generare un'onda quadra | story | bassa | 2 | GEN-01 |

## Dipendenze

```mermaid
flowchart LR
    MEAS_01["MEAS-01"]
    MEAS_02["MEAS-02"]
    MEAS_03["MEAS-03"]
    GEN_01["GEN-01"]
    GEN_02["GEN-02"]
    IO_01 --> MEAS_01
    HAL_04 --> MEAS_01
    MEAS_01 --> MEAS_02
    HAL_07 --> MEAS_02
    MEAS_02 --> MEAS_03
    COM_04 --> MEAS_03
    ROW_03 --> GEN_01
    MEAS_01 --> GEN_01
    HAL_07 --> GEN_01
    GEN_01 --> GEN_02
    COM_04["COM-04"]:::fuori
    HAL_04["HAL-04"]:::fuori
    HAL_07["HAL-07"]:::fuori
    IO_01["IO-01"]:::fuori
    ROW_03["ROW-03"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## MEAS-01 · Misurare livello e tensione su una riga

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E7 Misura e generatore | alta | 3 | [[backlog_e6_io_dispositivi#IO-01 · Controllare risorse e righe prima di ogni accesso\|IO-01]] · [[backlog_e1_hal_bsp#HAL-04 · Realizzare pin e analogico\|HAL-04]] | [[backlog_e7_misura_generatore#MEAS-02 · Misurare in continuo, fronti e frequenza\|MEAS-02]] · [[backlog_e7_misura_generatore#GEN-01 · Generare una tensione di riferimento\|GEN-01]] |

**Obiettivo.** Il Misuratore legge livello o tensione su una riga in ingresso, prenotando la risorsa di misura, e pubblica il risultato.

**Da leggere prima.** [[interno_10_misura_generazione#Misuratore]] · [[misura_1_modello#Cosa si può misurare]] · [[misura_1_modello#Risorse]] · [[misura_1_modello#Stati di una risorsa]] · [[misura_3_esempi]] · [[dati_8_servizi#Tabella]] (`0x0600–0x0601`) · [[dati_5_strutture_interne#Tabella delle risorse]]

**Dove.** `middleware/meter`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/meter/include/meter.h` | `ErrorCode meter_init(HalQueue *runtime_queue);` · `ErrorCode meter_measure_level(uint8_t pt, RowId row, uint8_t *level);` · `ErrorCode meter_measure_voltage(uint8_t pt, RowId row, float *volts);` · `ErrorCode meter_round(void);` |
| `middleware/meter/meter.c` | risorse di misura di [[misura_1_modello#Risorse]] con `holder`; riga non in INPUT (`row_manager_row_state`) → `MEAS_ROW_NOT_READY`; risorsa presa → `MEAS_BUSY`; tensione oltre il fondo scala → `MEAS_OUT_OF_RANGE`; media di 8 letture `hal_analog_read` |
| `app/interpreter/svc_meas.c` + righe nello `switch` | servizi `0x0600`, `0x0601` |
| `app/entry/contexts.c` | `meter_round()` in `round_runtime` |
| `middleware/meter/CMakeLists.txt` | `REQUIRES common generated row_manager analog pwm_capture internal_bus platform_services` |
| `test/meter/test_meter.c` | test di accettazione |
| `app/interpreter/CMakeLists.txt` | `REQUIRES` aggiunge `meter` |

**Strutture.**
- Risorse di misura: [[misura_1_modello#Risorse]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `measure` | riga, tipo, parametri | valore o topic | `MEAS_ROW_NOT_READY`, `MEAS_BUSY`, `MEAS_OUT_OF_RANGE` |

**Algoritmo**

```mermaid
flowchart TB
    A(["measure"]) --> B{"Riga in ingresso?"}
    B -- no --> E(["MEAS_ROW_NOT_READY"])
    B -- sì --> C{"Risorsa libera?"}
    C -- no --> E2(["MEAS_BUSY"])
    C -- sì --> D["Riserva"] --> F["HAL: lettura"] --> G(["Pubblica e libera"])
```

**Passi suggeriti.**
1. Risorse e prenotazione.
2. Livello e tensione.
3. Servizi; banco con alimentatore a 1,2 V.

**Valori.** D9.

**Non fare.** Misura continua ([[backlog_e7_misura_generatore#MEAS-02 · Misurare in continuo, fronti e frequenza|MEAS-02]]), cattura ([[backlog_e7_misura_generatore#MEAS-03 · Catturare con trigger e mandare a Flow|MEAS-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| riga a 1,2 V | `measure` tensione | 1,2 V ± 30 mV |
| risorsa occupata | seconda misura | `MEAS_BUSY` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## MEAS-02 · Misurare in continuo, fronti e frequenza

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E7 Misura e generatore | media | 3 | [[backlog_e7_misura_generatore#MEAS-01 · Misurare livello e tensione su una riga\|MEAS-01]] · [[backlog_e1_hal_bsp#HAL-07 · Realizzare PWM e cattura dei fronti\|HAL-07]] | [[backlog_e7_misura_generatore#MEAS-03 · Catturare con trigger e mandare a Flow\|MEAS-03]] |

**Obiettivo.** Il Misuratore pubblica una misura a intervallo finché non arriva lo stop, e misura fronti, frequenza e impulsi in una finestra.

**Da leggere prima.** [[interno_10_misura_generazione#Misuratore]] · [[misura_1_modello#Cosa si può misurare]] · [[dati_8_servizi#Tabella]] (`0x0602–0x0604`)

**Dove.** `middleware/meter`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/meter/include/meter.h` | `ErrorCode meter_start_continuous(uint8_t pt, RowId row, uint8_t kind, uint32_t interval_ms, uint16_t topic);` · `ErrorCode meter_stop(RowId row);` · `ErrorCode meter_measure_frequency(uint8_t pt, RowId row, uint32_t window_ms, uint16_t operation_id);` |
| `middleware/meter/meter.c` | misure continue: tabella di 16 voci `{ row; kind; interval; next_us; topic; owner }`; `meter_round` fa quelle scadute e pubblica sul topic (proprietario = il protothread). Frequenza: `hal_capture_edges` nella finestra con `done` = (runtime, `operation_id`); al risveglio frequenza = (fronti di salita − 1) / (ora ultima − ora prima) |
| `app/interpreter/svc_meas.c` | servizi `0x0602`–`0x0604` |
| `test/meter/test_meter.c` | test di accettazione |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `start_continuous` · `stop` | riga, tipo, intervallo · riga | topic | `MEAS_*` |

**Algoritmo**

```mermaid
flowchart LR
    A(["start_continuous"]) --> B["HAL a intervallo"] --> C["Pubblica ogni valore"] --> D{"stop?"}
    D -- no --> B
    D -- sì --> E(["Libera"])
```

**Passi suggeriti.**
1. Misure continue in `meter_round`.
2. Frequenza con la cattura dei fronti.
3. Servizi; banco con il generatore di funzioni.

**Valori.** D9 (10 kS/s analogico, 1 MS/s digitale).

**Non fare.** Cattura con trigger ([[backlog_e7_misura_generatore#MEAS-03 · Catturare con trigger e mandare a Flow|MEAS-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| onda quadra 1 kHz | frequenza | 1 kHz ± 0,1% |
| continua a 100 Hz | 1 s | 100 valori pubblicati |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## MEAS-03 · Catturare con trigger e mandare a Flow

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E7 Misura e generatore | media | 5 | [[backlog_e7_misura_generatore#MEAS-02 · Misurare in continuo, fronti e frequenza\|MEAS-02]] · [[backlog_e4_canale_caricatore#COM-04 · Ricomporre i messaggi grandi e ricordare le risposte\|COM-04]] | [[backlog_e8_sistema#LOG-04 · Registrare i segnali\|LOG-04]] |

**Obiettivo.** Flow chiede una cattura (oscilloscopio o analizzatore logico) con trigger; la scheda campiona in un anello, si ferma dopo il trigger e manda i campioni a blocchi.

**Da leggere prima.** [[interno_10_misura_generazione#Cattura]] · [[misura_2_cattura#Cattura con trigger]] · [[misura_2_cattura#Tipi di trigger]] · [[misura_3_esempi]]

**Dove.** `middleware/meter`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/meter/include/meter.h` | `ErrorCode meter_capture(const sbb_Capture *request, uint32_t request_id);` |
| `middleware/meter/meter.c` | all'init `hal_big_alloc(512 KB)` per l'anello di cattura. Gestore del messaggio `Capture` registrato con `flow_channel_register` (il `meter` è nel middleware: può usare `flow_channel`). Analogico: `hal_analog_stream` a blocchi nell'anello; digitale: `hal_capture_edges` → campioni a 2 B (bit per riga). Trigger: si guarda ogni blocco arrivato; dopo il trigger si contano i campioni del dopo (`100 − pre_percent`) e ci si ferma. Invio: messaggi `Samples` da 512 B con `index`, `trigger_sample`, `last`, priorità `PRIORITY_VALUES`; una cattura in corso → `MEAS_BUSY` |
| `middleware/meter/CMakeLists.txt` | `REQUIRES` aggiunge `flow_channel` |
| `test/meter/test_meter.c` | trigger simulato con `sim_set_row_level` a metà finestra |

**Strutture.**
- Messaggi `Capture` (32), `Samples` (33): [[dati_10_campi_messaggi#Messaggi]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `capture` | righe, velocità, durata, trigger | blocchi di campioni | `MEAS_BUSY` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Capture"]) --> B["Riserva 512 KB"] --> C["Campiona in anello"] --> D{"Trigger?"}
    D -- no --> C
    D -- sì --> E["Parte dopo il trigger"] --> F["Ferma"] --> G["Samples a blocchi"] --> H(["Libera"])
```

**Passi suggeriti.**
1. Anello nella memoria grande e gestore `Capture`.
2. Campionamento analogico e digitale.
3. Trigger e conteggio del dopo.
4. Invio a blocchi; banco con `tools/flow_cli.py capture`.

**Valori.** D53 (buffer 512 KB) · D9.

**Non fare.** Disegno in Flow.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| fronte di salita su riga 2 | cattura 10 ms, pre 20% | il fronte al 20% della finestra |
| cattura in corso | seconda richiesta | `MEAS_BUSY` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## GEN-01 · Generare una tensione di riferimento

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E7 Misura e generatore | media | 3 | [[backlog_e5_righe_sicurezza#ROW-03 · Gestire reti di righe e matrice\|ROW-03]] · [[backlog_e7_misura_generatore#MEAS-01 · Misurare livello e tensione su una riga\|MEAS-01]] · [[backlog_e1_hal_bsp#HAL-07 · Realizzare PWM e cattura dei fronti\|HAL-07]] | [[backlog_e7_misura_generatore#GEN-02 · Generare un'onda quadra\|GEN-02]] |

**Obiettivo.** Il generatore porta una tensione fissa su una riga tramite la matrice, misura il valore reale e lo pubblica, senza superare la corrente dell'interruttore.

**Da leggere prima.** [[interno_10_misura_generazione#Generatore]] · [[misura_2_cattura#Generatore]] · [[misura_1_modello#Cosa si può generare]] · [[mappa_hardware_backbone#Segnali di controllo]] · [[dati_8_servizi#Tabella]] (`0x0605`, `0x0607`)

**Dove.** `middleware/generator`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/generator/include/generator.h` | `ErrorCode generator_set_reference(uint8_t pt, RowId row, float volts, float *real_volts);` · `ErrorCode generator_stop(RowId row);` · `ErrorCode generator_round(void);` |
| `middleware/generator/generator.c` | riga non in `NET` → `MEAS_ROW_NOT_READY`; valore fuori 0–3,3 V → `MEAS_OUT_OF_RANGE`; `hal_analog_write(SIGNAL_GEN_PWM, mV)`; dopo 5 ms (filtro RC) misura la riga con `hal_analog_read`; corrente stimata = (V impostata − V riga) / (33 + 50) Ω; oltre `matrix_switch_ma` (`hal_board_limits`) → abbassa a 0 V e `MEAS_CURRENT_LIMIT`. `generator_round` ripete il controllo ogni 10 ms |
| `app/interpreter/svc_meas.c` | servizi `0x0605`, `0x0607` |
| `middleware/generator/CMakeLists.txt` | `REQUIRES common generated row_manager analog system internal_bus` |
| `test/generator/test_generator.c` | test di accettazione |
| `app/interpreter/CMakeLists.txt` | `REQUIRES` aggiunge `generator` |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `set_reference` · `stop` | riga, valore | valore reale | `MEAS_OUT_OF_RANGE`, `MEAS_ROW_NOT_READY` |

**Algoritmo**

```mermaid
flowchart LR
    A(["set_reference"]) --> B{"Riga pronta e uscita libera?"}
    B -- no --> E(["Errore"])
    B -- sì --> C["Collega Y7"] --> D["HAL: PWM lenta + RC"] --> F["Misura il valore reale"] --> G(["Pubblica"])
```

**Passi suggeriti.**
1. Impostazione con i controlli.
2. Misura del valore reale e controllo della corrente in `generator_round`.
3. Servizi; banco con multimetro e resistenze di carico.

**Valori.** D5 (limite nel firmware, ~15 mA per interruttore) · D9.

**Non fare.** Onda quadra ([[backlog_e7_misura_generatore#GEN-02 · Generare un'onda quadra|GEN-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| riferimento 1,0 V su riga 4 | — | 1,0 V ± 50 mV misurato e pubblicato |
| carico che chiede più di 15 mA | — | `MEAS_CURRENT_LIMIT` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## GEN-02 · Generare un'onda quadra

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E7 Misura e generatore | bassa | 2 | [[backlog_e7_misura_generatore#GEN-01 · Generare una tensione di riferimento\|GEN-01]] | — |

**Obiettivo.** Il generatore produce un'onda quadra con frequenza e duty scelti, fino a 1 MHz, direttamente dal pin di una riga in OUTPUT (non attraverso il filtro RC).

**Da leggere prima.** [[interno_10_misura_generazione#Generatore]] · [[misura_2_cattura#Generatore]] · [[misura_1_modello]] · [[dati_8_servizi#Tabella]] (`0x0606`)

**Dove.** `middleware/generator`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/generator/include/generator.h` | `ErrorCode generator_square_wave(uint8_t pt, RowId row, float hz, uint8_t duty_percent, float *real_hz);` |
| `middleware/generator/generator.c` | riga non in `OUTPUT` → `MEAS_ROW_NOT_READY`; oltre 1 MHz → `MEAS_OUT_OF_RANGE`; `hal_pwm_start` con `PinRef` della riga e duty in ‰ |
| `app/interpreter/svc_meas.c` | servizio `0x0606` |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `square_wave` | riga, frequenza, duty | frequenza reale | `MEAS_OUT_OF_RANGE` |

**Algoritmo**

```mermaid
flowchart LR
    A(["square_wave"]) --> B{"Frequenza possibile?"}
    B -- no --> E(["MEAS_OUT_OF_RANGE"])
    B -- sì --> C["HAL: PWM"] --> D(["Attiva fino allo stop"])
```

**Passi suggeriti.**
1. `generator_square_wave`.
2. Servizio; banco con oscilloscopio.

**Valori.** D9 (fino a 1 MHz).

**Non fare.** DDS (idea futura).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| 10 kHz 30% | — | oscilloscopio 10 kHz, 30% |
| 5 MHz | richiesta | `MEAS_OUT_OF_RANGE` |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].
