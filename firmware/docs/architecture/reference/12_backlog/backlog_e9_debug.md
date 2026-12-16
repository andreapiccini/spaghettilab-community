---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-12
tags: [backlog, firmware, implementazione, epic/e9]
---

# 12.10 · Backlog · E9 Debug

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e8_sistema]] · Avanti: [[backlog_e10_piu_schede]]

> **Milestone:** breakpoint, passo, watchpoint da Flow.

**Prima di questo epic:** [[backlog_e3_interprete_scheduler|E3 Interprete e scheduler]] · [[backlog_e4_canale_caricatore|E4 Canale Flow e caricatore]]. Ticket: 5 · punti: 12.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 84 | [[backlog_e9_debug#DBG-01 · Mettere e togliere breakpoint\|DBG-01]] · Mettere e togliere breakpoint | story | alta | 3 | VM-03 · COM-02 |
| 85 | [[backlog_e9_debug#DBG-02 · Valutare condizione, conteggio e solo-log\|DBG-02]] · Valutare condizione, conteggio e solo-log | story | media | 3 | DBG-01 |
| 86 | [[backlog_e9_debug#DBG-03 · Fare passo, continua e pausa\|DBG-03]] · Fare passo, continua e pausa | story | alta | 3 | DBG-01 |
| 87 | [[backlog_e9_debug#DBG-04 · Usare i watchpoint\|DBG-04]] · Usare i watchpoint | story | media | 2 | DBG-01 · BUS-03 |
| 88 | [[backlog_e9_debug#DBG-05 · Pulire il debug quando Flow si scollega\|DBG-05]] · Pulire il debug quando Flow si scollega | task | media | 1 | DBG-03 · COM-05 |

## Dipendenze

```mermaid
flowchart LR
    DBG_01["DBG-01"]
    DBG_02["DBG-02"]
    DBG_03["DBG-03"]
    DBG_04["DBG-04"]
    DBG_05["DBG-05"]
    VM_03 --> DBG_01
    COM_02 --> DBG_01
    DBG_01 --> DBG_02
    DBG_01 --> DBG_03
    DBG_01 --> DBG_04
    BUS_03 --> DBG_04
    DBG_03 --> DBG_05
    COM_05 --> DBG_05
    BUS_03["BUS-03"]:::fuori
    COM_02["COM-02"]:::fuori
    COM_05["COM-05"]:::fuori
    VM_03["VM-03"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## DBG-01 · Mettere e togliere breakpoint

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E9 Debug | alta | 3 | [[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno\|VM-03]] · [[backlog_e4_canale_caricatore#COM-02 · Ricevere e smistare i messaggi di Flow\|COM-02]] | [[backlog_e9_debug#DBG-02 · Valutare condizione, conteggio e solo-log\|DBG-02]] · [[backlog_e9_debug#DBG-03 · Fare passo, continua e pausa\|DBG-03]] · [[backlog_e9_debug#DBG-04 · Usare i watchpoint\|DBG-04]] |

**Obiettivo.** Flow mette un breakpoint su un protothread a una posizione; l'interprete lo controlla a ogni istruzione solo quando il debug è attivo.

**Da leggere prima.** [[interno_17_controllo_debug#Breakpoint e watchpoint]] · [[debug_1_modello#Come si indica un punto]] · [[debug_1_modello#Regole]] · [[dati_5_strutture_interne#Breakpoint e watchpoint]] · [[dati_10_campi_messaggi#Messaggi]]

**Dove.** `app/debug_control` + `app/interpreter`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/interpreter/include/interpreter.h` | `Breakpoint` come in [[dati_5_strutture_interne#Breakpoint e watchpoint]] · `typedef void (*DebugHook)(uint8_t pt, uint32_t pc, uint8_t breakpoint_id);` · `ErrorCode interpreter_set_debug_hook(DebugHook hook);` · `ErrorCode interpreter_set_breakpoint(const Breakpoint *bp);` · `ErrorCode interpreter_remove_breakpoint(uint8_t id);` · `ErrorCode interpreter_is_instruction_start(uint8_t pt, uint32_t pc);` |
| `app/interpreter/interpreter.c` | tabella di 16 `Breakpoint` e `debug_active` (vero se ce n'è almeno uno, o un passo, o una pausa). Nel ciclo di `run_turn`: **solo se `debug_active`**, prima di ogni istruzione si confronta `pc` con i breakpoint del protothread; trovato → `hook(pt, pc, id)` e il turno finisce (`TURN_WAITING`, `debug_flags` bit0) |
| `app/debug_control/include/debug_control.h` | `ErrorCode debug_control_init(void);` |
| `app/debug_control/debug_control.c` | gestori `Breakpoint` e `RemoveBreakpoint` (con `flow_channel_register`): posizione che non è inizio di un'istruzione del capitolo → `DBG_INVALID_POSITION`; 17° → `DBG_TOO_MANY`; risposta `Result` con `position` = id. Il gancio manda `StoppedAt` |
| `app/debug_control/CMakeLists.txt` | `REQUIRES common generated interpreter scheduler flow_channel internal_bus diagnostics` |
| `test/debug_control/test_debug_control.c` | test di accettazione; il "nessun costo" si controlla misurando 1 milione di istruzioni con e senza tabella vuota (differenza < 1%) |

**Strutture.**
- Messaggi `Breakpoint`, `RemoveBreakpoint`: [[dati_2_protocollo_flow#Messaggi]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `breakpoint` · `remove` | protothread, posizione · id | id | `DBG_INVALID_POSITION`, `DBG_TOO_MANY` |

**Algoritmo**

```mermaid
flowchart TB
    A(["breakpoint"]) --> B{"Posizione valida nel capitolo?"}
    B -- no --> E(["DBG_INVALID_POSITION"])
    B -- sì --> C["Id e registrazione"] --> OK(["Esito con id"])
```

**Passi suggeriti.**
1. Tabella e controllo nell'interprete, solo con debug attivo.
2. Gancio verso `debug_control` (così l'interprete non dipende da `debug_control`).
3. Gestori dei messaggi e `StoppedAt`.

**Valori.** D19.

**Non fare.** Condizioni ([[backlog_e9_debug#DBG-02 · Valutare condizione, conteggio e solo-log|DBG-02]]), passo ([[backlog_e9_debug#DBG-03 · Fare passo, continua e pausa|DBG-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| posizione fuori capitolo | `breakpoint` | `DBG_INVALID_POSITION` |
| debug spento | esecuzione | nessun costo per istruzione |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## DBG-02 · Valutare condizione, conteggio e solo-log

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E9 Debug | media | 3 | [[backlog_e9_debug#DBG-01 · Mettere e togliere breakpoint\|DBG-01]] | — |

**Obiettivo.** Un breakpoint si ferma solo se la condizione è vera e il conteggio raggiunto; con "solo log" scrive e continua.

**Da leggere prima.** [[interno_17_controllo_debug#Arrivo a un breakpoint]] · [[debug_2_breakpoint#Arrivo a un breakpoint]] · [[debug_3_esempi]] · [[dati_5_strutture_interne#Breakpoint e watchpoint]] · [[dati_10_campi_messaggi#Messaggi]] · [[dati_7_codifica_bytecode#Condizioni dei breakpoint]]

**Dove.** `app/debug_control`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/interpreter/interpreter.c` | `ErrorCode interpreter_eval_condition(uint8_t pt, const uint8_t *code, uint8_t len, int32_t *result);`: esegue la condizione su una pila **separata** di 8 posti, con le sole istruzioni ammesse ([[dati_7_codifica_bytecode#Condizioni dei breakpoint]]), leggendo locali e globali del protothread senza scriverli |
| `app/debug_control/debug_control.c` | alla creazione: la condizione si controlla (istruzioni ammesse, lunghezza ≤ 64) → `DBG_INVALID_CONDITION`. All'arrivo: condizione falsa → continua; `count` < `count_target` → `count++` e continua; `log_only` → `diagnostics_log` con pt e posizione e continua; altrimenti pausa |
| `test/debug_control/test_debug_control.c` | test di accettazione |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| arrivo a un breakpoint | protothread, posizione | continua / pausa / log | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Posizione con breakpoint"]) --> B{"Condizione vera?"}
    B -- no --> C(["Continua"])
    B -- sì --> D{"Conteggio raggiunto?"}
    D -- no --> C
    D -- sì --> F{"Azione"}
    F -- "solo log" --> G["Log"] --> C
    F -- ferma --> H["Pausa"] --> I(["StoppedAt a Flow"])
```

**Passi suggeriti.**
1. `interpreter_eval_condition` con la pila separata.
2. Controllo alla creazione.
3. Conteggio e solo log.

**Valori.** D19 (fermare un protothread non ferma gli altri).

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| condizione x > 10 | x = 5 | nessuna pausa |
| conteggio 3 | terzo passaggio | pausa |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## DBG-03 · Fare passo, continua e pausa

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E9 Debug | alta | 3 | [[backlog_e9_debug#DBG-01 · Mettere e togliere breakpoint\|DBG-01]] | [[backlog_e9_debug#DBG-05 · Pulire il debug quando Flow si scollega\|DBG-05]] |

**Obiettivo.** Da Flow si esegue una istruzione alla volta, si continua, si mette in pausa e si leggono le variabili.

**Da leggere prima.** [[interno_17_controllo_debug#Passo, continua, pausa]] · [[debug_2_breakpoint#Comandi]] · [[debug_1_modello#Stati del debug di un protothread]] · [[dati_5_strutture_interne#Breakpoint e watchpoint]] · [[dati_10_campi_messaggi#Messaggi]]

**Dove.** `app/debug_control`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/debug_control/debug_control.c` | gestori `Step`, `Resume`, `Pause` (con `flow_channel_register`): mettono un `RuntimeCommand` `CMD_DEBUG` (si eseguono in `runtime` a fine giro): `Pause` → `debug_flags` bit0 del pt; `Resume` → lo toglie e `scheduler_make_ready`; `Step` → bit1 "un passo": l'interprete esegue **una** istruzione e richiama il gancio con il motivo "passo". Gestore `ReadVariables` → `Variables` (46) letto con `interpreter_context` (in `runtime`, con un `RuntimeCommand`) |
| `app/interpreter/interpreter.c` | `run_turn` rispetta `debug_flags`: bit0 → non esegue; bit1 → una istruzione poi `hook` |
| `test/debug_control/test_debug_control.c` | test di accettazione |

**Strutture.**
- Messaggi `Step`, `Resume`, `Pause`, `StoppedAt`, `ReadVariables`: [[dati_2_protocollo_flow#Messaggi]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `step` · `resume` · `pause` | protothread | stato | `DBG_*` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Comando"]) --> B{"Quale?"}
    B -- step --> C["Una istruzione"] --> D["Pausa"] --> E(["StoppedAt"])
    B -- resume --> F["Pronto"]
    B -- pause --> G["Pausa a fine istruzione"] --> E
```

**Passi suggeriti.**
1. Pausa e continua.
2. Passo singolo.
3. Lettura delle variabili.

**Valori.** —

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| pt 2 in pausa | `step` | `StoppedAt` posizione + 1 |
| pt 2 in pausa | altri pt | continuano |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## DBG-04 · Usare i watchpoint

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E9 Debug | media | 2 | [[backlog_e9_debug#DBG-01 · Mettere e togliere breakpoint\|DBG-01]] · [[backlog_e2_bus_interno#BUS-03 · Applicare i filtri per iscritto\|BUS-03]] | — |

**Obiettivo.** Un watchpoint osserva un segnale e quando la condizione è vera esegue un'azione: pausa, log o avvio di una cattura.

**Da leggere prima.** [[debug_2_breakpoint#Watchpoint]] · [[debug_3_esempi]] · [[dati_5_strutture_interne#Breakpoint e watchpoint]] · [[dati_10_campi_messaggi#Messaggi]]

**Dove.** `app/debug_control`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/debug_control/debug_control.c` | 8 `Watchpoint`; gestore `Watchpoint`: topic sconosciuto → `BUS_UNKNOWN_TOPIC`; iscritto `SYSTEM_ACTION` al topic; l'azione confronta (`compare` 0 cambia, 1 >, 2 <, 3 =) e se vera: 0 → `RuntimeCommand` `CMD_PAUSE_ALL`; 1 → `diagnostics_log`; 2 → `meter_capture` con i parametri salvati |
| `app/debug_control/CMakeLists.txt` | `REQUIRES` aggiunge `meter` |
| `test/debug_control/test_debug_control.c` | test di accettazione |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `watchpoint` | topic, condizione, azione | id | `BUS_UNKNOWN_TOPIC` |

**Algoritmo**

```mermaid
flowchart LR
    A(["watchpoint"]) --> B["Iscriviti al topic con filtro"] --> C{"Condizione vera?"}
    C -- sì --> D(["Azione"])
```

**Passi suggeriti.**
1. Tabella e gestore.
2. Confronto nell'azione di sistema.
3. Le tre azioni.

**Valori.** —

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| watchpoint temperatura > 30, azione cattura | temperatura 31 | cattura avviata |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## DBG-05 · Pulire il debug quando Flow si scollega

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E9 Debug | media | 1 | [[backlog_e9_debug#DBG-03 · Fare passo, continua e pausa\|DBG-03]] · [[backlog_e4_canale_caricatore#COM-05 · Gestire collegamento e scollegamento di Flow\|COM-05]] | — |

**Obiettivo.** Se Flow si scollega durante il debug si tolgono tutti i breakpoint e il programma riparte.

**Da leggere prima.** [[debug_1_modello#Regole]] · [[canale_1_collegamento#Allo scollegamento]]

**Dove.** `app/debug_control`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/debug_control/debug_control.c` | in `debug_control_init`: `flow_channel_on_link(on_link)`; `on_link(0)` → toglie tutti i breakpoint e i watchpoint, `RuntimeCommand` che toglie `debug_flags` a tutti e li rende pronti |
| `test/debug_control/test_debug_control.c` | pausa a un breakpoint, `sim_usb_connect(0)` |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| allo scollegamento | — | breakpoint tolti, protothread pronti | — |

**Algoritmo**

```mermaid
flowchart LR
    A(["Flow scollegato"]) --> B["Togli breakpoint e watchpoint"] --> C["Pause tolte"] --> D(["Programma riparte"])
```

**Passi suggeriti.**
1. Gancio di scollegamento.
2. Pulizia e ripartenza.

**Valori.** D20.

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| pt in pausa a un breakpoint | USB staccata | dopo 3 s il programma riparte |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].
