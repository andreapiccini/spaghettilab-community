---
tipo: architettura
livello: 0
area: []
aggiornato: 2026-12-12
tags: [guida, glossario]
---

# 0.2 · Glossario

[[00_indice|Indice]] · Indietro: [[principi_e_decisioni]] · Avanti: [[moc_strati]]

| Termine | Significato | Dove |
|---------|-------------|------|
| Application | Strato che decide cosa fare; parla solo col Middleware | [[strati_firmware]] (→ cap. 1) |
| Middleware | Servizi riusabili e dispositivi astratti; parla solo con la HAL | [[strati_firmware]] (→ cap. 1) · [[blocchi_software]] (→ cap. 4) |
| HAL | Interfaccia unica verso il basso: primitive hardware e servizi di piattaforma | [[strati_firmware]] (→ cap. 1) |
| BSP / Platform | Implementa la HAL su questa scheda e questo micro | [[strati_firmware]] (→ cap. 1) |
| MCU SDK | Software del produttore del micro | [[strati_firmware]] (→ cap. 1) |
| Riga | Una fila della breadboard che la scheda collega a VCC, GND, ingresso o lascia libera | [[flussi_1_righe]] (→ cap. 5) |
| Hi-Z | Riga scollegata (alta impedenza) | [[flussi_1_righe]] (→ cap. 5) |
| Rete di righe | Gruppo di righe collegate insieme | [[interno_9_gestore_righe]] (→ cap. 8) |
| Pacchetto | Programma utente + driver mandati da Flow in un unico file | [[dati_1_bytecode]] (→ cap. 7) |
| Bytecode | Istruzioni eseguite dall'interprete | [[dati_1_bytecode]] (→ cap. 7) |
| Interprete (VM) | Esegue il bytecode, un protothread alla volta | [[interno_1_vm]] (→ cap. 8) |
| Protothread | Piccolo flusso di esecuzione del programma o di un driver | [[interno_2_scheduler]] (→ cap. 8) |
| Turno | Esecuzione di un protothread fino a N istruzioni o a un'attesa | [[interno_1_vm]] (→ cap. 8) |
| Scheduler | Dà il turno ai protothread pronti, a ciclo continuo | [[interno_2_scheduler]] (→ cap. 8) |
| `SYSCALL` | Istruzione che usa un servizio del firmware | [[dati_1_bytecode]] (→ cap. 7) |
| Servizio | Funzione del firmware chiamabile dal bytecode (tempo, pin, bus, impulsi…) | [[dati_1_bytecode]] (→ cap. 7) |
| Sequenza di impulsi | Lista di livello + durata eseguita da una periferica | [[interno_11_accesso_io]] (→ cap. 8) |
| Classe di dispositivo | Contratto: cosa espone un tipo di dispositivo | [[dati_6_classi_dispositivo]] (→ cap. 7) |
| Catalogo delle classi | File versionato in Flow con tutte le classi; il firmware ne riceve solo numeri e descrittori | [[dati_6_classi_dispositivo]] (→ cap. 7) |
| Generico | Classe per i dispositivi che non rientrano in nessuna: il driver dichiara le sue grandezze | [[dati_6_classi_dispositivo]] (→ cap. 7) |
| Promozione | Passaggio da driver Generico a nuova classe del catalogo | [[dati_6_classi_dispositivo]] (→ cap. 7) |
| Driver | Bytecode che realizza una classe per un sensore preciso | [[dati_6_classi_dispositivo]] (→ cap. 7) |
| Registro dispositivi | Sa dove sta ogni dispositivo e il suo stato | [[interno_8_registro_dispositivi]] (→ cap. 8) |
| Topologia | Elenco di schede e dispositivi mandato da Flow | [[interno_12_scoperta_topologia]] (→ cap. 8) |
| Bus interno | Publish/subscribe per valori ed eventi, stile signal/slot | [[interno_3_bus_interno]] (→ cap. 8) |
| Topic | Un valore o un evento sul bus interno | [[dati_5_strutture_interne]] (→ cap. 7) |
| Iscritto | Chi riceve un topic: protothread, driver, azione di sistema | [[interno_3_bus_interno]] (→ cap. 8) |
| Segnale | Un topic visto dal lato di chi lo genera e lo usa: valore o evento | [[segnali_1_modello]] (→ cap. 9) |
| Proprietario | L'unico che può pubblicare un segnale | [[segnali_1_modello]] (→ cap. 9) |
| Smistatore | Parte del bus interno che consegna un segnale agli iscritti | [[segnali_2_consegna]] (→ cap. 9) |
| Ruolo del segnale | Locale, pubblicato (va su CAN) o ricevuto (arriva da CAN) | [[segnali_3_ponte_can]] (→ cap. 9) |
| Numero di rete | Identità di un segnale uguale su tutte le schede | [[segnali_1_modello]] (→ cap. 9) |
| Cessione | Il protothread lascia la VM: da solo o dopo N istruzioni | [[scheduler_1_modello]] (→ cap. 9) |
| Giro | Un ciclo completo dello scheduler: smistamento, risvegli, turni | [[scheduler_2_giro]] (→ cap. 9) |
| Tempo di prova | Periodo dopo l'avvio di un nuovo programma in cui un errore riporta al precedente | [[caricatore_2_cambio]] (→ cap. 9) |
| Avviso / Intervento | Le due soglie della sicurezza: la prima avvisa, la seconda stacca | [[sicurezza_1_modello]] (→ cap. 9) |
| Qualità | Buona, vecchia o non raggiungibile | [[interno_3_bus_interno]] (→ cap. 8) |
| Ponte CAN | Collega il bus interno alle altre schede | [[interno_4_ponte_can]] (→ cap. 8) |
| Standard della scheda | Protocolli e formati noti adottati verso l'esterno (Protocol Buffers, COBS, Cyphal, Qwiic…) | [[standard_scheda]] (→ cap. 10) |
| Cyphal | Protocollo publish/subscribe su CAN scelto tra le schede | [[standard_scheda]] (→ cap. 10) · [[dati_3_protocollo_can]] (→ cap. 7) |
| Protocol Buffers + COBS | Formato dei messaggi e delimitazione dei pacchetti tra Flow e scheda | [[standard_scheda]] (→ cap. 10) · [[dati_2_protocollo_flow]] (→ cap. 7) |
| Tunnel | Messaggio di Flow che viaggia su CAN verso un'altra scheda | [[dati_3_protocollo_can]] (→ cap. 7) |
| Master | La scheda collegata a Flow via USB: ponte verso Flow, assegna i numeri di nodo, aggiorna le altre schede via CAN | [[dati_3_protocollo_can]] (→ cap. 7) · [[firmware_2_passi]] (→ cap. 9) |
| Slot | Una delle due copie (attiva / nuova) di pacchetto o firmware | [[interno_7_caricatore]] (→ cap. 8) |
| Scatola nera | Ultimi eventi prima di un crash | [[interno_14_salute_diagnostica]] (→ cap. 8) |
| Modalità sicura | Avvio senza programma utente, dopo crash ripetuti | [[interno_15_avvio_impostazioni]] (→ cap. 8) |
| Idle | Modalità senza programma caricato: righe libere, LED arcobaleno | [[avvio_1_modalita]] (→ cap. 9) |
| Recupero | Modalità quando il controllo hardware fallisce: solo sicurezza, canale Flow, diagnostica | [[avvio_1_modalita]] (→ cap. 9) |

## Nomi nel codice

Il manuale è in italiano; **nomi di file, moduli, funzioni, tipi, campi, messaggi e codici errore sono in inglese**, uguali a quelli che si scrivono nel codice. Le pagine usano già i nomi inglesi tra `apici`. Questa tabella serve a ritrovare il blocco dal nome.

### Moduli

| Blocco (manuale) | Modulo (codice) |
|------------------|-----------------|
| Gestore programmi | `app/program_manager` |
| Interprete (VM) | `app/interpreter` |
| Scheduler | `app/scheduler` |
| Controllo debug | `app/debug_control` |
| Gestore modalità | `app/mode_manager` |
| Gestore righe | `middleware/row_manager` |
| Gestore LED | `middleware/led_manager` |
| Supervisore sicurezza | `middleware/safety_supervisor` |
| Alimentazione | `middleware/power` |
| Misuratore | `middleware/meter` |
| Generatore | `middleware/generator` |
| Accesso I/O | `middleware/io_access` |
| Registro dispositivi | `middleware/device_registry` |
| Bus interno | `middleware/internal_bus` |
| Canale Flow | `middleware/flow_channel` |
| Codifica messaggi | `middleware/message_codec` |
| Ponte CAN | `middleware/can_bridge` |
| Scoperta e topologia | `middleware/topology_discovery` |
| Impostazioni | `middleware/settings` |
| Aggiornamento firmware | `middleware/firmware_update` |
| Supervisore salute | `middleware/health_supervisor` |
| Diagnostica | `middleware/diagnostics` |
| Definizioni condivise con Flow | `definitions/` |
| Famiglie HAL | `hal/pin` · `hal/analog` · `hal/bus` · `hal/pulse` · `hal/pwm_capture` · `hal/rows` · `hal/led_strip` · `hal/comm` · `hal/radio` · `hal/storage` · `hal/platform_services` · `hal/system` |
| Realizzazioni | `platform/<micro>/` · `platform/sim/` · `bsp/<board>/` |
| Librerie e strumenti | `lib/` · `tools/` |
| Contesti di esecuzione | `safety` · `runtime` · `comm` · `can` · `system` ([[contesti_esecuzione]] (→ cap. 11)) |

### Parole ricorrenti nei nomi

| Italiano | Nel codice | | Italiano | Nel codice |
|----------|-----------|---|----------|-----------|
| avvia / ferma | `start` / `stop` | | pubblica / leggi | `publish` / `read` |
| carica (inizio, pezzo, fine) | `load_begin` · `load_chunk` · `load_end` | | iscrivi / disiscrivi | `subscribe` / `unsubscribe` |
| elimina | `delete` | | invia / ricevi | `send` / `receive` |
| attendi | `wait` | | scrivi | `write` |
| riga / righe | `row` / `rows` | | scheda | `board` |
| stato | `status` (lettura) · `state` (macchina a stati) | | modalità | `mode` |
| misura | `measure` / `reading` | | cattura | `capture` |
| impulsi | `pulse` | | memoria | `storage` |
| ripartenza | `recover` | | quota | `quota` |
| servizio (`CHIAMA`) | `SYSCALL` | | pezzo | `chunk` |

### Tipi principali

| Nel manuale | Tipo | Dove |
|-------------|------|------|
| Topic, iscritto | `Topic` · `Subscriber` | [[dati_5_strutture_interne]] (→ cap. 7) |
| Contesto del protothread | `ProtothreadContext` | [[dati_5_strutture_interne]] (→ cap. 7) |
| Iscrizione, voce di coda, evento di interrupt, modo della riga | `Subscription` · `Event` · `IrqEvent` · `RowMode` | [[dati_5_strutture_interne]] (→ cap. 7) |
| Pacchetto, istruzioni, servizi | `SBBP`, `PUSH_I32`, `SYSCALL`, `time_now`, `bus_transfer`, … | [[dati_7_codifica_bytecode]] · [[dati_8_servizi]] (→ cap. 7) |
| Topic di sistema, chiavi, sorgenti del log | `vport_current`, `user_current_limit_ma`, … | [[dati_9_tabelle_sistema]] (→ cap. 7) |
| Voce del registro, sequenza di impulsi, record di log, stato della riga | `DeviceEntry` · `PulseSequence` · `LogRecord` · `RowStatus` | [[dati_5_strutture_interne]] (→ cap. 7) |
| Stati di riga, pacchetto, protothread, dispositivo, modalità, scheda remota, aggiornamento | `RowState` · `PackageState` · `ProtothreadState` · `DeviceState` · `BoardMode` · `RemoteBoardState` · `FirmwareUpdateState` | [[macchine_a_stati]] (→ cap. 11) |
| Messaggi Flow ↔ scheda | `Hello`, `LoadBegin`, `Status`, … | [[dati_2_protocollo_flow]] (→ cap. 7) |
| Messaggi tra schede | `Value` · `Event` · `Tunnel` | [[dati_3_protocollo_can]] · [[dati_10_campi_messaggi]] (→ cap. 7) |
| Classi dei dispositivi | `Temperature`, `DigitalInput`, `Generic`, … | [[dati_6_classi_dispositivo]] (→ cap. 7) |
| Codici errore | `ROW_*` · `SAF_*` · `PWR_*` · `MEAS_*` · `IO_*` · `DEV_*` · `BUS_*` · `VM_*` · `PRG_*` · `DBG_*` · `COM_*` · `CAN_*` · `SYS_*` · `FW_*` · `HAL_*` | [[catalogo_errori]] (→ cap. 11) |
