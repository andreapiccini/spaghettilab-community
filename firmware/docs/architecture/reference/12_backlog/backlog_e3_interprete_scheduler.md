---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-12
tags: [backlog, firmware, implementazione, epic/e3]
---

# 12.4 · Backlog · E3 Interprete e scheduler

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e2_bus_interno]] · Avanti: [[backlog_e4_canale_caricatore]]

> **Milestone:** un programma di prova gira al PC e sulla scheda: più protothread, attese, cessione, trap.

**Prima di questo epic:** [[backlog_e2_bus_interno|E2 Bus interno]]. Ticket: 12 · punti: 39.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 28 | [[backlog_e3_interprete_scheduler#VM-00 · Scrivere l'assembler dei pacchetti di prova\|VM-00]] · Scrivere l'assembler dei pacchetti di prova | task | alta | 3 | FND-02 |
| 29 | [[backlog_e3_interprete_scheduler#VM-01 · Preparare contesto e codice del protothread\|VM-01]] · Preparare contesto e codice del protothread | story | alta | 3 | FND-02 · HAL-02 · VM-00 |
| 30 | [[backlog_e3_interprete_scheduler#VM-02 · Eseguire le istruzioni locali\|VM-02]] · Eseguire le istruzioni locali | story | alta | 5 | VM-01 |
| 31 | [[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno\|VM-03]] · Eseguire un turno | story | alta | 5 | VM-01 · VM-02 |
| 32 | [[backlog_e3_interprete_scheduler#VM-04 · Eseguire salti, chiamate e ritorni\|VM-04]] · Eseguire salti, chiamate e ritorni | story | alta | 3 | VM-03 |
| 33 | [[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL\|VM-05]] · Chiamare i servizi con SYSCALL | story | alta | 5 | VM-03 · BUS-02 |
| 34 | [[backlog_e3_interprete_scheduler#VM-06 · Gestire le trap\|VM-06]] · Gestire le trap | story | alta | 2 | VM-03 · LOG-01 |
| 35 | [[backlog_e3_interprete_scheduler#SCH-01 · Fare il giro dello scheduler\|SCH-01]] · Fare il giro dello scheduler | story | alta | 3 | VM-03 · BUS-04 |
| 36 | [[backlog_e3_interprete_scheduler#SCH-02 · Risvegliare per tempo e per topic\|SCH-02]] · Risvegliare per tempo e per topic | story | alta | 3 | SCH-01 · VM-05 |
| 37 | [[backlog_e3_interprete_scheduler#SCH-03 · Aspettare un'operazione con timeout\|SCH-03]] · Aspettare un'operazione con timeout | story | alta | 2 | SCH-02 |
| 38 | [[backlog_e3_interprete_scheduler#SCH-04 · Eseguire avvia, ferma, pausa e misurare il giro\|SCH-04]] · Eseguire avvia, ferma, pausa e misurare il giro | story | alta | 2 | SCH-01 |
| 39 | [[backlog_e3_interprete_scheduler#VM-07 · Preparare i programmi di prova e il gemello\|VM-07]] · Preparare i programmi di prova e il gemello | task | media | 3 | SCH-02 · VM-06 · VM-00 · CTX-01 |

## Dipendenze

```mermaid
flowchart LR
    VM_00["VM-00"]
    VM_01["VM-01"]
    VM_02["VM-02"]
    VM_03["VM-03"]
    VM_04["VM-04"]
    VM_05["VM-05"]
    VM_06["VM-06"]
    SCH_01["SCH-01"]
    SCH_02["SCH-02"]
    SCH_03["SCH-03"]
    SCH_04["SCH-04"]
    VM_07["VM-07"]
    FND_02 --> VM_00
    FND_02 --> VM_01
    HAL_02 --> VM_01
    VM_00 --> VM_01
    VM_01 --> VM_02
    VM_01 --> VM_03
    VM_02 --> VM_03
    VM_03 --> VM_04
    VM_03 --> VM_05
    BUS_02 --> VM_05
    VM_03 --> VM_06
    LOG_01 --> VM_06
    VM_03 --> SCH_01
    BUS_04 --> SCH_01
    SCH_01 --> SCH_02
    VM_05 --> SCH_02
    SCH_02 --> SCH_03
    SCH_01 --> SCH_04
    SCH_02 --> VM_07
    VM_06 --> VM_07
    VM_00 --> VM_07
    CTX_01 --> VM_07
    BUS_02["BUS-02"]:::fuori
    BUS_04["BUS-04"]:::fuori
    CTX_01["CTX-01"]:::fuori
    FND_02["FND-02"]:::fuori
    HAL_02["HAL-02"]:::fuori
    LOG_01["LOG-01"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## VM-00 · Scrivere l'assembler dei pacchetti di prova

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E3 Interprete e scheduler | alta | 3 | [[backlog_e0_fondamenta#FND-02 · Generare le definizioni condivise con Flow\|FND-02]] | [[backlog_e3_interprete_scheduler#VM-01 · Preparare contesto e codice del protothread\|VM-01]] · [[backlog_e3_interprete_scheduler#VM-07 · Preparare i programmi di prova e il gemello\|VM-07]] · [[backlog_e6_io_dispositivi#DRV-01 · Far girare il primo driver I2C in bytecode\|DRV-01]] |

**Obiettivo.** Da un file di testo si ottiene un pacchetto binario valido; serve a tutti i test dell'interprete, del caricatore e dei driver, finché il compilatore di Flow non c'è.

**Da leggere prima.** [[dati_7_codifica_bytecode#Pacchetto]] · [[dati_7_codifica_bytecode#Istruzioni]] · [[dati_8_servizi#Tabella]]

**Dove.** `tools/asm/` (Python) · pacchetti di prova in `test/programs/`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `definitions/isa.yaml` | una voce per istruzione di [[dati_7_codifica_bytecode#Istruzioni]]: `code` (es. `0x10`), `name` (es. `PUSH_I32`), `operands` (lista di `i8`/`i16`/`u16`/`i32`/`f32`), `pops`, `pushes` |
| `tools/gen/gen_definitions.py` | in più scrive `lib/generated/include/isa.h` (`enum Opcode { OP_<NAME> = <code>, … }` e tabella `OpcodeInfo { uint8_t code; uint8_t operand_bytes; int8_t stack_delta; }` `opcode_table[256]`, voci vuote con `operand_bytes` = 0xFF) e `tools/asm/isa_table.py` (stessa tabella per Python) |
| `tools/asm/asm.py` | `python3 tools/asm/asm.py <in.sbs> -o <out.sbp> [--map <out.map>] [--c-array <nome>]`. Passata 1: legge le righe, raccoglie etichette, capitoli, funzioni, costanti, buffer, topic, risorse, comandi; calcola gli offset. Passata 2: scrive le istruzioni (operandi little-endian; salti = i16 relativo all'istruzione seguente). Poi intestazione + indice + sezioni 0–7 come in [[dati_7_codifica_bytecode#Pacchetto]] e CRC-32 (`zlib.crc32` dei byte da 16 in poi). `--map` scrive righe `offset riga`; `--c-array` scrive un `.h` con `static const uint8_t <nome>[] = {…};` per i test in C. Errore → `file:riga: messaggio` e codice di uscita 1 |
| `tools/asm/disasm.py` | `python3 tools/asm/disasm.py <in.sbp>`: stampa intestazione, sezioni e istruzioni con gli stessi nomi dell'assembler |
| `tools/asm/test_asm.py` | test Python (`python3 -m unittest`) per le righe di accettazione |
| `test/programs/halt.sbs` · `test/programs/counter.sbs` | i primi programmi di prova |
| `test/CMakeLists.txt` | funzione `sbb_test_program(<test> <file.sbs>)`: comando personalizzato che lancia `asm.py --c-array` e mette il `.h` nella cartella di build del test |

**Strutture.**
- Formato del pacchetto e delle istruzioni: [[dati_7_codifica_bytecode]]
- Nomi e id dei servizi: tabella generata da FND-02 ([[dati_8_servizi#Tabella]])

**Funzioni**

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `asm` | file `.sbs` (testo) | pacchetto `.sbp` + mappa posizione → riga | riga e motivo dell'errore |
| `disasm` | pacchetto `.sbp` | testo | — |

**Algoritmo**

```mermaid
flowchart LR
    A(["File .sbs"]) --> B["Leggi righe e direttive"] --> C["1ª passata: etichette e dimensioni"] --> D["2ª passata: codifica, salti relativi"] --> E["Sezioni + intestazione + CRC-32"] --> F(["File .sbp"])
```

**Passi suggeriti.**
1. `isa.yaml` copiando la tabella delle istruzioni; estendi il generatore per `isa.h` e `isa_table.py`.
2. Lettore delle righe: istruzione, `etichetta:`, direttive, commenti `;`.
3. Passata 1 (offset ed etichette), passata 2 (codice).
4. Scrittura delle sezioni, intestazione e CRC-32.
5. `--map`, `--c-array`, `disasm.py`.
6. `sbb_test_program` in `test/CMakeLists.txt` e test.

**Valori.** D86 (codifica) · D87 (driver) · D88 (servizi).

**Non fare.** Compilatore di Flow; ottimizzazioni; verifica completa (la fa la scheda, [[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto|PRG-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| file con il solo `HALT` in un capitolo | `asm` | pacchetto con `magic` "SBBP", 1 capitolo, CRC-32 giusto |
| salto a un'etichetta che non c'è | `asm` | errore con numero di riga |
| programma di prova | `asm` poi `disasm` | stesse istruzioni |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## VM-01 · Preparare contesto e codice del protothread

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E3 Interprete e scheduler | alta | 3 | [[backlog_e0_fondamenta#FND-02 · Generare le definizioni condivise con Flow\|FND-02]] · [[backlog_e1_hal_bsp#HAL-02 · Realizzare la piattaforma simulata al PC\|HAL-02]] · [[backlog_e3_interprete_scheduler#VM-00 · Scrivere l'assembler dei pacchetti di prova\|VM-00]] | [[backlog_e3_interprete_scheduler#VM-02 · Eseguire le istruzioni locali\|VM-02]] · [[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno\|VM-03]] |

**Obiettivo.** L'interprete ha in memoria il codice di un pacchetto già verificato e un contesto per ogni protothread, pronto per eseguire.

**Da leggere prima.** [[dati_7_codifica_bytecode#Pacchetto]] · [[dati_1_bytecode#Limiti]] · [[dati_1_bytecode#Isolamento]] · [[scheduler_1_modello#Stati del protothread]]

**Dove.** `app/interpreter`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/interpreter/include/interpreter.h` | `typedef enum { TURN_READY, TURN_WAITING, TURN_FINISHED, TURN_ERROR } TurnResult;` · `ProtothreadContext` come in [[dati_5_strutture_interne#Contesto del protothread]] (pubblico: lo legge lo scheduler) · `#define MAX_PROTOTHREADS 32` · `ErrorCode interpreter_load(const uint8_t *package, uint32_t size);` (il pacchetto resta dov'è: l'interprete tiene il puntatore) · `ErrorCode interpreter_reset_context(uint8_t pt);` · `ErrorCode interpreter_context(uint8_t pt, ProtothreadContext **context);` · `ErrorCode interpreter_count(uint8_t *count);` · `ErrorCode interpreter_add_instance(uint16_t chapter, uint16_t device, uint8_t *pt);` (per i driver, la usa [[backlog_e6_io_dispositivi#DEV-01 · Costruire il registro dei dispositivi locali\|DEV-01]]) |
| `app/interpreter/interpreter_private.h` | `typedef struct { const uint8_t *base; uint32_t size; const uint8_t *chapters, *functions, *constants, *buffers, *topics, *resources, *commands, *code; uint16_t n_chapters, n_functions, n_constants, n_buffers, n_topics, n_resources, n_commands; } Package;` (puntatori alle sezioni) · `extern Package package; extern ProtothreadContext contexts[MAX_PROTOTHREADS]; extern uint32_t globals[256]; extern uint8_t fast_buffers[4096];` |
| `app/interpreter/interpreter.c` | `interpreter_load`: legge intestazione e indice, riempie `package`; controlla i limiti di [[dati_1_bytecode#Limiti]] (`PRG_LIMITS`); crea un contesto per ogni capitolo protothread con `flags` bit0 (stato `READY` di [[macchine_a_stati]], `pc` = `code_offset`); azzera globali; assegna i buffer: i piccoli in `fast_buffers` uno dopo l'altro, i grandi nella zona grande (per ora un array statico, PSRAM da [[backlog_e8_sistema#HLT-02 · Controllare memoria e carico\|HLT-02]]) |
| `app/interpreter/CMakeLists.txt` | `REQUIRES common generated` |
| `test/interpreter/test_interpreter.c` | test di accettazione con i pacchetti di `test/programs/` (`sbb_test_program`) |

**Strutture.**
- `ProtothreadContext` (~280 B): [[dati_5_strutture_interne#Contesto del protothread]]
- Pacchetto byte per byte: [[dati_7_codifica_bytecode#Pacchetto]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `vm_load` | pacchetto verificato | tabella protothread, globali, buffer pronti | `PRG_LIMITS` |
| `vm_reset_context` | protothread | contesto a inizio capitolo | — |

**Algoritmo**

```mermaid
flowchart LR
    A(["Pacchetto verificato"]) --> B["Leggi intestazione e capitoli"] --> C["Un contesto per protothread<br/>posizione = punto di ingresso"] --> D["Globali a zero, buffer allocati"] --> E(["Pronto"])
```

**Passi suggeriti.**
1. `Package` e lettura di intestazione e indice delle sezioni.
2. Controllo dei limiti.
3. Contesti dei protothread con "parte all'avvio".
4. Globali e buffer.
5. `interpreter_add_instance`, `interpreter_context`, `interpreter_count`.

**Valori.** 32 contesti, pila 32, locali 16, globali 256, buffer veloci 4 KB + grandi fino a 768 KB, codice 64 KB (D82, [[dati_1_bytecode#Limiti]]).

**Non fare.** Verifica del pacchetto ([[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto|PRG-02]]); esecuzione ([[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno|VM-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| pacchetto con 3 protothread | `vm_load` | 3 contesti, posizioni ai punti di ingresso |
| pacchetto con 33 protothread | `vm_load` | `PRG_LIMITS` |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## VM-02 · Eseguire le istruzioni locali

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E3 Interprete e scheduler | alta | 5 | [[backlog_e3_interprete_scheduler#VM-01 · Preparare contesto e codice del protothread\|VM-01]] | [[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno\|VM-03]] |

**Obiettivo.** Tutte le istruzioni di calcolo, variabili, confronti, bit e buffer funzionano e si fermano con errore quando escono dai limiti.

**Da leggere prima.** [[dati_7_codifica_bytecode#Istruzioni]] · [[dati_1_bytecode#Tipi]] · [[interno_1_vm#Istruzione locale]]

**Dove.** `app/interpreter`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/interpreter/interpreter_private.h` | `ErrorCode run_local(ProtothreadContext *ctx, uint8_t code, const uint8_t *operands);` · funzioni in linea `push(ctx, v)` e `pop(ctx, &v)` che restituiscono `VM_STACK` se si esce dai 32 posti |
| `app/interpreter/ops_local.c` | `run_local`: uno `switch` su `code` con un `case` per ogni istruzione locale di [[dati_7_codifica_bytecode#Istruzioni]]; i decimali si leggono e scrivono sulla pila con `memcpy` tra `uint32_t` e `float` (mai cast di puntatori); somma e prodotto interi in `uint32_t` (così il giro oltre il massimo è definito in C) e poi riletti come `int32_t`; `F2I`: NaN → 0, oltre i limiti → `INT32_MAX` / `INT32_MIN`, altrimenti troncato; buffer: indice e lunghezza controllati sulla dimensione del buffer → `VM_OUT_OF_BOUNDS` |
| `test/interpreter/test_ops_local.c` | un test per istruzione e uno per ogni errore; i test chiamano `run_local` su un contesto preparato a mano (non serve un pacchetto) |

**Strutture.**
- Codici, operandi, effetto sulla pila, semantica: [[dati_7_codifica_bytecode#Istruzioni]]
- Codici `VM_*`: [[catalogo_errori]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `run_local_instruction` | contesto, istruzione, operandi | contesto aggiornato | `VM_STACK`, `VM_OUT_OF_BOUNDS`, `VM_DIVISION_BY_ZERO` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Istruzione"]) --> B{"Pila sufficiente?"}
    B -- no --> E(["VM_STACK"])
    B -- sì --> C{"Indice nei limiti?"}
    C -- no --> E2(["VM_OUT_OF_BOUNDS"])
    C -- sì --> D{"Divisione per zero?"}
    D -- sì --> E3(["VM_DIVISION_BY_ZERO"])
    D -- no --> F["Esegui, risultato sulla pila"] --> G(["Avanza"])
```

**Passi suggeriti.**
1. `push` / `pop` e le istruzioni di pila e costanti (`PUSH_*`, `DUP`, `DROP`, `SWAP`).
2. Interi: `ADD_I`, `SUB_I`, `MUL_I`, `DIV_I`, `MOD_I`, `NEG_I` (divisione per zero → `VM_DIVISION_BY_ZERO`; `INT32_MIN / -1` → `INT32_MIN`).
3. Decimali e conversioni `I2F`, `F2I`.
4. Confronti (danno 1 o 0) e bit.
5. `LOAD_L` / `STORE_L` (indice < 16), `LOAD_G` / `STORE_G` (< 256), istruzioni dei buffer.
6. Un test per istruzione.

**Valori.** numeri 32 bit in complemento a 2, si gira senza errore; `DIV_I` tronca verso zero; `F2I` tronca e satura; confronti danno 1 o 0; tempi confrontati per differenza (D86).

**Non fare.** Salti, `CALL`, `RET`, `SYSCALL` ([[backlog_e3_interprete_scheduler#VM-04 · Eseguire salti, chiamate e ritorni|VM-04]], [[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL|VM-05]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| `PUSH_I32 7`, `PUSH_I32 3`, `MOD_I` | esecuzione | pila [1] |
| `PUSH_F32 1.5`, `F2I` | esecuzione | pila [1] |
| `LOAD_L 16` | esecuzione | `VM_OUT_OF_BOUNDS` |
| pila con 32 valori | `DUP` | `VM_STACK` |
| `PUSH_I32 2147483647`, `PUSH_I8 1`, `ADD_I` | esecuzione | pila [−2147483648] |
| `PUSH_F32 -1.7`, `F2I` | esecuzione | pila [−1] |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## VM-03 · Eseguire un turno

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E3 Interprete e scheduler | alta | 5 | [[backlog_e3_interprete_scheduler#VM-01 · Preparare contesto e codice del protothread\|VM-01]] · [[backlog_e3_interprete_scheduler#VM-02 · Eseguire le istruzioni locali\|VM-02]] | [[backlog_e3_interprete_scheduler#VM-04 · Eseguire salti, chiamate e ritorni\|VM-04]] · [[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL\|VM-05]] · [[backlog_e3_interprete_scheduler#VM-06 · Gestire le trap\|VM-06]] · [[backlog_e3_interprete_scheduler#SCH-01 · Fare il giro dello scheduler\|SCH-01]] · [[backlog_e9_debug#DBG-01 · Mettere e togliere breakpoint\|DBG-01]] |

**Obiettivo.** L'interprete esegue un protothread per un turno e restituisce allo scheduler come è finito: pronto, in attesa, finito o errore.

**Da leggere prima.** [[interno_1_vm#Turno di esecuzione]] · [[interno_1_vm#Trap]] · [[scheduler_1_modello#Cosa riporta il controllo allo scheduler]] · [[dati_1_bytecode#Istruzioni del nucleo]] · [[dati_7_codifica_bytecode#Istruzioni]]

**Dove.** `app/interpreter`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/interpreter/include/interpreter.h` | `ErrorCode interpreter_run_turn(uint8_t pt, TurnResult *result);` |
| `app/interpreter/interpreter.c` | `interpreter_run_turn`: azzera `instr_count`; ciclo: legge il codice a `pc`, ricava gli operandi con `opcode_table[code].operand_bytes` (`0xFF` → `VM_INVALID_CODE`), avanza `pc`, poi: istruzione locale → `run_local`; `YIELD` → `TURN_READY`; `HALT` → `TURN_FINISHED`; controllo (`JMP`…`RET`) → `run_control` (stub: `VM_INVALID_CODE` fino a [[backlog_e3_interprete_scheduler#VM-04 · Eseguire salti, chiamate e ritorni\|VM-04]]); `SYSCALL` → `run_service` (stub: `VM_UNKNOWN_SERVICE` fino a [[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL\|VM-05]]). Dopo 1000 istruzioni → `TURN_READY`. Un errore → `error_code`, `error_pc` = posizione dell'istruzione, stato `ERROR`, `TURN_ERROR` |
| `app/interpreter/interpreter_private.h` | `ErrorCode run_control(ProtothreadContext *ctx, uint8_t code, const uint8_t *operands, TurnResult *result);` · `ErrorCode run_service(ProtothreadContext *ctx, uint16_t id, TurnResult *result);` |
| `app/interpreter/ops_control.c` · `services.c` | per ora solo gli stub |
| `test/interpreter/test_interpreter.c` | test di accettazione con pacchetti scritti con l'assembler |

**Strutture.**
- `ProtothreadContext` (posizione, pila, locali, contatore): [[dati_5_strutture_interne#Contesto del protothread]]
- Codici delle istruzioni e loro gruppi: [[dati_1_bytecode#Istruzioni del nucleo]]
- Codici d'errore `VM_*`: [[catalogo_errori]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `run_turn` | protothread | pronto / in attesa / finito / errore | `VM_*`, salvato nel contesto con la posizione |

**Usa, senza riscriverle.** `run_local_instruction` ([[backlog_e3_interprete_scheduler#VM-02 · Eseguire le istruzioni locali|VM-02]]). Per `CALL`/`RET` e `SYSCALL` chiama `run_check` ([[backlog_e3_interprete_scheduler#VM-04 · Eseguire salti, chiamate e ritorni|VM-04]]) e `run_service` ([[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL|VM-05]]): finché non esistono, usa uno stub che risponde "servizio sconosciuto".

**Algoritmo**

```mermaid
flowchart LR
    T(["run_turn"]) --> P["pronto<br/>YIELD o N istruzioni"]
    T --> W["in attesa<br/>servizio che aspetta"]
    T --> F["finito<br/>HALT o RET senza chiamante"]
    T --> E["errore<br/>trap, solo questo protothread"]
```

**Passi suggeriti.**
1. Ciclo con lettura del codice e degli operandi; solo `NOP` e `HALT`.
2. Contatore delle 1000 istruzioni e `YIELD`.
3. `run_local` collegata; errori salvati nel contesto con la posizione.
4. Stub di `run_control` e `run_service`.
5. Test con i programmi di prova.

**Valori.** N = 1000 istruzioni per turno (D10). · i pacchetti dei test si scrivono con l'assembler ([[backlog_e3_interprete_scheduler#VM-00 · Scrivere l'assembler dei pacchetti di prova|VM-00]]).

**Non fare.** Scegliere quale protothread eseguire ([[backlog_e3_interprete_scheduler#SCH-01 · Fare il giro dello scheduler|SCH-01]]), verificare il codice al caricamento ([[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto|PRG-02]]), breakpoint ([[backlog_e9_debug#DBG-01 · Mettere e togliere breakpoint|DBG-01]]), log ed evento della trap ([[backlog_e3_interprete_scheduler#VM-06 · Gestire le trap|VM-06]]: qui basta salvare tipo e posizione).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| 2500 `NOP` poi `HALT` | tre turni | pronto, pronto, finito; posizione giusta dopo ogni turno |
| `PUSH_I8 1`, `YIELD`, `PUSH_I8 2`, `HALT` | due turni | 1° pronto con pila [1]; 2° finito con pila [1, 2] |
| `PUSH_I8 1`, `PUSH_I8 0`, `DIV_I` | un turno | errore `VM_DIVISION_BY_ZERO`, posizione di `DIV_I` |
| byte `0xEE` (codice non valido) | un turno | errore `VM_INVALID_CODE` con posizione |
| due protothread A in errore, B sano | turni alternati | B continua a girare |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## VM-04 · Eseguire salti, chiamate e ritorni

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E3 Interprete e scheduler | alta | 3 | [[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno\|VM-03]] | [[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto\|PRG-02]] |

**Obiettivo.** Salti, `CALL` e `RET` funzionano dentro il capitolo del protothread, con la pila di ritorno separata.

**Da leggere prima.** [[interno_1_vm#Controllo del flusso]] · [[dati_1_bytecode#Isolamento]] · [[dati_7_codifica_bytecode#Istruzioni]]

**Dove.** `app/interpreter`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/interpreter/ops_control.c` | `run_control`: `JMP` (`pc += i16`), `JZ`/`JNZ` (tolgono un valore dalla pila); `CALL u16`: la funzione deve essere del capitolo del protothread (già verificato, [[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto\|PRG-02]]), salva `pc` in `return_stack` (8 posti, oltre → `VM_NESTING`), `pc` = inizio capitolo + `offset` della funzione; `RET`: se `rsp` = 0 → `TURN_FINISHED`, altrimenti riprende `pc` |
| `test/interpreter/test_interpreter.c` | test di accettazione |

**Strutture.**
- Pila di ritorno nel `ProtothreadContext`: [[dati_5_strutture_interne#Contesto del protothread]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `run_check` | contesto, istruzione di controllo | contesto aggiornato, oppure fine | `VM_NESTING` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Salto, CALL o RET"]) --> B{"Tipo"}
    B -- salto --> C{"Condizione vera?"}
    C -- no --> AV["Avanza"]
    C -- sì --> D["Posizione = destinazione fissa"]
    B -- CALL --> F{"Pila di ritorno piena?"}
    F -- sì --> E(["VM_NESTING"])
    F -- no --> G["Salva il ritorno, vai alla funzione"]
    B -- RET --> I{"Pila di ritorno vuota?"}
    I -- sì --> Z(["Fine del protothread"])
    I -- no --> J["Riprendi dal ritorno"]
```

**Passi suggeriti.**
1. `JMP`, `JZ`, `JNZ`.
2. `CALL` con la sezione Funzioni.
3. `RET` e fine del protothread.
4. Test.

**Valori.** salti con operando i16 relativo all'istruzione seguente; `CALL` con u16 = indice nella sezione Funzioni; pila di ritorno 8 livelli; locali condivisi tra le funzioni del protothread (D86).

**Non fare.** Controllare le destinazioni (già verificate da [[backlog_e4_canale_caricatore#PRG-02 · Verificare il pacchetto|PRG-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| ciclo con `JNZ` 10 volte | esecuzione | contatore = 10 |
| `CALL` annidate oltre il limite | esecuzione | `VM_NESTING` |
| `RET` senza chiamante | esecuzione | protothread finito |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## VM-05 · Chiamare i servizi con SYSCALL

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E3 Interprete e scheduler | alta | 5 | [[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno\|VM-03]] · [[backlog_e2_bus_interno#BUS-02 · Consegnare gli eventi con le code degli iscritti\|BUS-02]] | [[backlog_e3_interprete_scheduler#SCH-02 · Risvegliare per tempo e per topic\|SCH-02]] · [[backlog_e6_io_dispositivi#IO-01 · Controllare risorse e righe prima di ogni accesso\|IO-01]] · [[backlog_e6_io_dispositivi#DEV-02 · Mandare comandi ai dispositivi\|DEV-02]] |

**Obiettivo.** `SYSCALL id` trova il servizio nella tabella, controlla le risorse dichiarate, chiama il blocco giusto e, se il servizio deve aspettare, mette il protothread in attesa.

**Da leggere prima.** [[dati_8_servizi]] · [[interno_1_vm#Servizio (`SYSCALL id`)]] · [[dati_1_bytecode#Compatibilità]] · [[scheduler_3_attese#Tipi di attesa]]

**Dove.** `app/interpreter` + tabella generata in `definitions/`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/interpreter/services.c` | `run_service(ctx, id, result)`: cerca `id` in `service_table[]` (generata, [[backlog_e0_fondamenta#FND-02 · Generare le definizioni condivise con Flow\|FND-02]]; ricerca binaria), assente o con livello API più alto di quello del pacchetto → `VM_UNKNOWN_SERVICE`; controlla che sulla pila ci siano `arg_count` valori (`VM_STACK`); poi `switch (id)` che chiama una funzione per servizio, `static ErrorCode svc_<nome>(ProtothreadContext *ctx, TurnResult *result)`. Un servizio che aspetta scrive nel contesto `wait_reason`, `wake_us`, `wait_topic` o `operation_id` e mette `*result = TURN_WAITING`; **l'`operation_id` lo dà l'interprete** (contatore `u16` che cresce, mai 0 e mai con il bit 15 acceso) così una fine arrivata dopo il timeout non risveglia il protothread sbagliato |
| `app/interpreter/svc_time.c` | servizi `0x0000`–`0x0003` di [[dati_8_servizi#Tabella]] (ora, attese) |
| `app/interpreter/svc_bus.c` | servizi `0x0400`–`0x0404` (`set_filter` = `internal_bus_subscribe` con il filtro): chiamano `internal_bus_*`; prima controllano che il topic sia nella sezione Topic o Risorse del pacchetto (`IO_NOT_DECLARED`); proprietario = `OWNER_PROTOTHREAD(pt)` |
| `app/interpreter/svc_buf.c` | servizi `0x0700`–`0x0704` (lettura e scrittura a 16 bit, CRC-8, copia, riempimento) con controllo dei limiti del buffer (`VM_OUT_OF_BOUNDS`) |
| `app/interpreter/CMakeLists.txt` | `REQUIRES` aggiunge `internal_bus platform_services` |
| `test/interpreter/test_services.c` | test di accettazione |

**Strutture.**
- Contratto di ogni servizio: [[dati_8_servizi#Tabella]] e [[dati_8_servizi#Convenzioni]]
- Tabella delle risorse dichiarate: [[dati_5_strutture_interne#Tabella delle risorse]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `run_service` | contesto, id, argomenti dalla pila | risultato sulla pila, oppure attesa | `VM_UNKNOWN_SERVICE`, `IO_NOT_DECLARED` |
| servizi di questo ticket | `0x0000`–`0x0003` (tempo), `0x0400`–`0x0404` (bus interno) | | |

**Algoritmo**

```mermaid
flowchart TB
    A(["SYSCALL id"]) --> B{"id nella tabella e api_level ammesso?"}
    B -- no --> E(["VM_UNKNOWN_SERVICE"])
    B -- sì --> C["Argomenti dalla pila"] --> D{"Risorsa dichiarata?"}
    D -- no --> E2(["IO_NOT_DECLARED"])
    D -- sì --> F["Chiama il blocco"] --> G{"Risultato subito?"}
    G -- sì --> H(["Risultato sulla pila"])
    G -- no --> W(["In attesa: tempo, topic o operazione"])
```

**Passi suggeriti.**
1. `run_service` con la ricerca nella tabella e il controllo di `api_level`.
2. Servizi del tempo (`svc_time.c`).
3. Servizi del bus interno (`svc_bus.c`) con il controllo delle risorse dichiarate.
4. Test. Ogni ticket successivo che aggiunge servizi crea il suo `svc_<famiglia>.c` e una riga nello `switch`.

**Valori.** D50 (famiglia ogni 256) · D14 (una operazione in corso per protothread). · D88 (errori di programma = trap, errori esterni = `status`).

**Non fare.** Servizi delle altre famiglie.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| `SYSCALL time_now` | esecuzione | ora in µs sulla pila |
| `SYSCALL` con id inesistente | esecuzione | `VM_UNKNOWN_SERVICE` |
| `PUSH_I8 10`, `SYSCALL wait_ms` | esecuzione | ritorno in attesa con risveglio = ora + 10 ms |
| publish su un topic non dichiarato nel pacchetto | esecuzione | `IO_NOT_DECLARED` |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## VM-06 · Gestire le trap

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E3 Interprete e scheduler | alta | 2 | [[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno\|VM-03]] · [[backlog_e2_bus_interno#LOG-01 · Scrivere il log minimo\|LOG-01]] | [[backlog_e3_interprete_scheduler#VM-07 · Preparare i programmi di prova e il gemello\|VM-07]] · [[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro\|PRG-03]] |

**Obiettivo.** Quando un protothread sbaglia si ferma solo lui; l'errore va sul bus interno e nel log con tipo e posizione.

**Da leggere prima.** [[interno_1_vm#Trap]] · [[scheduler_1_modello#Regole]] · [[catalogo_errori]] · [[dati_9_tabelle_sistema#Topic di sistema]]

**Dove.** `app/interpreter`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/interpreter/interpreter.c` | funzione privata `static void trap(uint8_t pt, ProtothreadContext *ctx, ErrorCode code, uint32_t pc)`: stato `ERROR`, salva codice e posizione, pubblica l'evento `0x0006` (`protothread_error`: pt u8, 0, codice u16, posizione u32 → 8 byte) con proprietario `interpreter`, scrive `diagnostics_log(LOG_ERROR, SOURCE_INTERPRETER, code, pt, pc)`; `interpreter_run_turn` la chiama per ogni errore |
| `app/interpreter/CMakeLists.txt` | `REQUIRES` aggiunge `diagnostics` |
| `test/interpreter/test_interpreter.c` | iscritto di prova sul topic `0x0006` + lettura del log |

**Strutture.**
- Codici e gravità: [[catalogo_errori]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| trap | contesto, codice | stato errore, evento, log | — |

**Algoritmo**

```mermaid
flowchart LR
    A(["Errore"]) --> B["Ferma solo questo protothread"] --> C["Salva codice e posizione"] --> D["Evento sul bus interno"] --> E["Log"] --> F(["Scheduler: errore"])
```

**Passi suggeriti.**
1. `trap` con evento e log.
2. Tutti i ritorni d'errore di `run_turn` passano da `trap`.
3. Test.

**Valori.** D67 (gravi anche evento e log) · D70 (gravità fissa).

**Non fare.** Ritorno al programma precedente nel tempo di prova ([[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro|PRG-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| protothread 2 divide per zero | trap | evento con pt 2, codice, posizione; record di log |
| altri protothread | turni dopo | girano normalmente |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SCH-01 · Fare il giro dello scheduler

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E3 Interprete e scheduler | alta | 3 | [[backlog_e3_interprete_scheduler#VM-03 · Eseguire un turno\|VM-03]] · [[backlog_e2_bus_interno#BUS-04 · Smistare gli eventi degli interrupt\|BUS-04]] | [[backlog_e3_interprete_scheduler#SCH-02 · Risvegliare per tempo e per topic\|SCH-02]] · [[backlog_e3_interprete_scheduler#SCH-04 · Eseguire avvia, ferma, pausa e misurare il giro\|SCH-04]] |

**Obiettivo.** Lo scheduler gira in un ciclo continuo: smistatore, risvegli, un turno a ogni protothread pronto, a giro.

**Da leggere prima.** [[interno_2_scheduler#Ciclo]] · [[scheduler_2_giro#Ordine nel giro]] · [[scheduler_2_giro#Equità]] · [[scheduler_1_modello#Regole]] · [[contesti_esecuzione]]

**Dove.** `app/scheduler`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/scheduler/include/scheduler.h` | `typedef enum { CMD_START, CMD_STOP, CMD_PAUSE_ALL, CMD_RESUME_ALL, CMD_DEBUG } RuntimeCommandKind;` · `typedef struct { uint8_t kind; uint8_t pt; uint16_t arg; uint32_t value; } RuntimeCommand;` · `ErrorCode scheduler_init(HalQueue *runtime_queue);` · `ErrorCode scheduler_round(void);` · `ErrorCode scheduler_make_ready(uint8_t pt);` · `ErrorCode scheduler_post_command(const RuntimeCommand *command);` (si chiama da altri contesti: usa la coda `runtime_commands`, 8 posti) · `ErrorCode scheduler_next_wake(uint64_t *wake_us);` |
| `app/scheduler/scheduler.c` | `static uint8_t next_pt;` (a giro), coda `runtime_commands`. `scheduler_round`: per ogni protothread a partire da `next_pt`, se `READY` → `interpreter_run_turn`; poi i comandi in coda; poi `health_supervisor_heartbeat(PART_RUNTIME)` (stub finché non c'è [[backlog_e8_sistema#HLT-01 · Sorvegliare le parti e fare un riavvio pulito\|HLT-01]]). Ogni giro fa un turno a **ogni** pronto, uno dopo l'altro |
| `app/entry/contexts.c` | `round_runtime`: `internal_bus_dispatch_irq()`, poi `scheduler_round()`, poi aspetta sulla coda `runtime` con timeout = `scheduler_next_wake` − ora (0 se qualcuno è pronto, massimo 1 ms) |
| `app/scheduler/CMakeLists.txt` | `REQUIRES common interpreter internal_bus platform_services` |
| `test/scheduler/test_scheduler.c` | test di accettazione con pacchetti di prova |

**Strutture.**
- Stati del protothread, tipo `ProtothreadState`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `make_ready` | protothread | — | — |
| giro | — | — | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Inizio giro"]) --> S["Smistatore degli interrupt"] --> R["Risvegli"] --> D{"Qualche pronto?"}
    D -- no --> Z["Dormi fino al prossimo risveglio o evento"] --> A
    D -- sì --> E["Prossimo pronto, dopo l'ultimo servito"] --> F["run_turn"] --> G{"Esito"}
    G -- pronto --> H["Resta pronto"]
    G -- "in attesa" --> I["Registra il motivo"]
    G -- "finito o errore" --> J["Togli dai pronti"]
    H & I & J --> K{"Altri pronti in questo giro?"}
    K -- sì --> E
    K -- no --> L["Segno di vita"] --> A
```

**Passi suggeriti.**
1. Giro a turno su tutti i pronti.
2. `scheduler_round` chiamata in `round_runtime` dopo lo smistatore.
3. Attesa sulla coda di `runtime` con `scheduler_next_wake`.
4. Coda dei comandi (eseguiti a fine giro; per ora solo letti).
5. Segno di vita (stub).

**Valori.** D11 (solo a giro) · D21 (smistatore prima).

**Non fare.** Risvegli per tempo e topic ([[backlog_e3_interprete_scheduler#SCH-02 · Risvegliare per tempo e per topic|SCH-02]]), timeout ([[backlog_e3_interprete_scheduler#SCH-03 · Aspettare un'operazione con timeout|SCH-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| 3 protothread sempre pronti | 300 turni | 100 turni ciascuno |
| protothread in ciclo infinito | giri | gli altri girano lo stesso |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SCH-02 · Risvegliare per tempo e per topic

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E3 Interprete e scheduler | alta | 3 | [[backlog_e3_interprete_scheduler#SCH-01 · Fare il giro dello scheduler\|SCH-01]] · [[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL\|VM-05]] | [[backlog_e3_interprete_scheduler#SCH-03 · Aspettare un'operazione con timeout\|SCH-03]] · [[backlog_e3_interprete_scheduler#VM-07 · Preparare i programmi di prova e il gemello\|VM-07]] |

**Obiettivo.** Un protothread che aspetta un'ora o un evento si risveglia al momento giusto.

**Da leggere prima.** [[interno_2_scheduler#Risvegli]] · [[scheduler_3_attese#Tipi di attesa]] · [[scheduler_3_attese#Risveglio]]

**Dove.** `app/scheduler`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/scheduler/include/scheduler.h` | `void scheduler_on_event(uint8_t subscriber);` (gancio del bus interno) |
| `app/scheduler/scheduler.c` | in `scheduler_init`: `internal_bus_set_wake_hook(scheduler_on_event)`; e per ogni protothread un iscritto `internal_bus_add_subscriber(OWNER_PROTOTHREAD(pt), PROTOTHREAD, NULL, …)` (iscritto n = protothread n). A inizio giro: ogni protothread `WAITING` con `wait_reason` `TIME` (o `TOPIC` con timeout) e `(int64_t)(ora − wake_us) >= 0` → pronto (con `TOPIC`: esito timeout come in [[scheduler_3_attese#Esiti al risveglio]]). `scheduler_on_event(s)`: se il protothread s aspetta quel topic → pronto con l'evento nei risultati. `scheduler_next_wake` = il `wake_us` più vicino |
| `test/scheduler/test_scheduler.c` | test di accettazione con `sim_advance_us` |

**Strutture.**
- Campo `wake` di `ProtothreadContext`: [[dati_5_strutture_interne#Contesto del protothread]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `wait_time` | protothread, ora | — | — |
| `wait_topic` | protothread, topic, timeout | — | — |

**Algoritmo**

```mermaid
flowchart TB
    A(["Per ogni protothread in attesa"]) --> B{"Aspetta un'ora?"}
    B -- sì --> C{"Ora raggiunta?<br/>confronto per differenza"}
    C -- sì --> P["Pronto"]
    B -- no --> D{"Coda non vuota?"}
    D -- sì --> P
    D -- no --> T{"Timeout scaduto?"}
    T -- sì --> P2["Pronto con esito timeout"]
```

**Passi suggeriti.**
1. Iscritto per protothread e gancio del bus interno.
2. Risveglio per tempo con confronto per differenza.
3. Risveglio per topic e timeout del topic.
4. `scheduler_next_wake`.

**Valori.** —

**Non fare.** Attese di operazioni hardware ([[backlog_e3_interprete_scheduler#SCH-03 · Aspettare un'operazione con timeout|SCH-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| attendi 10 ms | ora simulata +9 ms | ancora in attesa |
| attendi 10 ms | ora simulata +10 ms | pronto |
| attesa del topic 400 con timeout 50 ms | evento dopo 20 ms | pronto con l'evento |
| attesa del topic 400 | nessun evento per 50 ms | pronto con esito timeout |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SCH-03 · Aspettare un'operazione con timeout

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E3 Interprete e scheduler | alta | 2 | [[backlog_e3_interprete_scheduler#SCH-02 · Risvegliare per tempo e per topic\|SCH-02]] | [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus\|IO-03]] · [[backlog_e6_io_dispositivi#IO-04 · Inviare e ricevere sequenze di impulsi\|IO-04]] |

**Obiettivo.** Un protothread aspetta la fine di un'operazione (bus, impulsi, misura) e viene risvegliato con l'esito o con il timeout.

**Da leggere prima.** [[scheduler_3_attese#Attesa di un'operazione]] · [[scheduler_3_attese#Esiti al risveglio]]

**Dove.** `app/scheduler`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/scheduler/include/scheduler.h` | `ErrorCode scheduler_operation_done(uint16_t operation_id, ErrorCode status, uint16_t length);` |
| `app/scheduler/scheduler.c` | cerca il protothread con `wait_reason` = `OPERATION` e lo stesso `operation_id`; se non c'è (timeout già scattato) ignora; altrimenti esito in `result` e pronto. A inizio giro, operazione scaduta (`wake_us` passato) → pronto con `HAL_TIMEOUT` e `operation_id` azzerato |
| `app/entry/contexts.c` | l'instradamento di [[backlog_e1_hal_bsp#CTX-01 · Avviare i contesti all'accensione\|CTX-01]] chiama già `scheduler_operation_done` per gli `operation_id` < `0x8000` |
| `test/scheduler/test_scheduler.c` | operazione finta: il test mette a mano una `HalCompletion` nella coda di `runtime` |

**Strutture.**
- Motivo dell'attesa ed esito in `ProtothreadContext`: [[dati_5_strutture_interne#Contesto del protothread]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `wait_operation` | protothread, operazione, timeout | — | — |
| `operation_done` | operazione, esito | — | — |

**Algoritmo**

```mermaid
flowchart LR
    A(["Servizio avvia l'operazione"]) --> B["Protothread in attesa con timeout"]
    C(["Fine dalla HAL"]) --> D["Esito nel contesto"] --> E(["Pronto"])
    B -- "timeout" --> F["Esito timeout"] --> E
```

**Passi suggeriti.**
1. `scheduler_operation_done`.
2. Timeout dell'operazione a inizio giro.
3. Fine arrivata dopo il timeout: ignorata (test apposta).

**Valori.** D14 (una operazione per protothread) · D15 (timeout predefiniti). · `operation_id` u16 dato dall'interprete quando il servizio avvia l'operazione ([[backlog_e3_interprete_scheduler#VM-05 · Chiamare i servizi con SYSCALL|VM-05]]) e salvato nel contesto; chi riceve la `HalCompletion` chiama `scheduler_operation_done`.

**Non fare.** Liberare la risorsa hardware (lo fa chi l'ha presa, [[backlog_e6_io_dispositivi#IO-03 · Fare una transazione su bus|IO-03]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| operazione finita in 5 ms, timeout 100 ms | fine | pronto con esito ok |
| operazione mai finita | 100 ms | pronto con timeout |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## SCH-04 · Eseguire avvia, ferma, pausa e misurare il giro

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E3 Interprete e scheduler | alta | 2 | [[backlog_e3_interprete_scheduler#SCH-01 · Fare il giro dello scheduler\|SCH-01]] | [[backlog_e4_canale_caricatore#PRG-03 · Scambiare programma, provarlo e tornare indietro\|PRG-03]] |

**Obiettivo.** Lo scheduler esegue i comandi avvia, ferma e pausa del giro (`pause_all`) a fine turno e avvisa se un giro dura troppo.

**Da leggere prima.** [[interno_2_scheduler#Comandi da Flow]] · [[scheduler_2_giro#Durata del giro]]

**Dove.** `app/scheduler`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `app/scheduler/scheduler.c` | a fine giro, per ogni `RuntimeCommand` in coda: `CMD_START` → stato `READY` per i capitoli con "parte all'avvio" e per le istanze dei driver; `CMD_STOP` → tutti `STOPPED` e `row_manager_detach_all()` (stub finché non c'è [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga\|ROW-02]]); `CMD_PAUSE_ALL` / `CMD_RESUME_ALL` → nessun turno finché non si riprende. Durata del giro = ora a fine giro − ora a inizio giro; se > 10 ms → `diagnostics_log(LOG_WARNING, SOURCE_SCHEDULER, 0xF004, pt più lento, µs)` |
| `test/scheduler/test_scheduler.c` | test di accettazione (il turno lungo si simula facendo avanzare l'ora dentro un servizio finto) |
| `app/scheduler/CMakeLists.txt` | `REQUIRES` aggiunge `row_manager diagnostics` |

**Strutture.**
- Stati del protothread: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Application]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `start` · `stop` · `pause_all` | — | stato | `PRG_STATE_NOT_ALLOWED` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Comando"]) --> B{"Quale?"}
    B -- start --> C["Protothread di ingresso pronti"]
    B -- stop --> D["Togli tutti dai pronti a fine turno"] --> E["Righe in stato sicuro"]
    B -- pause_all --> F["Sospendi il giro a fine turno"]
```

**Passi suggeriti.**
1. Esecuzione dei comandi a fine giro.
2. Misura della durata e avviso.
3. Stub di `row_manager_detach_all`.

**Valori.** D12 (avviso a 10 ms). · D85 (comandi a fine turno).

**Non fare.** Righe in stato sicuro (le fa [[backlog_e5_righe_sicurezza#ROW-02 · Cambiare il modo di una riga|ROW-02]]; qui si chiama la funzione).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| programma in esecuzione | `stop` | nessun turno dopo il turno in corso |
| un turno lungo 15 ms | fine giro | avviso nel log |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## VM-07 · Preparare i programmi di prova e il gemello

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| task | E3 Interprete e scheduler | media | 3 | [[backlog_e3_interprete_scheduler#SCH-02 · Risvegliare per tempo e per topic\|SCH-02]] · [[backlog_e3_interprete_scheduler#VM-06 · Gestire le trap\|VM-06]] · [[backlog_e3_interprete_scheduler#VM-00 · Scrivere l'assembler dei pacchetti di prova\|VM-00]] · [[backlog_e1_hal_bsp#CTX-01 · Avviare i contesti all'accensione\|CTX-01]] | — |

**Obiettivo.** Un insieme di programmi di prova gira uguale al PC e sulla scheda; al PC è il primo gemello digitale.

**Da leggere prima.** [[verifica_e_fatto]] · [[scheduler_4_esempi]] · [[esempio_temperatura_led]]

**Dove.** `test/programs/` + `platform/sim` + un `main` di prova per la scheda

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `test/programs/counter.sbs` · `test/programs/loop_and_counter.sbs` | i due programmi del ticket |
| `platform/sim/twin_main.c` | eseguibile `backbone_twin` (con `SBB_SIM_THREADS=ON`): legge un `.sbp` dalla riga di comando, `interpreter_load`, `CMD_START`, gira per N secondi e stampa ogni pubblicazione come riga `ora_us topic valore` (iscritto di sistema su tutti i topic dell'utente) |
| `app/entry/demo.c` | compilato solo con l'opzione `SBB_DEMO_PACKAGE=<file.sbs>`: `firmware_start` carica quel pacchetto (incluso come array con `--c-array`), lo avvia e stampa ogni pubblicazione con `printf` nello stesso formato (il banco non può farlo: `platform` non usa mai `app`, regola 4) |
| `CMakePresets.json` | preset `demo`: eredita `board`, `SDKCONFIG_DEFAULTS` = `sdkconfig.defaults;sdkconfig.bench` (console sulla USB), `SBB_DEMO_PACKAGE=test/programs/loop_and_counter.sbs` |
| `tools/compare_runs.py` | legge le due uscite e controlla: stessi valori nello stesso ordine, ore entro ± 1 ms |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#HAL (famiglie)]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| programma di prova | pacchetto scritto a mano | risultati attesi | — |

**Algoritmo**

```mermaid
flowchart LR
    P["Programma di prova"] --> PC["Gemello al PC"] --> R1["Risultati"]
    P --> S["Scheda"] --> R2["Risultati"]
    R1 & R2 --> C{"Uguali?"}
```

**Passi suggeriti.**
1. I due programmi in `.sbs`.
2. `twin_main.c` e il target `backbone_twin` in `platform/sim/CMakeLists.txt`.
3. `demo.c` e preset `demo` per la scheda.
4. `compare_runs.py`; prova al PC e sulla scheda.

**Valori.** —

**Non fare.** Compilatore di Flow. LED e pin (servono [[backlog_e6_io_dispositivi#IO-02 · Leggere e scrivere pin e tensioni|IO-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| "ciclo infinito + contatore" | 10 s al PC | 100 pubblicazioni ± 1, il contatore avanza |
| stesso programma sulla scheda | 10 s | stessa sequenza di valori, ore entro ± 1 ms |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].
