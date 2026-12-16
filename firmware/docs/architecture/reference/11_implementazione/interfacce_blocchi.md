---
tipo: architettura
livello: 11
area: []
aggiornato: 2026-12-14
tags: [architettura, firmware, implementazione, interfacce]
---

# 11.2 · Implementazione · Interfacce tra blocchi

[[00_indice|Indice]] · [[moc_implementazione|Cap. 11 · Implementazione]] · Indietro: [[schede_componenti]] · Avanti: [[macchine_a_stati]]

Funzioni che ogni blocco offre agli altri, in pseudocodice. Errori: vedi [[catalogo_errori]]. Nel codice ogni funzione pubblica si chiama `<modulo>_<funzione>` (es. `internal_bus_publish`), restituisce un `ErrorCode` e gira nel contesto del suo blocco ([[contesti_esecuzione]]). Tipi e strutture: [[dati_5_strutture_interne]]. **Validato da Andrea l'11/12/2026** (D65–D68).

| Regola | |
|--------|--|
| Nessuna funzione blocca | le operazioni lunghe partono subito e il risultato risveglia il protothread |
| Errori | codice numerato restituito al chiamante; i gravi anche evento sul bus interno e log |
| Strati | ogni strato chiama solo quello sotto; periferica nuova = nuova famiglia HAL |

## Application

| Blocco | Funzione | Ingressi | Uscite | Errori |
|--------|----------|----------|--------|--------|
| [[interno_7_caricatore\|Gestore programmi]] | `load_begin` · `load_chunk` · `load_end` | dimensione, versioni · indice, dati · — | esito | `PRG_*` |
| | `start` · `stop` · `pause_all` | — | stato | `PRG_*` |
| | `delete` | conferma | stato (Idle) | `PRG_*` |
| | `verify` (interno al modulo) | slot nuovo | valido o errore con posizione | `PRG_VERIFY_FAILED` |
| [[interno_2_scheduler\|Scheduler]] | `make_ready` | protothread | — | — |
| | `wait_time` · `wait_topic` | protothread, ora · topic, timeout | — | — |
| | `wait_operation` · `operation_done` | protothread, operazione, timeout · operazione, esito | — | — |
| [[interno_1_vm\|Interprete]] | `run_turn` | protothread | pronto, in attesa, finito, errore | `VM_*` |
| | `vm_load` · `vm_reset_context` | pacchetto verificato · protothread | contesti pronti | `VM_*` |
| [[interno_17_controllo_debug\|Controllo debug]] | `breakpoint` · `watchpoint` · `remove` | posizione, condizione · topic · id | id | `DBG_*` |
| | `step` · `resume` · `pause` | protothread (solo quello; `pause_all` del Gestore programmi ferma il giro intero) | stato | `DBG_*` |
| [[interno_15_avvio_impostazioni\|Gestore modalità]] | `current_mode` · `request_mode` | — · modalità | modalità | `SYS_*` |

## Middleware

| Blocco | Funzione | Ingressi | Uscite | Errori |
|--------|----------|----------|--------|--------|
| [[interno_9_gestore_righe\|Gestore righe]] | `configure_row` | riga, modo | esito | `ROW_*` |
| | `row_state` · `detach` · `detach_all` | riga · righe · — | stato · — · — | `ROW_*` |
| Gestore LED | `update_leds` | riga, stato | — | — |
| | `show_mode` | modalità, avanzamento | — | — |
| [[interno_6_supervisore_sicurezza\|Supervisore sicurezza]] | `allow_change` | riga, modo | sì / no | `SAF_*` |
| | `recover` · `set_user_limit` | — · valore | esito | `SAF_*` |
| [[interno_13_alimentazione\|Misura alimentazione]] | `last_reading` | uscita | V, I, ora | `PWR_*` |
| Budget alimentazione | `request_quota` · `release_quota` | corrente | concessa / negata | `PWR_*` |
| [[interno_10_misura_generazione\|Misuratore]] | `measure` · `start_continuous` · `stop` | riga, tipo, parametri | valore o topic | `MEAS_*` |
| | `capture` | righe, velocità, durata, trigger | blocchi di campioni | `MEAS_*` |
| Generatore | `set_reference` · `square_wave` · `stop` | riga, valore · riga, frequenza, duty | valore reale | `MEAS_*` |
| [[interno_11_accesso_io\|Accesso I/O]] | `pin_write` · `pin_read` · `pin_voltage` | riga, livello | valore | `IO_*` |
| | `bus_transfer` | bus, indirizzo, byte, quanti ricevere, timeout | byte | `IO_*` |
| | `pulse_send` · `pulse_receive` | riga, sequenza | sequenza | `IO_*` |
| [[interno_8_registro_dispositivi\|Registro dispositivi]] | `build` | topologia, pacchetto | — | `DEV_*` |
| | `locate` · `status` | id logico | locale / scheda, stato | `DEV_*` |
| | `command` | id logico, comando, argomenti | esito | `DEV_*` |
| [[interno_3_bus_interno\|Bus interno]] | `publish` | topic, valore o carico | — | `BUS_*` |
| | `read` · `next_event` | topic · iscritto | valore, ora, qualità · evento | `BUS_*` |
| | `subscribe` · `unsubscribe` | topic, iscritto, filtri | — | `BUS_*` |
| | `declare` · `changed` · `set_source_lost` | numero di rete, tipo, formato, unità, proprietario, periodo atteso, flag · iscritto, numero · scheda | numero locale · sì / no · — | `BUS_*` |
| | `remove_user_topics` | — | — (toglie i topic ≥ `0x0100` e le loro iscrizioni) | — |
| [[interno_5_canale_flow\|Canale Flow]] | `send` | canale (USB, tunnel CAN, in futuro Wi-Fi o BLE), messaggio | — | `COM_*` |
| | `on_receive` | — | messaggio smistato | `COM_*` |
| Codifica messaggi | `encode` · `decode` · `frame` · `unframe` | messaggio · byte | byte · messaggio | `COM_INVALID_MESSAGE` |
| [[interno_4_ponte_can\|Ponte CAN]] | `forward_topic` · `send_tunnel` | topic · scheda, messaggio | — | `CAN_*` |
| [[interno_12_scoperta_topologia\|Scoperta e topologia]] | `list_boards` · `apply_topology` | — · topologia | elenco · differenze | `CAN_*` |
| [[interno_15_avvio_impostazioni\|Impostazioni]] | `read` · `write` · `factory_reset` | chiave · chiave, valore · — | valore · esito | `SYS_*` |
| [[interno_16_aggiornamento_firmware\|Aggiornamento firmware]] | `fw_begin` · `fw_chunk` · `fw_end` | dimensione · indice, dati · — | esito | `FW_*` |
| | `fw_update_board` (master) | scheda destinataria, immagine già ricevuta | esito a fine prova | `FW_*` |
| | `fw_serve_chunk` (master) | offset, quanti byte | pezzo | `FW_*` |
| | `fw_begin_from_can` (destinataria) | file, dimensione, SHA-256 | — (poi chiede i pezzi) | `FW_*` |
| [[interno_14_salute_diagnostica\|Supervisore salute]] | `register_part` · `heartbeat` | nome, tempo massimo · parte | — | — |
| Diagnostica | `log` · `read_black_box` · `info` | livello, sorgente, id, argomenti · — · — | record · info | — |

## HAL (famiglie)

La HAL parla di **righe** (`RowId` 0–15) e di **segnali di controllo** (`SignalId`: `VPORT_SEL`, `VPORT_EN`, `GEN_PWM`, `LED_DATA`, `CURRENT_ALERT`), mai di pin del micro: la traduzione la fa `platform` con le tabelle del BSP. Ogni funzione restituisce un `ErrorCode` (gruppo `HAL_*` di [[catalogo_errori]]).

**Avviso di fine.** Le operazioni lunghe ricevono `done: Completion` = (coda, `operation_id` u16). Alla fine la HAL mette nella coda un `HalCompletion` (`operation_id` u16 · `status` `ErrorCode` · `length` u16) e ritorna subito; non chiama mai codice del chiamante dentro un interrupt.

| Famiglia | Funzione | Ingressi | Uscite |
|----------|----------|----------|--------|
| Pin | `hal_pin_mode` | `RowId`, modo (`INPUT`, `OUTPUT`, `INPUT_PULLUP`) | — |
| | `hal_pin_write` · `hal_pin_read` | `RowId`, livello · `RowId` | — · livello |
| | `hal_signal_write` · `hal_signal_read` | `SignalId`, livello · `SignalId` | — · livello |
| Righe | `hal_row_set_gates` | `RowId`, `GATES_VCC` / `GATES_GND` / `GATES_HIZ`, `done` | — (rifiuta P+N con `HAL_FORBIDDEN`); scrive prima il gate che spegne, poi quello che accende |
| | `hal_row_read_gates` | `RowId`, `done` | stato dei gate riletto dall'espansore |
| | `hal_matrix_connect` | `RowId`, colonna (solo 7), collega / stacca, `done` | — |
| Analogico | `hal_analog_read` | `RowId` | mV (u16), già calibrati |
| | `hal_analog_stream` | `RowId`, frequenza Hz, buffer u16[], quanti, `done` | campioni in mV |
| | `hal_analog_write` | `SignalId` (`GEN_PWM`), mV | — (PWM lenta + filtro RC) |
| Bus | `hal_bus_transfer` | `BusId`, indirizzo u16, tx (byte, quanti), rx (buffer, quanti), `done` | — ; esito: `ERR_OK`, `HAL_NO_ACK`, `HAL_TIMEOUT` (50 ms fissi di sicurezza della HAL) |
| Impulsi | `hal_pulse_send` | `RowId`, elementi u32[], quanti (≤ 256), `done` | — |
| | `hal_pulse_receive` | `RowId`, buffer u32[], massimo, silenzio µs, timeout µs, `done` | quanti in `HalCompletion.length` |
| PWM e cattura | `hal_pwm_start` · `hal_pwm_stop` | `RowId` o `SignalId`, Hz, duty ‰ · id | Hz reali |
| | `hal_capture_edges` | `RowId`, finestra µs, buffer `Edge[]` (ora µs u32 + livello u8), massimo, `done` | quanti |
| Catena LED | `hal_led_strip_write` | colori RGB u8[16][3], `done` | — (16 WS2812 su `LED_DATA`) |
| Comunicazione | `hal_usb_send` | byte, quanti | quanti accettati |
| | `hal_usb_set_receiver` | coda | ogni pezzo arrivato e ogni collegamento/scollegamento va nella coda |
| | `hal_can_send` | id 29 bit, byte (≤ 8), quanti | — ; `HAL_QUEUE_FULL`, `HAL_IO` se bus spento |
| | `hal_can_set_receiver` · `hal_can_state` | coda · — | — · attivo, passivo, spento |
| Radio (futuro) | `hal_radio_enable` · `hal_radio_connect` · `hal_radio_send` · `hal_radio_receive` · `hal_radio_status` | Wi-Fi e BLE | |
| Memoria | `hal_storage_read` · `hal_storage_write` · `hal_storage_erase` | `PartitionId`, offset, byte | — (bloccanti: solo da `comm` o all'avvio) |
| | `hal_kv_get` · `hal_kv_set` · `hal_kv_erase_all` | chiave u16, byte | — |
| | `hal_boot_slot` · `hal_boot_confirm` · `hal_boot_info` | slot, da provare · — · — | — · — · slot attuale, da provare sì/no |
| | `hal_retained` | — | puntatore alla zona che sopravvive al riavvio (4 KB) |
| | `hal_storage_map` | `PartitionId` | la partizione letta come array |
| Servizi di piattaforma | `hal_context_create` | funzione, `ContextId`, gruppo (sistema / utente), priorità, pila | — (la piattaforma sceglie il core del gruppo) |
| | `hal_queue_create` · `hal_queue_send` · `hal_queue_receive` | posti, dimensione · coda, voce · coda, timeout µs | — · `HAL_QUEUE_FULL` · voce o `HAL_TIMEOUT` (blocca solo il contesto, mai un protothread) |
| | `hal_lock_create` · `hal_lock` · `hal_unlock` | — | — |
| | `hal_time_us` | — | u64 µs dall'avvio |
| | `hal_timer_start` | periodo µs, coda | un avviso nella coda a ogni periodo |
| | `hal_big_alloc` | byte | memoria grande (PSRAM), solo all'avvio |
| Sistema | `hal_watchdog_start` · `hal_watchdog_feed` | ms · — | — |
| | `hal_reset_reason` · `hal_restart` | — | `POWER_ON`, `WATCHDOG`, `CRASH`, `COMMAND`, `BROWNOUT` |
| | `hal_interrupt_register` | `RowId` o `SignalId`, fronte, numero di rete del topic | — (la parte immediata scrive l'`IrqEvent` nell'anello) |
| | `hal_cpu_load` · `hal_memory_free` | — | % · byte liberi interni e PSRAM |
| | `hal_irq_set_notify` · `hal_irq_take` · `hal_irq_lost` | coda · — · — | — · un `IrqEvent` (`HAL_EMPTY` se vuoto) · persi |
| | `hal_safety_alert_arm` | coda | all'allarme di corrente `VPORT_EN` basso subito, poi avviso `0xFFFE` |
| | `hal_unique_id` · `hal_board_limits` | — | id unico (MAC) · limiti della scheda dal BSP |

**Firme C esatte**: tabella "File da creare o modificare" del ticket HAL-01 e di ogni ticket che aggiunge una funzione.

`BusId`: `I2C_INTERNAL` (solo `safety`), `I2C_USER`, `SPI_EXP`, `UART_EXP`. `PartitionId`: le partizioni di [[scelte_implementazione#Memoria persistente (flash 4 MB)]].

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D65 · Interfacce tra blocchi: **validate**
- D66 · Nessuna funzione blocca: **operazioni lunghe con risveglio del protothread**
- D67 · Errori: **codici numerati al chiamante; i gravi anche evento e log**
- D68 · Strati: **ogni strato chiama solo quello sotto; periferica nuova = nuova famiglia HAL**

- D93 · Firme della HAL: **righe e segnali invece dei pin; avviso di fine in coda; famiglia Catena LED aggiunta; pausa del giro = `pause_all`**

Registro completo: [[00_indice#Registro delle decisioni|indice]]


## DEV-04 · Estensioni delle interfacce remote (14/12/2026)

Il servizio della VM non cambia. device_registry_submit conserva l'operazione e
produce HalCompletion con risultato/status; command/next_command/reply_from
mantengono token opachi e la stessa FIFO locale. Solo la scheda proprietaria
controlla la tabella comandi del DriverDef. Un errore del driver resta nel suo
catalogo; un timeout remoto diventa DEV_UNREACHABLE, mentre i timeout dei driver
locali mantengono IO_TIMEOUT.

A startup Entry associa device_registry_bind_remote a un risolutore che verifica
UID/nodo/durata della conferma. device_registry_remote_can_init registra il
servizio 201 fuori da Recovery. Il risolutore non entra nella VM e il registro
non dipende dal modulo topologia. set_board_reachable ammette metadati protetti;
Runtime applica gli stati. I lettori vedono subito UNREACHABLE, anche se Runtime
non è attivo.

Il ponte CAN espone richiesta con transfer-id assegnato, scadenza assoluta,
ritentativo immutabile e gestione facoltativa dei duplicati per risposte
conservate. I permessi di risposta hanno una generazione e il timestamp locale
del primo frame: risposte o pulizie vecchie non possono consumare un permesso
nuovo. I callback CAN/observer conservano metadati limitati; ammissione del
comando al driver, stato READY/ERROR e completamento della VM appartengono a
Runtime. Le tabelle di salute sono in PSRAM e usano ordinali di commit a 64 bit.
