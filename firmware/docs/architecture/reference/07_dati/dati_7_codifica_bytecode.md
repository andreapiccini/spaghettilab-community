---
tipo: architettura
livello: 7
area: [esecuzione]
aggiornato: 2026-12-12
tags: [architettura, area/esecuzione, dati, bytecode, codifica, firmware]
---

# 7.7 · Dati · Codifica del bytecode

[[00_indice|Indice]] · [[moc_dati|Cap. 7 · Dati]] · Indietro: [[dati_6_classi_dispositivo]] · Avanti: [[dati_8_servizi]]

Come sono fatti, byte per byte, il pacchetto e le istruzioni di [[dati_1_bytecode]]. Versione `isa` **1.0**, `api_level` **1**. Tutto little-endian (D81).

## Pacchetto

```mermaid
flowchart LR
    H["Intestazione<br/>16 B"] --> D["Indice delle sezioni<br/>8 × 8 B"] --> S0["0 Capitoli"] --> S1["1 Funzioni"] --> S2["2 Costanti"] --> S3["3 Buffer"] --> S4["4 Topic"] --> S5["5 Risorse"] --> S6["6 Comandi driver"] --> S7["7 Codice"]
```

### Intestazione (16 B)

| Offset | Byte | Campo | Valore |
|--------|------|-------|--------|
| 0 | 4 | `magic` | `"SBBP"` |
| 4 | 1 | `isa_major` | 1 |
| 5 | 1 | `isa_minor` | 0 |
| 6 | 2 | `api_level` | 1 |
| 8 | 4 | `total_size` | byte totali, intestazione compresa (max 128 KB) |
| 12 | 4 | `crc32` | CRC-32 dei byte da 16 a `total_size` (verifica rapida all'accensione) |

### Indice delle sezioni (8 voci da 8 B, da offset 16)

| Byte | Campo |
|------|-------|
| 4 | `offset` dall'inizio del pacchetto |
| 2 | `count` numero di voci |
| 2 | `entry_size` byte per voce (per la sezione 7: 1) |

### Voci delle sezioni

| Sezione | Voce | Campi (byte) |
|---------|------|--------------|
| 0 Capitoli | 16 B | `kind` 1 (0 protothread, 1 driver) · `flags` 1 (bit0 = parte all'avvio) · `class_id` 2 (solo driver) · `code_offset` 4 (nella sezione 7) · `code_size` 4 · `first_function` 2 · `n_functions` 2 |
| 1 Funzioni | 8 B | `chapter` 2 · riservato 2 · `offset` 4 (dall'inizio del capitolo) |
| 2 Costanti | 8 B | `type` 1 (0 intero, 1 decimale) · riservato 3 · `value` 4 |
| 3 Buffer | 8 B | `size` 4 · `flags` 1 (bit0 = grande, in PSRAM) · riservato 3 |
| 4 Topic dichiarati | 12 B | `network` 2 · `kind` 1 · `format` 1 · `unit` 2 · `owner_chapter` 2 (0xFFFF = altra scheda o Flow) · `period_ms` 2 · `flags` 1 (bit0 condiviso in rete, bit1 scrivibile da Flow: stessi bit di `Topic.flags`) · `queue_policy` 1 (0 scarta il più vecchio) |
| 5 Risorse | 8 B | `type` 1 (1 riga, 2 bus, 3 iscrizione, 4 periferica impulsi) · `a` 1 · `b` 2 · `chapter` 2 (0xFFFF = tutti) · riservato 2 — riga: `a` = riga, `b` = `RowMode`; bus: `a` = `BusId`, `b` = indirizzo; iscrizione: `b` = numero di rete; impulsi: `a` = riga |
| 6 Comandi driver | 4 B | `chapter` 2 · `command` 2 |
| 7 Codice | 1 B | le istruzioni, un capitolo dopo l'altro |

Valori di `kind`, `format`, `unit`, `RowMode`, `BusId`: [[dati_5_strutture_interne]] e [[dati_9_tabelle_sistema]]. Un capitolo driver si esegue **una volta per dispositivo**: ogni dispositivo ha il suo protothread e legge il suo collegamento con il servizio `binding` ([[dati_8_servizi]]).

## Istruzioni

Ogni istruzione = 1 byte di codice + operandi fissi. Sulla pila ci sono celle da 32 bit **senza etichetta di tipo**: i tipi li controlla la verifica al caricamento (intero, decimale, riferimento a buffer).

| Codice | Istruzione | Operandi | Pila prima → dopo | Note |
|--------|------------|----------|-------------------|------|
| `0x00` | `NOP` | — | — | |
| `0x01` | `PUSH_I8` | i8 | → i | esteso col segno |
| `0x02` | `PUSH_I32` | i32 | → i | |
| `0x03` | `PUSH_F32` | f32 | → f | |
| `0x04` | `PUSH_K` | u16 indice costante | → i o f | tipo dalla costante |
| `0x05` | `DUP` | — | a → a a | |
| `0x06` | `DROP` | — | a → | |
| `0x07` | `SWAP` | — | a b → b a | |
| `0x08` | `PUSH_B` | u16 indice buffer | → buf | riferimento a buffer |
| `0x10` | `LOAD_L` | u8 (0–15) | → v | |
| `0x11` | `STORE_L` | u8 (0–15) | v → | |
| `0x12` | `LOAD_G` | u8 (0–255) | → v | |
| `0x13` | `STORE_G` | u8 (0–255) | v → | |
| `0x20`–`0x25` | `ADD_I` `SUB_I` `MUL_I` `DIV_I` `MOD_I` `NEG_I` | — | i i → i (`NEG_I`: i → i) | complemento a 2, si gira senza errore; `DIV_I` tronca verso zero; `MOD_I` ha il segno del dividendo; divisore 0 → `VM_DIVISION_BY_ZERO` |
| `0x28`–`0x2C` | `ADD_F` `SUB_F` `MUL_F` `DIV_F` `NEG_F` | — | f f → f | IEEE-754: divisione per zero dà infinito, nessun errore |
| `0x2D` | `I2F` | — | i → f | |
| `0x2E` | `F2I` | — | f → i | tronca verso zero; satura ai limiti; NaN → 0 |
| `0x30`–`0x33` | `EQ_I` `NE_I` `LT_I` `LE_I` | — | i i → i | risultato 1 o 0; "maggiore" = `SWAP` + `LT` |
| `0x34`–`0x37` | `EQ_F` `NE_F` `LT_F` `LE_F` | — | f f → i | |
| `0x38`–`0x3D` | `AND` `OR` `XOR` `NOT` `SHL` `SHR` | — | i i → i (`NOT`: i → i) | bit a bit; spostamento modulo 32; `SHR` logico |
| `0x40` | `BUF_GET` | — | buf i → i | un byte, 0–255 |
| `0x41` | `BUF_SET` | — | buf i v → | scrive il byte basso di v |
| `0x42` | `BUF_LEN` | — | buf → i | |
| `0x50` | `JMP` | i16 | — | salto relativo all'istruzione seguente |
| `0x51` | `JZ` | i16 | i → | salta se 0 |
| `0x52` | `JNZ` | i16 | i → | salta se diverso da 0 |
| `0x53` | `CALL` | u16 indice funzione | — | la funzione deve essere dello stesso capitolo; argomenti e risultati passano sulla pila; locali condivisi con il chiamante |
| `0x54` | `RET` | — | — | pila di ritorno vuota = protothread finito |
| `0x55` | `YIELD` | — | — | |
| `0x56` | `HALT` | — | — | |
| `0x60` | `SYSCALL` | u16 id servizio | come da [[dati_8_servizi]] | |

Ogni altro codice non è valido in `isa` 1.0 (`VM_INVALID_CODE`). Pila di ritorno: 8 livelli; oltre, `VM_NESTING`.

## Regole della verifica

| # | Regola | Errore |
|---|--------|--------|
| V1 | `magic`, `isa_major` = 1, `isa_minor` ≤ 0, `api_level` ≤ 1, `crc32` giusto, sezioni dentro `total_size` | `PRG_INCOMPATIBLE` / `PRG_VERIFY_FAILED` |
| V2 | Limiti: capitoli ≤ 32 (protothread + istanze dei driver), codice ≤ 64 KB, buffer veloci ≤ 4 KB, buffer grandi ≤ 768 KB, topic dichiarati ≤ 192 | `PRG_LIMITS` |
| V3 | Ogni istruzione ha codice valido e operandi interi dentro il capitolo | `PRG_VERIFY_FAILED` con posizione |
| V4 | Ogni salto e ogni funzione chiamata restano nel capitolo, su un inizio di istruzione | `PRG_VERIFY_FAILED` |
| V5 | Indici di locali, globali, costanti, buffer, topic, servizi esistono | `PRG_VERIFY_FAILED` |
| V6 | Analisi del flusso: a ogni istruzione la pila **e i 16 locali** hanno la stessa altezza e gli stessi tipi da ogni strada; mai sotto 0, mai sopra 32. Un locale mai scritto è intero (vale 0). Ogni **globale** ha un solo tipo in tutto il pacchetto, fissato dalla prima `STORE_G` che la verifica incontra (capitoli in ordine); un `LOAD_G` di un globale mai scritto è intero | `PRG_VERIFY_FAILED` |
| V7 | Ogni risorsa esiste nel BSP (righe 0–15, bus noti) e il modo è permesso | `PRG_VERIFY_FAILED` |

## Condizioni dei breakpoint

Una condizione ([[dati_10_campi_messaggi#Flow]], `Breakpoint.condition`) è un pezzo di bytecode di al massimo 64 B con queste regole: solo `PUSH_*`, `LOAD_L`, `LOAD_G`, aritmetica, confronti, bit, salti in avanti e `HALT`; niente `STORE_*`, `CALL`, `SYSCALL`, `BUF_SET`. Si esegue su una copia della pila del protothread, al massimo 64 istruzioni; vero se in cima resta un valore diverso da 0. Si verifica alla ricezione (`DBG_INVALID_CONDITION`).

## Decisioni (12/12/2026, valori iniziali rivedibili)

- D86 · Codifica del bytecode: **come nelle tabelle; pila senza etichette di tipo; locali condivisi tra funzioni; pila di ritorno 8**
- D87 · Driver: **un capitolo per classe di driver, un protothread per dispositivo**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
