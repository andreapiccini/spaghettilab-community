---
tipo: architettura
livello: 11
area: []
aggiornato: 2026-12-12
tags: [architettura, firmware, implementazione, errori]
---

# 11.4 · Implementazione · Catalogo errori

[[00_indice|Indice]] · [[moc_implementazione|Cap. 11 · Implementazione]] · Indietro: [[macchine_a_stati]] · Avanti: [[struttura_progetto]]

Un codice a 16 bit: gruppo nel byte alto, errore nel byte basso. Cresce solo per aggiunta. **Validato da Andrea l'11/12/2026** (D69–D71).

| Regola | |
|--------|--|
| Gravità fissa per codice | informazione, errore, guasto; errore e guasto anche evento sul bus interno e log; il guasto fa intervenire Sicurezza o il Gestore modalità |
| Codici dei driver | gruppi `0x80`–`0xFF`, dichiarati nel descrittore del driver (anche Generico e community) |
| Crescita | solo per aggiunta; un codice pubblicato non cambia mai significato |

| Gruppo | Codici |
|--------|--------|
| `0x01` ROW righe | `0x01xx` |
| `0x02` SAF sicurezza | `0x02xx` |
| `0x03` PWR alimentazione | `0x03xx` |
| `0x04` MEAS misura e generazione | `0x04xx` |
| `0x05` IO accesso hardware | `0x05xx` |
| `0x06` DEV dispositivi | `0x06xx` |
| `0x07` BUS bus interno | `0x07xx` |
| `0x08` VM interprete | `0x08xx` |
| `0x09` PRG pacchetto | `0x09xx` |
| `0x0A` DBG debug | `0x0Axx` |
| `0x0B` COM canale Flow | `0x0Bxx` |
| `0x0C` CAN tra schede | `0x0Cxx` |
| `0x0D` SYS sistema e impostazioni | `0x0Dxx` |
| `0x0E` FW aggiornamento | `0x0Exx` |
| `0x0F` HAL piattaforma | `0x0Fxx` |
| `0x80`–`0xFF` driver | dichiarati nel descrittore del driver |

| Codice | Nome | Chi lo genera | Reazione | Cosa vede Flow |
|--------|------|---------------|----------|----------------|
| `0x0101` | `ROW_UNKNOWN` | [[interno_9_gestore_righe\|Gestore righe]] | rifiuta | errore sulla richiesta |
| `0x0102` | `ROW_FORBIDDEN` | Gestore righe | rifiuta, LED errore | combinazione vietata |
| `0x0103` | `ROW_CHANGE_FAILED` | Gestore righe | riga in Hi-Z, stato guasto | guasto sulla riga |
| `0x0104` | `ROW_LOCKED` | Gestore righe | rifiuta | riga bloccata da Sicurezza |
| `0x0201` | `SAF_OVERCURRENT` | [[interno_6_supervisore_sicurezza\|Supervisore sicurezza]] | stacca e blocca | guasto con valore misurato |
| `0x0202` | `SAF_SHORT_CIRCUIT` | Supervisore sicurezza | stacca subito | guasto con righe coinvolte |
| `0x0203` | `SAF_WARNING` | Supervisore sicurezza | nessuna | avviso |
| `0x0204` | `SAF_RECOVER_REFUSED` | Supervisore sicurezza | resta staccata | causa ancora presente |
| `0x0301` | `PWR_READING_FAILED` | [[interno_13_alimentazione\|Misura alimentazione]] | Sicurezza in prudenza | avviso |
| `0x0302` | `PWR_QUOTA_DENIED` | Budget alimentazione | rifiuta | potenza insufficiente |
| `0x0401` | `MEAS_ROW_NOT_READY` | [[interno_10_misura_generazione\|Misuratore]] | rifiuta | riga non configurata |
| `0x0402` | `MEAS_BUSY` | Misuratore / Generatore | rifiuta | risorsa occupata |
| `0x0403` | `MEAS_OUT_OF_RANGE` | Generatore | rifiuta | valore fuori range |
| `0x0404` | `MEAS_CURRENT_LIMIT` | Generatore | abbassa o ferma l'uscita | corrente stimata oltre ~15 mA sull'interruttore |
| `0x0501` | `IO_NOT_DECLARED` | [[interno_11_accesso_io\|Accesso I/O]] | trap del protothread | errore con posizione |
| `0x0502` | `IO_TIMEOUT` | Accesso I/O | esito al driver | solo se il driver lo riporta |
| `0x0503` | `IO_SEQUENCE_TOO_LONG` | Accesso I/O | rifiuta | errore con posizione |
| `0x0504` | `IO_ROW_MODE` | Accesso I/O | trap del protothread | riga non nel modo richiesto dal servizio |
| `0x0505` | `IO_NO_ACK` | Accesso I/O | esito al driver | nessuna risposta dal dispositivo sul bus |
| `0x0506` | `IO_BUSY` | Accesso I/O | interno: il protothread aspetta la risorsa e la `SYSCALL` si ripete | — |
| `0x0601` | `DEV_UNKNOWN` | [[interno_8_registro_dispositivi\|Registro dispositivi]] | rifiuta | dispositivo non in topologia |
| `0x0602` | `DEV_UNREACHABLE` | Registro dispositivi | stato non raggiungibile | dispositivo grigio |
| `0x0603` | `DEV_DRIVER_ERROR` | Registro dispositivi | ritentativi, poi errore | errore del dispositivo |
| `0x0604` | `DEV_COMMAND_REJECTED` | Registro dispositivi | errore al chiamante | il driver non accetta quel comando (il firmware non conosce le classi) |
| `0x0605` | `DEV_NO_COMMAND` | Registro dispositivi | interno: il driver aspetta un comando | — |
| `0x0701` | `BUS_QUEUE_FULL` | [[interno_3_bus_interno\|Bus interno]] | persi +1, log | contatore persi |
| `0x0702` | `BUS_UNKNOWN_TOPIC` | Bus interno | rifiuta | errore |
| `0x0703` | `BUS_TABLE_FULL` | Bus interno | rifiuta | troppi segnali (256) |
| `0x0704` | `BUS_ALREADY_DECLARED` | Bus interno | rifiuta | numero di rete già usato |
| `0x0705` | `BUS_NOT_OWNER` | Bus interno | rifiuta, log | pubblicazione da chi non è proprietario |
| `0x0706` | `BUS_INVALID_FILTER` | Bus interno | rifiuta | filtro non valido |
| `0x0707` | `BUS_TOO_MANY_SUBSCRIPTIONS` | Bus interno | rifiuta | iscrizioni esaurite (256, Flow 64) |
| `0x0708` | `BUS_EMPTY` | Bus interno | esito | nessun evento in coda |
| `0x0801` | `VM_INVALID_CODE` | [[interno_1_vm\|Interprete]] | trap | errore con posizione |
| `0x0802` | `VM_STACK` | Interprete | trap | errore con posizione |
| `0x0803` | `VM_OUT_OF_BOUNDS` | Interprete | trap | errore con posizione |
| `0x0804` | `VM_DIVISION_BY_ZERO` | Interprete | trap | errore con posizione |
| `0x0805` | `VM_NESTING` | Interprete | trap | errore con posizione |
| `0x0806` | `VM_UNKNOWN_SERVICE` | Interprete | trap | errore con posizione |
| `0x0807` | `VM_INVALID_ARGUMENT` | Interprete | trap | argomento di un servizio fuori dall'intervallo ammesso (es. `message_id` di `log1`) |
| `0x0901` | `PRG_TOO_LARGE` | [[interno_7_caricatore\|Gestore programmi]] | rifiuta | motivo |
| `0x0902` | `PRG_INCOMPATIBLE` | Gestore programmi | rifiuta | proposta di aggiornare il firmware |
| `0x0903` | `PRG_INTEGRITY` | Gestore programmi | rifiuta | ripetere l'invio |
| `0x0904` | `PRG_VERIFY_FAILED` | Gestore programmi | rifiuta | errore con posizione |
| `0x0905` | `PRG_TRIAL_FAILED` | Gestore programmi | torna allo slot precedente | errore e ritorno |
| `0x0906` | `PRG_STATE_NOT_ALLOWED` | Gestore programmi | rifiuta | eliminazione o caricamento durante un aggiornamento firmware o un caricamento in corso |
| `0x0907` | `PRG_LIMITS` | Gestore programmi | rifiuta | troppi protothread, buffer o topic |
| `0x0A01` | `DBG_INVALID_POSITION` | [[interno_17_controllo_debug\|Controllo debug]] | rifiuta | errore |
| `0x0A02` | `DBG_TOO_MANY` | Controllo debug | rifiuta | breakpoint (16) o watchpoint (8) esauriti |
| `0x0A03` | `DBG_INVALID_CONDITION` | Controllo debug | rifiuta | condizione non valida |
| `0x0B01` | `COM_INVALID_MESSAGE` | [[interno_5_canale_flow\|Canale Flow]] | scarta | ripetere |
| `0x0B02` | `COM_MISSING_CHUNK` | Canale Flow | chiede il pezzo | — |
| `0x0B03` | `COM_INTEGRITY` | Canale Flow | scarta | CRC del pacchetto errato |
| `0x0B04` | `COM_QUEUE_FULL` | Canale Flow | persi +1 | notifiche perse |
| `0x0B05` | `COM_UNKNOWN_BOARD` | Canale Flow | rifiuta | scheda destinataria non presente |
| `0x0B06` | `COM_UNKNOWN_MESSAGE` | Canale Flow | rifiuta | messaggio che questa scheda non gestisce (ancora) |
| `0x0C01` | `CAN_BOARD_LOST` | [[interno_4_ponte_can\|Ponte CAN]] | topic vecchi, dispositivi non raggiungibili | scheda mancante |
| `0x0C02` | `CAN_QUEUE_FULL` | Ponte CAN | persi +1 | contatore persi |
| `0x0C03` | `CAN_TOPOLOGY_MISMATCH` | [[interno_12_scoperta_topologia\|Scoperta e topologia]] | segna le differenze | elenco differenze |
| `0x0C04` | `CAN_NODE_CONFLICT` | Ponte CAN | cambia numero di nodo | avviso |
| `0x0D01` | `SYS_KEY_NOT_ALLOWED` | [[interno_15_avvio_impostazioni\|Impostazioni]] | rifiuta | errore |
| `0x0D02` | `SYS_INVALID_VALUE` | Impostazioni | rifiuta | errore |
| `0x0D03` | `SYS_OUT_OF_MEMORY` | Impostazioni | rifiuta | errore di memoria |
| `0x0D04` | `SYS_WATCHDOG` | [[interno_14_salute_diagnostica\|Supervisore salute]] | riavvio pulito | scatola nera al riavvio |
| `0x0D05` | `SYS_REPEATED_CRASHES` | Gestore modalità | modalità sicura | scheda in modalità sicura |
| `0x0D06` | `SYS_HARDWARE_CHECK` | Gestore modalità | modalità Recupero | elenco dei chip che non rispondono |
| `0x0E01` | `FW_INVALID_IMAGE` | [[interno_16_aggiornamento_firmware\|Aggiornamento firmware]] | rifiuta | errore |
| `0x0E02` | `FW_BOOT_FAILED` | Aggiornamento firmware | torna alla versione precedente | errore al riavvio |
| `0x0E03` | `FW_TRANSFER_INTERRUPTED` | Aggiornamento firmware (destinataria via CAN) | annulla, resta il firmware vecchio | errore per quella scheda |
| `0x0E04` | `FW_HARDWARE_MISMATCH` | Aggiornamento firmware | rifiuta | immagine per un altro hardware |
| `0x0F01` | `HAL_UNKNOWN_ID` | HAL | rifiuta | riga, bus o segnale inesistente |
| `0x0F02` | `HAL_BUSY` | HAL | rifiuta | periferica occupata |
| `0x0F03` | `HAL_NO_ACK` | HAL | esito | nessuna risposta sul bus |
| `0x0F04` | `HAL_TIMEOUT` | HAL | esito | operazione non finita in tempo |
| `0x0F05` | `HAL_INVALID_PARAM` | HAL | rifiuta | parametro fuori intervallo (frequenza, lunghezza) |
| `0x0F06` | `HAL_FORBIDDEN` | HAL | rifiuta | combinazione di gate vietata |
| `0x0F07` | `HAL_QUEUE_FULL` | HAL | rifiuta | coda piena |
| `0x0F08` | `HAL_IO` | HAL | esito | errore hardware (CAN spento, scrittura in memoria fallita) |
| `0x0F09` | `HAL_EMPTY` | HAL | esito | niente da leggere (anello degli interrupt vuoto) |
| `0x0F0A` | `HAL_NOT_SUPPORTED` | HAL | rifiuta | funzione non ancora realizzata su questa piattaforma (radio) |

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D69 · Catalogo errori: **validato, con FW_TRANSFER_INTERRUPTED e FW_HARDWARE_MISMATCH**
- D70 · Gravità: **fissa per codice su tre livelli; errore e guasto anche evento e log**
- D71 · Codici dei driver: **gruppi 0x80–0xFF dichiarati nel descrittore**

Registro completo: [[00_indice#Registro delle decisioni|indice]]
