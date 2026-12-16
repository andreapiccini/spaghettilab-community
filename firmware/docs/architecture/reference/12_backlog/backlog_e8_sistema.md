---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-12
tags: [backlog, firmware, implementazione, epic/e8]
---

# 12.9 · Backlog · E8 Sistema

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e7_misura_generatore]] · Avanti: [[backlog_e9_debug]]

> **Milestone:** modalità all'avvio, impostazioni, supervisore salute, scatola nera, log a Flow.

**Prima di questo epic:** [[backlog_e4_canale_caricatore|E4 Canale Flow e caricatore]] · [[backlog_e5_righe_sicurezza|E5 Righe, sicurezza, alimentazione, LED]]. Ticket: 9 · punti: 26.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 75 | [[backlog_e8_sistema#SET-01 · Leggere e scrivere le impostazioni\|SET-01]] · Leggere e scrivere le impostazioni | story | alta | 3 | HAL-10 · COM-02 · BUS-02 |
| 76 | [[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio\|SYS-01]] · Scegliere la modalità all'avvio | story | alta | 5 | PRG-05 · LED-02 · SET-01 |
| 77 | [[backlog_e8_sistema#SYS-02 · Controllare l'hardware all'avvio\|SYS-02]] · Controllare l'hardware all'avvio | story | alta | 3 | SYS-01 · PWR-01 · ROW-01 |
| 78 | [[backlog_e8_sistema#HLT-01 · Sorvegliare le parti e fare un riavvio pulito\|HLT-01]] · Sorvegliare le parti e fare un riavvio pulito | story | alta | 3 | HAL-03 · LOG-01 |
| 79 | [[backlog_e8_sistema#SYS-03 · Entrare in modalità sicura dopo crash ripetuti\|SYS-03]] · Entrare in modalità sicura dopo crash ripetuti | story | alta | 2 | SYS-01 · HLT-01 |
| 80 | [[backlog_e8_sistema#HLT-02 · Controllare memoria e carico\|HLT-02]] · Controllare memoria e carico | story | media | 2 | HLT-01 |
| 81 | [[backlog_e8_sistema#LOG-02 · Tenere la scatola nera\|LOG-02]] · Tenere la scatola nera | story | alta | 3 | LOG-01 · HAL-10 |
| 82 | [[backlog_e8_sistema#LOG-03 · Mandare i log a Flow e scegliere i livelli\|LOG-03]] · Mandare i log a Flow e scegliere i livelli | story | media | 2 | LOG-01 · COM-03 |
| 83 | [[backlog_e8_sistema#LOG-04 · Registrare i segnali\|LOG-04]] · Registrare i segnali | story | bassa | 3 | LOG-01 · COM-06 · MEAS-03 |

## Dipendenze

```mermaid
flowchart LR
    SET_01["SET-01"]
    SYS_01["SYS-01"]
    SYS_02["SYS-02"]
    HLT_01["HLT-01"]
    SYS_03["SYS-03"]
    HLT_02["HLT-02"]
    LOG_02["LOG-02"]
    LOG_03["LOG-03"]
    LOG_04["LOG-04"]
    HAL_10 --> SET_01
    COM_02 --> SET_01
    BUS_02 --> SET_01
    PRG_05 --> SYS_01
    LED_02 --> SYS_01
    SET_01 --> SYS_01
    SYS_01 --> SYS_02
    PWR_01 --> SYS_02
    ROW_01 --> SYS_02
    HAL_03 --> HLT_01
    LOG_01 --> HLT_01
    SYS_01 --> SYS_03
    HLT_01 --> SYS_03
    HLT_01 --> HLT_02
    LOG_01 --> LOG_02
    HAL_10 --> LOG_02
    LOG_01 --> LOG_03
    COM_03 --> LOG_03
    LOG_01 --> LOG_04
    COM_06 --> LOG_04
    MEAS_03 --> LOG_04
    BUS_02["BUS-02"]:::fuori
    COM_02["COM-02"]:::fuori
    COM_03["COM-03"]:::fuori
    COM_06["COM-06"]:::fuori
    HAL_03["HAL-03"]:::fuori
    HAL_10["HAL-10"]:::fuori
    LED_02["LED-02"]:::fuori
    LOG_01["LOG-01"]:::fuori
    MEAS_03["MEAS-03"]:::fuori
    PRG_05["PRG-05"]:::fuori
    PWR_01["PWR-01"]:::fuori
    ROW_01["ROW-01"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## SET-01 · Leggere e scrivere le impostazioni

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E8 Sistema | alta | 3 | [[backlog_e1_hal_bsp#HAL-10 · Realizzare la memoria persistente e gli slot\|HAL-10]] · [[backlog_e4_canale_caricatore#COM-02 · Ricevere e smistare i messaggi di Flow\|COM-02]] · [[backlog_e2_bus_interno#BUS-02 · Consegnare gli eventi con le code degli iscritti\|BUS-02]] | [[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio\|SYS-01]] · [[backlog_e10_piu_schede#CAN-01 · Avviare Cyphal con identità e presenza\|CAN-01]] · [[backlog_e10_piu_schede#TOP-02 · Applicare e salvare la topologia\|TOP-02]] |

**Obiettivo.** Flow legge e scrive solo le chiavi ammesse, con tipo e intervallo controllati; il ripristino di fabbrica cancella tutto tranne la calibrazione.

**Da leggere prima.** [[interno_15_avvio_impostazioni#Impostazioni]] · [[interno_15_avvio_impostazioni#Ripristino di fabbrica]] · [[dati_4_salvataggio#Impostazioni]] · [[dati_4_salvataggio#Regole]] · [[dati_9_tabelle_sistema#Chiavi delle impostazioni]]

**Dove.** `middleware/settings`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/settings/include/settings.h` | `ErrorCode settings_init(void);` · `ErrorCode settings_read(uint16_t key, uint8_t *value, uint16_t max, uint16_t *len);` · `ErrorCode settings_write(uint16_t key, const uint8_t *value, uint16_t len, OwnerId who);` · `ErrorCode settings_factory_reset(void);` |
| `middleware/settings/settings.c` | cerca la chiave in `setting_table[]` (generata); `write` da Flow su una chiave con `writer` diverso da Flow → `SYS_KEY_NOT_ALLOWED`; lunghezza sbagliata per il tipo o fuori `min`–`max` → `SYS_INVALID_VALUE`; poi `hal_kv_set` e evento `0x000D` con l'id. `read` di una chiave mai scritta → il predefinito della tabella. `factory_reset`: legge le chiavi `0x0060`–`0x006F`, `hal_kv_erase_all`, le riscrive. Gestori `ReadSetting`, `WriteSetting`, `FactoryReset` registrati con `flow_channel_register` |
| tutti i moduli che leggono una chiave | leggono con `settings_read` (che dà il predefinito) e si iscrivono a `0x000D` come `SYSTEM_ACTION` per rileggerla quando cambia; chi oggi usa `hal_kv_get` per le impostazioni (`power`, `safety_supervisor`, `led_manager`, `row_manager`) passa a `settings_read` in questo ticket |
| `middleware/settings/CMakeLists.txt` | `REQUIRES common generated storage internal_bus flow_channel` |
| `test/settings/test_settings.c` | test di accettazione |
| `CMakeLists.txt` di `power`, `safety_supervisor`, `led_manager`, `row_manager` | `REQUIRES` aggiunge `settings` (`diagnostics` invece resta una foglia e legge la sua chiave con `hal_kv_get`) |

**Strutture.**
- Chiavi: [[dati_4_salvataggio#Impostazioni]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `read` · `write` · `factory_reset` | chiave · chiave, valore · — | valore · esito | `SYS_KEY_NOT_ALLOWED`, `SYS_INVALID_VALUE` |

**Algoritmo**

```mermaid
flowchart TB
    A(["write"]) --> B{"Chiave ammessa?"}
    B -- no --> E(["SYS_KEY_NOT_ALLOWED"])
    B -- sì --> C{"Tipo e intervallo?"}
    C -- no --> E2(["SYS_INVALID_VALUE"])
    C -- sì --> D["Scrivi"] --> F["Avvisa chi la usa"] --> OK(["Conferma"])
```

**Passi suggeriti.**
1. Lettura con predefinito e scrittura con i controlli.
2. Evento `settings_changed`.
3. Ripristino di fabbrica.
4. Gestori dei messaggi.
5. Sostituisci `hal_kv_get` con `settings_read` nei moduli già fatti e aggiungi l'iscrizione a `0x000D`.

**Valori.** —

**Non fare.** Chiavi della radio (E12).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| chiave calibrazione | `write` da Flow | `SYS_KEY_NOT_ALLOWED` |
| luminosità LED 0,1 | `write` | ok, LED aggiornati |
| ripristino | riavvio | chiavi predefinite, calibrazione intatta |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SYS-01 · Scegliere la modalità all'avvio

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E8 Sistema | alta | 5 | [[backlog_e4_canale_caricatore#PRG-05 · Riavviare l'ultimo programma all'accensione\|PRG-05]] · [[backlog_e5_righe_sicurezza#LED-02 · Mostrare la modalità con i LED\|LED-02]] · [[backlog_e8_sistema#SET-01 · Leggere e scrivere le impostazioni\|SET-01]] | [[backlog_e8_sistema#SYS-02 · Controllare l'hardware all'avvio\|SYS-02]] · [[backlog_e8_sistema#SYS-03 · Entrare in modalità sicura dopo crash ripetuti\|SYS-03]] · [[backlog_e11_aggiornamento_firmware#FW-02 · Confermare o tornare indietro al primo avvio\|FW-02]] |

**Obiettivo.** All'accensione il Gestore modalità segue l'ordine di avvio e sceglie Normale, Idle, Sicura o Recupero; poi gestisce i passaggi tra modalità.

**Da leggere prima.** [[interno_15_avvio_impostazioni#Gestore modalità all'avvio]] · [[avvio_1_modalita#Modalità]] · [[avvio_1_modalita#Passaggi]] · [[avvio_1_modalita#Regole]] · [[avvio_2_sequenza#Ordine di avvio]] · [[dati_9_tabelle_sistema#Chiavi delle impostazioni]]

**Dove.** `app/mode_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `lib/common/include/sbb_types.h` | `BoardMode` con i valori di [[macchine_a_stati]] |
| `app/mode_manager/include/mode_manager.h` | `ErrorCode mode_manager_boot(void);` · `ErrorCode mode_manager_current(BoardMode *mode);` · `ErrorCode mode_manager_request(BoardMode mode);` |
| `app/mode_manager/mode_manager.c` | tabella dei passaggi ammessi `static const uint8_t allowed[MODES][MODES]` copiata da [[macchine_a_stati]]; `request`: passaggio non ammesso → `PRG_STATE_NOT_ALLOWED`; ammesso → nuovo stato, `led_manager_show_mode`, pubblica `0x0007`, `diagnostics_log(..., 0xF002, da, a)`. `mode_manager_boot` segue l'ordine di [[avvio_1_modalita]]: chiave `0x0004` vera → Sicura (e la rimette a falso); altrimenti `program_manager_boot` → Normale se un programma parte, Idle se no |
| `app/entry/entry.c` | `firmware_start` chiama `mode_manager_boot()` al posto di `program_manager_boot()` ([[backlog_e4_canale_caricatore#PRG-05 · Riavviare l'ultimo programma all'accensione\|PRG-05]]) |
| `app/mode_manager/CMakeLists.txt` | `REQUIRES common generated program_manager led_manager internal_bus diagnostics storage` |
| `test/mode_manager/test_mode_manager.c` | test di accettazione con la memoria simulata |

**Strutture.**
- `BoardMode`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `current_mode` · `request_mode` | — · modalità | modalità | `SYS_*`, `PRG_STATE_NOT_ALLOWED` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Avvio"]) --> B["Causa del riavvio"] --> C["Sicurezza e misura"] --> D{"Hardware ok?"}
    D -- no --> REC(["Recupero"])
    D -- sì --> E["Impostazioni"] --> F{"Crash ripetuti o richiesta?"}
    F -- sì --> SIC(["Sicura"])
    F -- no --> G["Comunicazione, bus, registro"] --> H{"Programma salvato?"}
    H -- sì --> N(["Normale"])
    H -- no --> I(["Idle"])
```

**Passi suggeriti.**
1. `BoardMode` e tabella dei passaggi.
2. `mode_manager_request` con LED, topic e log.
3. `mode_manager_boot` con la chiave `next_boot_safe`.
4. Chiamata in `firmware_start`; prova sulla scheda con e senza programma salvato.

**Valori.** D73 · D74 · D17.

**Non fare.** Controllo hardware dettagliato ([[backlog_e8_sistema#SYS-02 · Controllare l'hardware all'avvio|SYS-02]]), crash ([[backlog_e8_sistema#SYS-03 · Entrare in modalità sicura dopo crash ripetuti|SYS-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| nessun programma salvato | accensione | Idle, arcobaleno |
| programma salvato | accensione | Normale |
| Attesa | `request_mode` Aggiornamento | ammesso solo come da macchina a stati |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SYS-02 · Controllare l'hardware all'avvio

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E8 Sistema | alta | 3 | [[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio\|SYS-01]] · [[backlog_e5_righe_sicurezza#PWR-01 · Misurare tensione e corrente ogni millisecondo\|PWR-01]] · [[backlog_e5_righe_sicurezza#ROW-01 · Pilotare i gate delle righe in modo sicuro\|ROW-01]] | — |

**Obiettivo.** All'avvio si controlla che espansori, misura V/I e righe rispondano; se no, la scheda va in Recupero con solo canale Flow e diagnostica.

**Da leggere prima.** [[avvio_2_sequenza#Controllo hardware]] · [[avvio_1_modalita#Modalità]] · [[mappa_hardware_backbone#Bus e indirizzi]]

**Dove.** `app/mode_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/mode_manager/mode_manager.c` | `static ErrorCode hardware_check(uint8_t *missing_address);` chiamata da `mode_manager_boot` prima di tutto: per 0x40, 0x20, 0x21, 0x22 una lettura di 1 registro su `BUS_I2C_INTERNAL`. All'avvio i contesti non girano ancora: la si fa direttamente con `hal_bus_transfer` e attesa sulla coda (come l'init di `power`), così la regola "solo `safety` usa il bus interno" vale da quando i contesti partono. Poi `hal_row_read_gates` delle 16 righe: tutte Hi-Z. Un guasto → `diagnostics_log(LOG_ERROR, …, SYS_HARDWARE_CHECK, indirizzo, 0)` e modalità Recupero (in Recupero non si crea il contesto `runtime`) |
| `test/mode_manager/test_mode_manager.c` | espansore 0x22 non aggiunto al bus simulato → Recupero |

**Strutture.**
- Indirizzi: [[mappa_hardware_backbone#Bus e indirizzi]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| controllo hardware | — | ok, oppure elenco dei guasti | `SYS_HARDWARE_CHECK` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Controllo"]) --> B["Espansori 0x20 0x21 0x22"] --> C["Misura V/I 0x40"] --> D["Righe in Hi-Z rilette"] --> E{"Tutto ok?"}
    E -- no --> R(["Recupero + log"])
    E -- sì --> OK(["Avanti"])
```

**Passi suggeriti.**
1. `hardware_check` sui 4 chip.
2. Rilettura dei gate.
3. Recupero senza `runtime`; banco con un espansore scollegato (ponticello tolto).

**Valori.** —

**Non fare.** Calibrazione.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| espansore 0x22 scollegato (simulato) | avvio | Recupero, LED rosso fisso, guasto nel log |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HLT-01 · Sorvegliare le parti e fare un riavvio pulito

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E8 Sistema | alta | 3 | [[backlog_e1_hal_bsp#HAL-03 · Realizzare tempo, watchdog e riavvio sul micro\|HAL-03]] · [[backlog_e2_bus_interno#LOG-01 · Scrivere il log minimo\|LOG-01]] | [[backlog_e8_sistema#SYS-03 · Entrare in modalità sicura dopo crash ripetuti\|SYS-03]] · [[backlog_e8_sistema#HLT-02 · Controllare memoria e carico\|HLT-02]] |

**Obiettivo.** Ogni parte registrata manda un segno di vita; se una tace oltre il tempo, il supervisore scrive la causa e riavvia in modo pulito.

**Da leggere prima.** [[interno_14_salute_diagnostica#Supervisore salute]] · [[interno_14_salute_diagnostica#Riavvio pulito]] · [[log_2_salute#Segni di vita]] · [[dati_9_tabelle_sistema#Tempi massimi dei segni di vita]] · [[contesti_esecuzione]]

**Dove.** `middleware/health_supervisor`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/health_supervisor/include/health_supervisor.h` | `typedef enum { PART_SAFETY, PART_RUNTIME, PART_COMM, PART_CAN, PART_SYSTEM } PartId;` · `ErrorCode health_supervisor_init(void);` · `ErrorCode health_supervisor_register(PartId part, uint32_t max_ms);` · `void health_supervisor_heartbeat(PartId part);` · `ErrorCode health_supervisor_round(void);` |
| `middleware/health_supervisor/health_supervisor.c` | ora dell'ultimo segno di vita per parte; `round` (ogni 100 ms): tutte entro il loro tempo → `hal_watchdog_feed`; una oltre → `diagnostics_black_box_cause(SYS_WATCHDOG, parte)` ([[backlog_e8_sistema#LOG-02 · Tenere la scatola nera\|LOG-02]]; fino ad allora `diagnostics_log`) e `hal_restart()` |
| `app/entry/contexts.c` | ogni `round_<contesto>` chiama `health_supervisor_heartbeat(PART_<contesto>)` a ogni giro; `round_system` chiama `health_supervisor_round()` ogni 10 giri; `firmware_start` registra le 5 parti con i tempi di [[dati_9_tabelle_sistema#Tempi massimi dei segni di vita]] e chiama `hal_watchdog_start(1000)` dal contesto `system` (il watchdog sorveglia il task che lo nutre) |
| `app/scheduler/scheduler.c` | togli lo stub del segno di vita: ora lo manda `contexts.c` |
| `middleware/health_supervisor/CMakeLists.txt` | `REQUIRES common generated system platform_services diagnostics` |
| `test/health_supervisor/test_health_supervisor.c` | parte che non manda segni di vita → `hal_restart` chiamata (al PC `sim_restart` conta i riavvii) |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `register_part` · `heartbeat` | nome, tempo massimo · parte | — | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Ogni periodo"]) --> B["Per ogni parte"] --> C{"Segno di vita in tempo?"}
    C -- no --> F["Causa nella scatola nera"] --> G["Righe in Hi-Z"] --> H["Crash +1"] --> I(["Riavvio"])
    C -- sì --> R["watchdog_feed"]
```

**Passi suggeriti.**
1. Registrazione e segni di vita.
2. Controllo ogni 100 ms e nutrimento del watchdog.
3. Riavvio pulito con la causa.
4. Collegamento in `contexts.c`; banco con un pacchetto che blocca `runtime` (servizio di prova di [[backlog_e8_sistema#SYS-03 · Entrare in modalità sicura dopo crash ripetuti|SYS-03]]).

**Valori.** D13 (watchdog 1 s).

**Non fare.** Scatola nera ([[backlog_e8_sistema#LOG-02 · Tenere la scatola nera|LOG-02]], qui solo la scrittura della causa).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| scheduler bloccato (simulato) | oltre il tempo | riavvio pulito, causa scritta |
| tutte vive | 1 ora | nessun riavvio |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SYS-03 · Entrare in modalità sicura dopo crash ripetuti

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E8 Sistema | alta | 2 | [[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio\|SYS-01]] · [[backlog_e8_sistema#HLT-01 · Sorvegliare le parti e fare un riavvio pulito\|HLT-01]] | — |

**Obiettivo.** Dopo 3 crash di fila la scheda parte in modalità sicura, senza programma utente, finché Flow non conferma.

**Da leggere prima.** [[avvio_1_modalita#Modalità]] · [[avvio_3_esempi]] · [[log_2_salute#Segni di vita]] · [[dati_9_tabelle_sistema#Chiavi delle impostazioni]] · [[dati_10_campi_messaggi#Messaggi]] (`ExitSafeMode` 62)

**Dove.** `app/mode_manager`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/mode_manager/mode_manager.c` | in `mode_manager_boot`, prima di tutto il resto: `hal_reset_reason`; `WATCHDOG` o `CRASH` → `crash_count` (chiave `0x0003`) + 1, altrimenti resta; `crash_count` ≥ 3 → Sicura e `SYS_REPEATED_CRASHES` nel log. Dopo 60 s in Normale (controllato da `mode_manager_round`, chiamata in `round_system` ogni secondo) → `crash_count` = 0. Gestore del messaggio `ExitSafeMode` (registrato con `flow_channel_register`): in Sicura → Attesa e `crash_count` = 0; altrimenti `PRG_STATE_NOT_ALLOWED` |
| `app/mode_manager/include/mode_manager.h` | `ErrorCode mode_manager_round(void);` |
| `test/mode_manager/test_mode_manager.c` | `sim_set_reset_reason(RESET_CRASH)` + `sim_restart` tre volte |
| `app/mode_manager/CMakeLists.txt` | `REQUIRES` aggiunge `flow_channel` |

**Strutture.**
- Contatore crash: [[dati_4_salvataggio#Impostazioni]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| controllo crash | contatore | Sicura o no | `SYS_REPEATED_CRASHES` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Avvio dopo crash"]) --> B["Contatore +1"] --> C{"3 di fila?"}
    C -- sì --> S(["Sicura"])
    C -- no --> N(["Avvio normale"])
    O(["Avvio pulito durato abbastanza"]) --> Z["Contatore = 0"]
```

**Passi suggeriti.**
1. Contatore all'avvio.
2. Azzeramento dopo 60 s.
3. Uscita con `ExitSafeMode`.
4. Banco: pacchetto di prova che fa scattare il watchdog (ciclo senza cessione non basta: serve un servizio di prova `0xFFF0` "blocca" compilato solo nel preset `demo`).

**Valori.** D17 (3 crash).

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| programma che fa crashare la scheda | 3 riavvii | Sicura, rosso pulsante |
| in Sicura | conferma da Flow | Attesa |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## HLT-02 · Controllare memoria e carico

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E8 Sistema | media | 2 | [[backlog_e8_sistema#HLT-01 · Sorvegliare le parti e fare un riavvio pulito\|HLT-01]] | — |

**Obiettivo.** La scheda controlla memoria libera e carico; avvisa all'80% e segnala errore al 95%.

**Da leggere prima.** [[log_2_salute#Diagnostica]] · [[log_2_salute#Soglie]] · [[dati_9_tabelle_sistema#Topic di sistema]]

**Dove.** `middleware/health_supervisor`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/health_supervisor/health_supervisor.c` | ogni 1 s: `hal_memory_free`, `hal_cpu_load`; pubblica `0x000B` e `0x000C` (percentuale usata = 100 − libera × 100 / totale, totale letto all'avvio); oltre 80% → evento `0x000F` con codice di avviso; oltre 95% → evento con `SYS_OUT_OF_MEMORY` e log |
| `middleware/diagnostics/diagnostics.c` · `app/interpreter/interpreter.c` | da qui in poi l'anello del log (64 KB) e i buffer grandi dei programmi si prendono con `hal_big_alloc` all'avvio (PSRAM), non più come array statici |
| `test/health_supervisor/test_health_supervisor.c` | memoria simulata all'85% (funzione `sim_set_memory_free`) |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| controllo risorse | — | evento di avviso o errore | `SYS_OUT_OF_MEMORY` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Periodo"]) --> B["Memoria e carico"] --> C{"> 95%?"}
    C -- sì --> E(["Errore + evento"])
    C -- no --> D{"> 80%?"}
    D -- sì --> W(["Avviso"])
```

**Passi suggeriti.**
1. Misure ogni secondo e topic.
2. Soglie ed eventi.
3. Spostamento del log e dei buffer grandi nella memoria grande.

**Valori.** D59 (80% e 95%).

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| memoria all'85% (simulata) | controllo | avviso |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## LOG-02 · Tenere la scatola nera

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E8 Sistema | alta | 3 | [[backlog_e2_bus_interno#LOG-01 · Scrivere il log minimo\|LOG-01]] · [[backlog_e1_hal_bsp#HAL-10 · Realizzare la memoria persistente e gli slot\|HAL-10]] | — |

**Obiettivo.** Gli ultimi ~200 record restano in una memoria che sopravvive al riavvio; dopo un crash si copiano in persistente e Flow li legge.

**Da leggere prima.** [[log_1_log#Dove va]] · [[log_3_esempi]] · [[dati_4_salvataggio#Dove sta cosa]] · [[scelte_implementazione#Memoria persistente (flash 4 MB)]]

**Dove.** `middleware/diagnostics`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/diagnostics/include/diagnostics.h` | `ErrorCode diagnostics_black_box_cause(ErrorCode cause, int32_t detail);` · `ErrorCode diagnostics_read_black_box(LogRecord *records, uint16_t max, uint16_t *count, ResetReason *reason, uint16_t *boot_count);` |
| `middleware/diagnostics/diagnostics.c` | struttura nella zona di `hal_retained`: `{ uint32_t magic; uint16_t head; uint16_t count; uint16_t boot_count; uint16_t cause; LogRecord records[200]; }` (3,2 KB); `magic` sbagliato all'avvio → zona azzerata. Ogni `diagnostics_log` scrive anche qui. All'init, se `hal_reset_reason` è `WATCHDOG` o `CRASH`: copia della zona nella partizione `blackbox` con `hal_storage_erase` + `hal_storage_write` (si fa all'avvio, mai durante il crash) |
| `middleware/flow_channel/flow_channel.c` | gestore di `ReadBlackBox` → `BlackBox` (37) leggendo con `diagnostics_read_black_box` (il gestore sta qui perché `diagnostics` non dipende da nessuno) |
| `test/diagnostics/test_diagnostics.c` | log, `sim_set_reset_reason(RESET_CRASH)`, `sim_restart`, lettura |

**Strutture.**
- `LogRecord`: [[dati_5_strutture_interne#Record di log]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `read_black_box` | — | record + motivo dell'ultimo riavvio | — |

**Algoritmo**

```mermaid
flowchart LR
    A["Ogni log"] --> B["Copia nella scatola nera"]
    C(["Avvio dopo crash"]) --> D["Copia in persistente"] --> E(["ReadBlackBox da Flow"])
```

**Passi suggeriti.**
1. Zona che sopravvive al riavvio, con `magic`.
2. Doppia scrittura in `diagnostics_log`.
3. Copia nella partizione dopo un crash.
4. Gestore `ReadBlackBox`; banco con un crash provocato.

**Valori.** D58 (~200 record).

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| crash provocato | riavvio + `ReadBlackBox` | ultimi record prima del crash e causa |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## LOG-03 · Mandare i log a Flow e scegliere i livelli

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E8 Sistema | media | 2 | [[backlog_e2_bus_interno#LOG-01 · Scrivere il log minimo\|LOG-01]] · [[backlog_e4_canale_caricatore#COM-03 · Inviare risposte e notifiche con priorità\|COM-03]] | — |

**Obiettivo.** Con Flow collegato i log arrivano a Flow; Flow sceglie il livello per sorgente; i programmi possono scrivere log con il servizio Debug.

**Da leggere prima.** [[log_1_log#Dove va]] · [[log_3_esempi]] · [[dati_2_protocollo_flow#Messaggi]] · [[dati_8_servizi#Tabella]] (`0x0800–0x0801`) · [[dati_9_tabelle_sistema#Messaggi del log]] · [[dati_10_campi_messaggi#Priorità in uscita]]

**Dove.** `middleware/flow_channel` (invio a Flow) · `middleware/diagnostics` (livelli) · `app/interpreter` (servizi)

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/flow_channel/flow_channel.c` | in `flow_channel_round`, se collegato: ogni 100 ms (o a 32 record = 512 B) `diagnostics_read` dall'ultimo indice inviato, messaggio `Log` con i record uno dopo l'altro e `lost` = record persi nell'anello + record saltati perché la coda di uscita era piena; priorità `PRIORITY_LOG`. Gestore `SetLogLevels`: 32 byte → `diagnostics_set_level` per ogni sorgente e `settings_write(0x0030)` |
| `middleware/diagnostics/diagnostics.c` | all'init legge la chiave `0x0030` (se c'è) per i livelli |
| `app/interpreter/svc_log.c` + righe nello `switch` | servizi `0x0800`, `0x0801`: `message_id` fuori `0x8000`–`0xEFFF` → trap `VM_INVALID_ARGUMENT`; sorgente = `0x80 + pt` |
| `test/flow_channel/test_flow_channel.c` | test di accettazione |

**Strutture.**
- Messaggi `Log`, `SetLogLevels`: [[dati_2_protocollo_flow#Messaggi]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `log` (invio) | — | `Log` a gruppi, "persi N" | — |
| servizi `log1` · `log2` (0x0800–0x0801) | livello, message_id 0x8000–0xEFFF, valori | record | — |

**Algoritmo**

```mermaid
flowchart LR
    A["Record"] --> B{"Flow collegato?"}
    B -- sì --> C(["Log a Flow"])
    B -- no --> D["Solo anello"]
```

**Passi suggeriti.**
1. Invio a gruppi in `flow_channel_round`.
2. Livelli da Flow e dalla chiave.
3. Servizi `log1` / `log2`.

**Valori.** —

**Non fare.** Log verso CAN ([[backlog_e10_piu_schede#CAN-02 · Pubblicare i segnali su CAN|CAN-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| livello debug per sorgente "bus" | log debug del bus | arriva a Flow |
| Flow lento | molti log | "persi N" |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## LOG-04 · Registrare i segnali

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E8 Sistema | bassa | 3 | [[backlog_e2_bus_interno#LOG-01 · Scrivere il log minimo\|LOG-01]] · [[backlog_e4_canale_caricatore#COM-06 · Collegare il bus interno a Flow\|COM-06]] · [[backlog_e7_misura_generatore#MEAS-03 · Catturare con trigger e mandare a Flow\|MEAS-03]] | — |

**Obiettivo.** Se abilitato, un registratore salva in memoria esterna l'andamento dei segnali scelti, da scaricare in Flow.

**Da leggere prima.** [[log_1_log#Registratore di segnali]] · [[dati_10_campi_messaggi#Messaggi]] (`Recorder` 60, `ReadRecorder` 61)

**Dove.** `middleware/meter` (ha già la memoria grande e l'invio a blocchi della cattura; in `diagnostics` creerebbe una dipendenza circolare)

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/meter/recorder.c` | all'init `hal_big_alloc(512 KB)`; gestore `Recorder`: `start` → iscritto `SYSTEM_ACTION` a ogni topic di `networks`; l'azione (≤ 100 µs, nel contesto di chi pubblica, lucchetto) scrive un record da 12 B `{ ora_us u32; topic u16; 0 u16; valore 4 B }` in un anello; `duration_s` passato o `start` = falso → si toglie l'iscrizione. Gestore `ReadRecorder` → messaggi `Samples` con `capture_id` `0xFFFF` a pezzi da 512 B (stessa funzione di invio di [[backlog_e7_misura_generatore#MEAS-03 · Catturare con trigger e mandare a Flow\|MEAS-03]]) |
| `middleware/meter/include/meter.h` | nessuna funzione nuova (tutto passa dai messaggi) |
| `test/meter/test_recorder.c` | 3 topic pubblicati per 60 s simulati |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| registratore | segnali, durata | campioni | `SYS_OUT_OF_MEMORY` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Abilita"]) --> B["Iscriviti ai segnali"] --> C["Scrivi in anello 512 KB"] --> D(["Scarica in Flow"])
```

**Passi suggeriti.**
1. Memoria e gestore `Recorder`.
2. Azione di sistema che scrive i record.
3. Scaricamento con `ReadRecorder`.

**Valori.** D58 (512 KB).

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| 3 segnali per 60 s | scarico | tutti i valori in ordine |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].


## Limiti timestamp ricevuti e registratore · 15/12/2026

Il ponte CAN rifiuta origini oltre100ms nel futuro rispetto alla ricezione
ORIGINALE; una coda elaborata tardi non le rende valide. Entro100ms, limite
dell’incertezza dell’istantanea RPC, mantiene l’origine ma degrada GOOD a STALE,
anche per gli Eventi. Non riscrive l’ora del campione. Quattro nuovi casi hanno
riprodotto e corretto il difetto, compresi limiti100000/100001us e wrap16bit.
La compatibilità del dominio di ogni mittente, inclusa l’alias65536ms, resta
un audit separato: questo limite non la dimostra.

Il registratore usa l’osservatore SYSTEM_ACTION già previsto dal bus, con cursore
di pubblicazione64bit e generazione programma32bit completi. Prima poteva
scartare nuovi campioni dopo2^31 pubblicazioni globali o accettare una generazione
con gli stessi16bit finali prima della pulizia Runtime. Il limite iniziale resta
fisso: notifiche nuove fuori ordine vengono conservate. Record12B, Event24B,
anello512KiB e protocollo invariati. Stato statico di controllo192B sia prima
sia dopo: l’allineamento assorbe il cursore più largo.

Passano108/108 prove complete (149,09s),13/13 gruppi UBSan (28,64s), la prova
concorrente recorder_threads (0,34s) e tre compilazioni ESP32. Casi orologio:
17core e24collegamento; registratore13. I salti enormi dei contatori/generazioni
sono provati sul callback effettivo con un adattatore solo test: non simulano
miliardi di pubblicazioni reali. Passa inoltre lo stop automatico per durata
attraverso il wrap dell’ora32bit; il cursore di scaricamento32bit necessita
ancora prove esplicite dei propri limiti. Nessuna certificazione dell’intera
suite concorrente o di tempi fisici. Picco modello2088842/2097152B,8310 liberi,
riserva8192 invariata. Contatore102/106; altri audit e prove sulla scheda aperti.
