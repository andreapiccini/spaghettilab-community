---
tipo: architettura
livello: 7
area: [comunicazione]
aggiornato: 2026-12-15
tags: [architettura, area/comunicazione, dati, protobuf, cyphal, firmware]
---

# 7.10 · Dati · Campi dei messaggi

[[00_indice|Indice]] · [[moc_dati|Cap. 7 · Dati]] · Indietro: [[dati_9_tabelle_sistema]] · Avanti: [[moc_interno]]

I campi di ogni messaggio di [[dati_2_protocollo_flow]] e [[dati_3_protocollo_can]]. È il riferimento da cui si scrive `definitions/flow.proto` (FND-02).

## Flow

### Involucro

Ogni pacchetto sulla USB = COBS( Protocol Buffers(`Frame`) + CRC-32 little-endian ) + byte `0x00`.

| Campo | Tipo | N. | Significato |
|-------|------|----|-------------|
| `request_id` | uint32 | 1 | numero della richiesta; la risposta lo ripete; 0 = notifica |
| `target_board` | uint64 | 2 | id unico della scheda destinataria; 0 = questa (altrimenti tunnel CAN) |
| `security` | bytes | 3 | vuoto su USB e CAN; per Wi-Fi e BLE futuri |
| `body` | oneof | 10… | uno dei messaggi sotto, con il numero indicato |

### Messaggi

Tipi: `u32` = uint32, `i32` = sint32, `f` = float, `b` = bytes, `s` = string, `r` = repeated.

| N. | Messaggio | Campi (nome tipo = numero) |
|----|-----------|----------------------------|
| 10 | `Hello` | `protocol_version u32=1` |
| 11 | `Info` | `unique_id u64=1` · `hardware s=2` (es. `"backbone-3.1"`) · `firmware_version s=3` · `isa_major u32=4` · `isa_minor u32=5` · `api_level u32=6` · `max_package_bytes u32=7` · `max_protothreads u32=8` · `max_topics u32=9` · `protocol_version u32=10` |
| 12 | `LoadBegin` | `total_size u32=1` · `sha256 b=2` · `isa_major u32=3` · `isa_minor u32=4` · `api_level u32=5` · `name s=6` |
| 13 | `LoadChunk` | `index u32=1` · `data b=2` (≤ 512 B, D49) · `crc32 u32=3` |
| 14 | `LoadEnd` | — |
| 15 | `Ack` | `next_index u32=1` (il prossimo pezzo atteso: se non è quello mandato dopo, Flow riparte da lì) |
| 16 | `Result` | `ok bool=1` · `error u32=2` · `position u32=3` · `detail s=4` |
| 17 | `Start` · 18 `Stop` | — |
| 19 | `Delete` | `confirm bool=1` |
| 20 | `Status` | `program_state u32=1` (`PackageState`) · `board_mode u32=2` · `running r u32=3` (protothread attivi) · `cpu_load f=4` · `slowest_turn_us u32=5` |
| 21 | `Topology` | `version u32=1` · `boards r BoardEntry=2` (`unique_id u64=1`, `name s=2`) · `devices r DeviceEntryMsg=3` (`device_id u32=1`, `class_id u32=2`, `board u64=3`, `driver_chapter u32=4`, `bus u32=5`, `address u32=6`, `rows r u32=7`, `topics r u32=8`) · `shared r SharedTopic=4` (`network u32=1`, `owner_board u64=2`, `subscribers r u64=3`, `can_channel u32=4`) |
| 22 | `TopologyDiff` | `missing r u64=1` · `incompatible r u64=2` · `extra r u64=3` (max 8 per gruppo/pagina) · `snapshot u32=4` · `version u32=5` · `generation u32=6` · `offset u32=7` · `total u32=8` · `next_offset u32=9` · `last bool=10` · `missing_total u32=11` · `incompatible_total u32=12` · `extra_total u32=13` · `versions_verified bool=14` |
| 23 | `SetRows` | `rows r RowRequest=1` (`row u32=1`, `mode u32=2` `RowMode`) |
| 24 | `ReadRows` | — → risposta `RowsState` 25: `rows r RowInfo=1` (`row`, `mode`, `state`, `net`, `last_error`, `volts f=6`) |
| 26 | `Fault` | `code u32=1` · `rows u32=2` (bit per riga) · `current_ma i32=3` |
| 27 | `Subscribe` | `network u32=1` · `max_rate_hz u32=2` · `deadband f=3` · `threshold f=4` · `unsubscribe bool=5` |
| 28 | `Values` | `items r Value=1` (`network u32=1`, `int i32=2` o `real f=3` o `bytes b=4`, `time_us u64=5`, `quality u32=6`) |
| 29 | `Event` | come `Value`, uno per messaggio |
| 30 | `Write` · 31 `Emit` | `network u32=1` · `int i32=2` / `real f=3` / `bytes b=4` |
| 32 | `Capture` | `rows u32=1` (bit) · `analog bool=2` · `rate_hz u32=3` · `duration_ms u32=4` · `trigger_row u32=5` · `trigger_kind u32=6` (0 nessuno, 1 salita, 2 discesa, 3 livello sopra, 4 sotto) · `trigger_level f=7` · `pre_percent u32=8` |
| 33 | `Samples` | `capture_id u32=1` · `index u32=2` · `last bool=3` · `data b=4` (≤ 512 B: digitale 2 B per campione = bit per riga; analogico 2 B per campione = mV) · `trigger_sample u32=5` |
| 34 | `Log` | `records b=1` (record `LogRecord` da 16 B uno dopo l'altro) · `lost u32=2` |
| 35 | `SetLogLevels` | `levels b=1` (32 B, uno per sorgente) |
| 36 | `ReadBlackBox` | — → risposta `BlackBox` 37: `records b=1` · `reset_reason u32=2` · `boot_count u32=3` |
| 38 | `Breakpoint` | `protothread u32=1` · `position u32=2` · `condition b=3` (≤ 64 B, [[dati_7_codifica_bytecode#Condizioni dei breakpoint]]) · `count u32=4` · `log_only bool=5` → `Result.position` = id |
| 39 | `RemoveBreakpoint` | `id u32=1` |
| 40 | `Watchpoint` | `network u32=1` · `compare u32=2` (0 cambia, 1 >, 2 <, 3 =) · `value f=3` · `action u32=4` (0 pausa di tutti, 1 log, 2 avvia cattura) · `capture Capture=5` |
| 41 | `Step` · 42 `Resume` · 43 `Pause` | `protothread u32=1` |
| 44 | `StoppedAt` | `protothread u32=1` · `position u32=2` · `reason u32=3` (0 breakpoint, 1 passo, 2 pausa, 3 watchpoint) |
| 45 | `ReadVariables` | `protothread u32=1` → risposta `Variables` 46: `stack r u32=1` · `locals r u32=2` · `globals r u32=3` (valori grezzi, Flow conosce i tipi) |
| 47 | `ReadSetting` · 48 `WriteSetting` | `key u32=1` · `value b=2` (little-endian, lunghezza dal tipo) |
| 49 | `FactoryReset` | `confirm bool=1` |
| 50 | `FirmwareBegin` | `total_size u32=1` · `sha256 b=2` · `hardware s=3` · `version s=4` |
| 51 | `FirmwareChunk` | come `LoadChunk` |
| 52 | `FirmwareEnd` | — |
| 53 | `Ping` → 54 `Pong` | `Pong`: `time_us u64=1` |
| 55 | `Power` | `vport_v f=1` · `vport_a f=2` · `source u32=3` · `enabled bool=4` · `user_limit_ma u32=5` · `fixed_limit_ma u32=6` |
| 56 | `Restart` | `safe_mode bool=1` |
| 57 | `Boards` → 58 `BoardList` | `boards r BoardInfo=1` (`unique_id u64`, `node u32`, `name s`, `firmware s`, `isa_major`, `isa_minor`, `api_level`, `state u32` `RemoteBoardState`, `quota_ma u32`) |
| 59 | `Error` | `code u32=1` · `text s=2` |
| 60 | `Recorder` | `networks r u32=1` · `duration_s u32=2` · `start bool=3` |
| 61 | `ReadRecorder` | `from_index u32=1` → risposte `Samples` con `capture_id` = 0xFFFF |
| 62 | `ExitSafeMode` | `confirm bool=1` → la scheda passa da Sicura ad Attesa e azzera `crash_count`; fuori da Sicura risponde `PRG_STATE_NOT_ALLOWED` |
| 63 | TopologyTransfer | transazione esplicita per topologie complete: OPEN, DATA, COMMIT, ABORT, STATUS; versione completa, contatori e CRC; vedi nota TOP-02 sotto |

### Trasferimento completo della topologia · TOP-02 (14/12/2026)

Il messaggio 21 resta valido per una topologia piccola contenuta in un pacchetto.
Il 63 trasferisce fino a 32 schede, 32 dispositivi e 192 segnali con 32 iscritti
ciascuno senza aumentare gli array del singolo Frame. Ogni pacchetto resta
entro 600 byte, CRC/COBS compresi; non è frammentazione implicita del trasporto.

TopologyTransfer: action=1, transaction=2, index=3, version=4, board_count=5,
device_count=6, shared_count=7, item_count=8, checksum=9; un solo elemento
board=10, device=11, shared=12, subscribers=13. Campi di risposta: state=20,
next_index=21, error=22. Device contiene la descrizione senza lista topic e
l'intervallo contiguo first_topic/topic_count; una continuazione aggiunge fino
a otto UID iscritti. I contatori sono u32, gli UID u64.

Azioni: OPEN=0, DATA=1, COMMIT=2, ABORT=3, STATUS=4. Stati: IDLE=0,
RECEIVING=1, APPLYING=2, COMMITTED=3, FAILED=4, ABORTED=5.
OPEN dichiara quantità e versione, DATA porta elementi con indice progressivo
(schede prima dei dispositivi, dispositivi prima dei segnali), COMMIT controlla
conteggi e CRC prima di applicare. Massimo 1024 elementi; il piano completo
canonico usa 832 DATA. CRC32 progressivo da zero su lunghezza u16 little-endian
e byte protobuf canonici del DATA interno, senza Frame/request_id.

Solo un DATA immediatamente ripetuto e identico è idempotente. Il COMMIT finale
risponde quando il salvataggio e il passaggio Runtime sono conclusi; il risultato
resta interrogabile nella stessa sessione. STATUS resta ammesso durante il
passaggio. ABORT elimina soltanto uno staging; uno staging incompleto scade
dopo 10 s senza dati accettati o al cambio sessione. Un COMMIT accettato termina
anche se USB si scollega: un timeout non dimostra l'annullamento.

La versione completa ritorna nelle risposte; Heartbeat continua ad annunciarne
il modulo 256 (D42). Il client tools/flow_cli.py topology-apply controlla tutto
il JSON prima di OPEN, tutti gli Ack/CRC e la conferma finale. Dettagli operativi
e formato JSON sono in tools/FLOW_CLI.md della repository.

### Priorità in uscita

Dalla più alta: `Result`, `Error`, `Ack` (risposte, incluse TopologyTransfer) → `Fault` → `StoppedAt` → `Status`, `TopologyDiff` → `Event` → `Values` → `Samples` → `Log`. Con la coda piena si toglie la notifica più bassa già in coda.

## CAN

Cyphal su CAN classico 8 B (libcanard v4). Messaggi oltre 7 B usano il trasferimento a più frame di Cyphal.

| Messaggio | Tipo Cyphal | Id | Contenuto | Priorità |
|-----------|-------------|----|-----------|----------|
| Presenza | `uavcan.node.Heartbeat.1.0` | soggetto 7509 | standard; `vendor_specific_status_code` = versione topologia modulo 256 (D42); `mode` 0 operativo, 1 inizializzazione, 2 manutenzione (Idle, Sicura, Recupero), 3 aggiornamento | 4 |
| Informazioni | `uavcan.node.GetInfo.1.0` | servizio 430 | standard: id unico, versioni; `software_vcs_revision_id` = isa e api_level | 5 |
| Assegnazione nodo | `uavcan.pnp.NodeIDAllocationData.1.0` | soggetto 8166 | standard; assegna la scheda collegata a Flow | 4 |
| Ora comune | `uavcan.time.Synchronization.1.0` | soggetto 7168 | nominale900ms, massimo1s, dalla scheda collegata fisicamente a Flow | 3 |
| Compatibilità temporale | `spaghetti.ClockDomain.1.0` | soggetto2000 | nominale1Hz, istantanea8B con durata3s | 1 |
| Testimone orologio | `spaghetti.ClockWitness.1.0` | servizio203 | richiesta8B, risposta24B, avvio/recupero | 3 |
| Informazioni orologio | `uavcan.time.GetSynchronizationMasterInfo.0.1` | servizio510 | metadati, non istante corrente | 5 |
| `Value` | `spaghetti.Value.1.0` | soggetto 1000 + canale | 7 B: valore 4 B · qualità 1 B · ora ms modulo 65536 2 B (topic `BYTES`: si usa `Event`) | 3 se `period_ms` del topic ≤ 100 (segnale veloce, D34), altrimenti 4 |
| `Event` | `spaghetti.Event.1.0` | soggetto 1000 + canale | lunghezza 1 B · carico ≤ 8 B · ora ms 2 B (2 frame se > 4 B) | 2 |
| `Tunnel` | `spaghetti.Tunnel.1.0` | servizio 200 | un `Frame` Flow in Protocol Buffers, senza COBS, ≤ 600 B | 5 |
| Comando a un dispositivo | `spaghetti.DeviceCommand.1.0` | servizio 201 | richiesta: device_id u16, comando u16, argomento i32 · risposta: risultato i32, status u16 | 2 |
| Prova versione topologia | `spaghetti.TopologySummary.1.0` | servizio 202 | richiesta: challenge u64; risposta: challenge u64, unique_id u64, versione completa u32, valid bool + 7 bit riservati (21 B); sola lettura del piano impegnato | 5 |
| Quota di corrente | `spaghetti.PowerQuota.1.0` | soggetto 1990 | riservata mA u16 · disponibile totale mA u16 (solo dalla scheda collegata a Flow); a ogni cambio e ogni 1 s | 4 |
| File | `uavcan.file.Read.1.1` | servizio 408 | standard; pezzi da 256 B | 7 |
| Comando | `uavcan.node.ExecuteCommand.1.1` | servizio 435 | standard: 65533 inizia aggiornamento, 65535 riavvio; nostri: 1 avvia, 2 ferma, 3 modalità sicura | 1 |
| Diagnostica | `uavcan.diagnostic.Record.1.1` | soggetto 8184 | log di livello errore | 6 |

Canale (`can_channel`): 0–999, assegnato da Flow nella topologia per ogni topic condiviso. La tabella canale → topic la scrive `apply_topology` (TOP-02); prima della topologia non esce e non entra nessun `Value`.

**Numero di nodo senza la scheda collegata a Flow:** si usa quello salvato; se non c'è, `1 + (CRC-32 dell'id unico mod 120)`; se si vede una presenza con lo stesso numero da un altro id unico, si prova il successivo libero e si salva (`CAN_NODE_CONFLICT` nel log).

## Decisioni (12/12/2026, valori iniziali rivedibili)

- D90 · Campi dei messaggi Flow: **involucro `Frame` con `oneof`; pezzi confermati con `Ack(next_index)`**
- D91 · Messaggi CAN: **tipi standard Cyphal dove esistono, tipi `spaghetti.*` per valori, eventi, tunnel, comandi e quote; evento fino a 8 B su 2 frame**

Registro completo: [[00_indice#Registro delle decisioni|indice]]


## DEV-04 · Affidabilità del comando CAN 201 (14/12/2026)

Il contratto DSDL resta invariato: richiesta device_id u16, command u16,
argument i32 (8 B); risposta result i32, status u16 (6 B), priorità 2. Il
proxy inoltra l'id logico; solo la scheda proprietaria verifica il proprio
driver e i comandi consentiti. Un DriverDef locale sul proxy non è richiesto.
Il comando interno 0xFFFF non è inoltrabile.

D35 indica al massimo tre tentativi INCLUSO il primo, con lo stesso transfer-id,
carico e scadenza. I ritentativi sono programmati a circa 33 e 66 ms; D36 è il
limite complessivo di 100 ms, non una nuova attesa per ciascun tentativo. La
scadenza locale è mantenuta in microsecondi senza estensioni di arrotondamento.
La risposta consegna risultato e status completi al chiamante; timeout o
identità non più valida danno DEV_UNREACHABLE. Gli errori restituiti dal driver
proprietario sono conservati.

Il ricevente riserva uno dei 64 record di esito PRIMA di eseguire il comando.
Il record conserva richiesta, risultato, UID, durata dell'identità e generazione
del registro per i 2 s della finestra di duplicazione Cyphal. Una richiesta
ripetuta restituisce l'esito conservato, anche quando libcanard accetta un
transfer-id precedente dopo uno più recente. Nessun record ancora necessario
è sovrascritto: se la tabella è piena il nuovo comando è rifiutato prima del
driver. Un duplicato senza record resta senza risposta, permettendo il recupero
di un trasferimento il cui primo frame è andato perso; la scadenza del chiamante
rimane valida. Non si dichiara esecuzione unica oltre questa finestra né
autenticazione crittografica del CAN.

Gli identificativi di richiesta del servizio 201 non sono riutilizzati sullo
stesso nodo per circa 2,1 s (2101 tick da 1 ms): timeout di sessione Cyphal
2000 ms + D36 100 ms + 1 ms
di margine. Lo stesso intervallo di risincronizzazione vale all'avvio e al
cambio del nodo locale. Durante tale intervallo un comando può terminare
DEV_UNREACHABLE entro i suoi 100 ms; il firmware non prolunga l'attesa del
programma. I valori ricevuti e la discovery continuano a funzionare.

Timestamp e token di ammissione sono metadati LOCALI, non nuovi campi DSDL.
I frame di richiesta o risposta del comando già vecchi di 100 ms sono scartati; il primo frame mantiene
l'età dell'intero trasferimento. Le generazioni dei permessi di risposta e i
confini Start/Resume impediscono a una richiesta o pulizia precedente di usare
un nuovo permesso con lo stesso nodo/transfer-id. Le richieste troppo lunghe
sono rifiutate: extent 9 B permette di distinguere gli 8 B esatti dal troncamento
effettuato da libcanard.


## Precisazioni CAN-04: Frame e Tunnel

Il payload Tunnel contiene la lunghezza DSDL u16 little endian e 0..600 byte
Protobuf, senza COBS/CRC USB. Una richiesta vuota chiede il reset della sessione
remota; la risposta vuota a una richiesta non vuota è una conferma di ricezione,
non il risultato dell'operazione. Le letture brevi possono rispondere direttamente
con il Frame. Risultati differiti, notifiche e Samples possono tornare mediante
una richiesta inversa del medesimo servizio 200.

`target_board=0` o UID locale seleziona la scheda collegata; un altro UID seleziona
il tunnel. In uscita notifiche id=0 e tutti i Samples portano il UID di origine
in target_board. Le normali risposte con request_id non nullo mantengono il loro
Frame e sono correlate per request_id nella sessione. Il PC filtra notifiche e
Samples per la scheda selezionata e scarta duplicati solo se identici nei dati e
nei metadati.

ReadRows restituisce 16 RowInfo. `volts` è l'ultima misura effettivamente completata,
valida per 100 ms; in assenza di misura recente è NaN. La lettura dello stato non
avvia l'ADC e non cambia la funzione elettrica dei pin.


## Semantica del budget PowerQuota (PWR-02)

Il soggetto 1990, priorità 4, contiene esattamente reserved_ma u16 little endian
e available_ma u16 little endian. available_ma=0 non annuncia un totale;
reserved_ma=0 è una riserva realmente nulla. Il solo master con sessione USB
locale annuncia il totale; un endpoint controllato via tunnel annuncia zero.
Il totale di fallback è 1500 mA e i totali concorrenti sono scelti per UID
confermato più basso. Annunci a ogni cambiamento e ogni secondo.

I ricevitori verificano sorgente, lifetime GetInfo e primo timestamp HAL prima
di applicare un annuncio; nessun campo di nonce o timestamp remoto viene aggiunto
al wire. Le righe POWER riservano 300 mA ciascuna con conferma al dispatch e
rilascio dopo readback HiZ. La quota visibile in BoardInfo.quota_ma è l'ultima
riserva annunciata, distinta dalla corrente misurata. Sorgenti sconosciute o LOST
non possono sovrascrivere l'inventario corrente. Il canale utente 990 resta
riservato, per evitare collisioni fra Value/Event base 1000 e PowerQuota 1990.

## E12 · RadioControl64 e RadioHandshake65

Estensione additiva del Frame:64 `radio_control`,65 `radio_handshake`.
I corpi10..63 e i campi precedenti non cambiano. Nanopb usa limiti fissi senza
callback dinamici; i bytes restano di lunghezza variabile per rifiutare i ruoli
con campi assenti/corti, senza sintetizzare prove o codici zero.

RadioControl: action1 (STATUS0/WIFI_START1/BLE_START2/STOP3/PAIR4/REVOKE5),
station2, ssid3 (1..32B), password4 (8..63B), port5 (1..65535).
Configurazione ammessa solo per WIFI_START. Campi solo risposta:
enabled6, wifi_state7, ble_state8 (OFF0/STARTING1/LISTENING2/CONNECTED3/ERROR4),
paired9, pairing_code10 (16B solo PAIR riuscito), board11 UID64, error12 ErrorCode.
Le richieste lasciano tutti i campi risposta ai default; il codice non può essere
fornito dal client. Tutte le azioni richiedono proprietario USB fisico locale;
nessun inoltro CAN e nessun pairing via peer wireless.

RadioHandshake: stage1, client_nonce2, nonce3, proof4, session5, board6, transport7.
Frame.security vuoto, request_id non nullo, target_board0. BEGIN0 richiede solo
client_nonce32; AUTH2 solo session non nulla + proof32. Board/transport sono solo
risposta, anche nelle richieste BLE (il trasporto deriva dall'evento HAL).
CHALLENGE1 restituisce entrambi i nonce32, proof32, session/board/trasporto;
ACCEPT3 proof32 e session/board/trasporto, senza nonce. I numeri di fase MAC sono
0/1/2 rispettivamente per CHALLENGE/AUTH/ACCEPT, distinti dagli stage del wire.
Confronto canonico prima dell'uso; le normali rotte USB/CAN rifiutano handshake.
Prova e KDF esatti in [[spike_hal_radio]] e RADIO_PAIRING.md della repository.

Stato: gestione USB collegata; handshake tipizzato interoperabile nei test.
Il round e la proprietà Flow wireless e la firma/inoltro RF restano da integrare;
nessuna prova sulla scheda è stata eseguita.

La chiave salvata viene riletta e confrontata prima di restituire il codice.
Lettura fallita o scrittura corrotta confermata revocano il candidato e non
pubblicano il codice; cinque gruppi finali passano SIM/UBSan/nativo.
Client CLI:70 casi Python, password stdin non ripetuta e UID64bit in hex.
Compilazioni finali: /tmp/rad-control-readback-*-build.log.


## Integrazione orologio CAN · 15/12/2026

Il firmware collega il soggetto standard7168 all’autorità Flow fisica USB/WIFI/
BLE; un tunnel CAN non diventa autorità. Il periodo nominale è900ms, con100ms
di margine rispetto al massimo standard di1s. I7byte contengono l’istante del
PRECEDENTE invio completato con successo, non l’accodamento. L’ingresso usa
l’istante originale ricevuto dalla HAL. Gli orologi locali non vengono cambiati.

Nuovo servizio203 spaghetti.ClockWitness.1.0, priorità3: richiesta8B challenge
u64; risposta24B challengeu64, unique_idu64, common_microsecondu56, bit mapped
e authority e6bit riservati zero. Una sola interrogazione con nonce, sorgente,
transfer-id e scadenza propria100ms verificati; UID confrontato alla gestione
quando noto. Non è autenticazione crittografica CAN. Guardia avvio3s e censimento
32s; nodi osservati senza risposta restano vincolanti anche dopo perdita della
presenza. Le risposte esplicite senza epoca consentono la creazione iniziale
solo senza autorità di nodo inferiore. Un testimone mappato permette l’eredità
della fase, con incertezza della risposta fino a100ms, senza promessa di precisione.
Il servizio standard510 restituisce MONOTONIC_SINCE_BOOT, varianza sconosciuta
(INFINITY) e TAI ignoto: non restituisce l’ora corrente.

Valori/Eventi usano millisecondi comuni a16bit. Nessuna riscrittura dell’origine:
i campioni senza mappa attendono nella coda32 esistente. La scadenza di invio è
limitata prima dell’ambiguità32768ms con margine110ms (100ms risposta più D34
10ms), comunque entro1s. L’ingresso espande rispetto alla ricezione originale
e rifiuta pacchetti ricevuti prima dell’associazione attuale della sorgente.
Una mappa in holdover resta utilizzabile ma degrada GOOD a STALE. Le regole
applicative di età/UNREACHABLE restano attive.

**Caso ancora aperto:** due segmenti inizializzati indipendentemente, o mai
osservati prima della separazione, possono creare epoche incompatibili. Non
esiste ancora identificatore globale dell’epoca o blocco della fusione. Il
censimento dei nodi osservati non dimostra l’assenza di una rete isolata attiva.
Non è quindi provato l’invariante generale di conservazione dell’ora finché
esiste un nodo vivo. Il ricongiungimento resta un audit obbligatorio.

Passano106/106 prove software cooperative (143,03s),9/9 gruppi con controllo
aritmetico (15,21s),17 casi di collegamento orologio e un modello effettivo a
tre processi firmware con riavvii, avvii diversi, perdita e recupero sincronismo.
Il modello non certifica arbitraggio/ACK o interrupt reali. Passano le tre
compilazioni ESP32. Il caso memoria combinato raggiunge2088834/2097152B:8318
liberi,126 oltre la riserva8192 invariata; non prova tutte le diversità di grafi
insieme ai carichi. Stato orologio184B PSRAM;256 sessioni TX da4B. Nessuna
riduzione delle192 sottoscrizioni applicative o dei buffer. Audit rimanenti e
prove fisiche rinviate alla fine; contatore ticket102/106 invariato. D36 resta
100ms end-to-end e non è certificato da questi risultati.


## Correzione riavvio gateway isolato · 15/12/2026

Riprodotto prima della correzione: dopo il riavvio isolato del gateway, al
ricongiungimento i superstiti passavano da un’ora attesa19,3441s a12,044s,
perdendo7,3001s. Ora una coppia7168 non sostituisce una fase già acquisita con
una più vecchia di oltre100ms (incertezza massima dell’istantanea RPC). Il
gateway continua il censimento anche dopo l’inizializzazione locale e può
avanzare verso un testimone validato con tempo comune maggiore. Un testimone
uguale o più vecchio non arretra l’orologio. La scelta è numerica, non prova
dell’ordine assoluto di nascita di reti indipendenti. Nessun campo wire cambia.

Un salto in avanti significativo annulla le correlazioni TX precedenti, elimina
frame già codificati nella coda Canard e applica una barriera locale1,1s, oltre
la durata massima software di invio1s. Origini locali dei campioni in attesa
immutate; un pacchetto con RX precedente alla barriera non viene reinterpretato
nella fase nuova. Le scadenze HAL rimangono in vigore; non è garanzia di latenza
fisica. Stato192B PSRAM, nessun task o timer nuovo. Picco modello2088842/2097152B,
8310 liberi e118 oltre la riserva8192 invariata.

Passano il caso effettivo a tre processi del riavvio isolato, quello di due
autorità USB inizializzate separatamente (avvii distanti150ms), le prove sulle
code e i limiti aritmetici:17 casi core e20 collegamento. Suite completa108/108
(136.21s), gruppi UBSan11/11 (30.06s), tre build ESP32 riuscite. Primo giro
completo con8 fallimenti di apertura TCP locale per accesso negato; riesecuzione
completa con accesso locale riuscita. Il modello non certifica ACK/arbitraggio
o precisione degli interrupt reali.

**Audit ancora aperti:** compatibilità del dominio temporale di ciascun mittente
prima/durante la fusione e limite dei timestamp RX nel futuro. I16bit possono
far coincidere domini distanti65536ms. La barriera del solo cambio di fase locale
non dimostra la validità dei dati di tutti i mittenti. Restano anche gli audit
precedenti e le prove fisiche alla fine. Contatore102/106 invariato.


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


## Conferma temporale per mittente CAN · 15/12/2026

Nuovo soggetto2000 spaghetti.ClockDomain.1.0: ora comuneu56, bit stable e7bit
riservati zero (8B), priorità1, nominale1Hz, scadenza d’invio100ms. Non è il
timestamp preciso di TimeSync e non conferisce autorità. Ogni nodo già mappato
può annunciare; Valori/Eventi e ClockWitness203 conservano il formato.

Il ricevente accetta dati solo dopo conferma dell’ora completa entro100ms dal
proprio tempo comune alla RX originale. La conferma dura meno di3s, non viene
rinnovata da heartbeat o dall’elaborazione tardiva. Uno snapshot instabile o
incompatibile la revoca. Un riferimento64bit impedisce alla rappresentazione
compatta in millisecondi di diventare valida di nuovo dopo65536ms. La nuova
conferma rinnova la durata della sorgente e invalida scope Bus e code Canard
precedenti prima del commit; callback vecchi non revocano una durata più recente.

I dati in uscita attendono3,2s all’avvio e dopo cambi significativi di fase o
indirizzo CAN; una prova di conflitto sospende l’invio. Il margine supera la
conferma3s più la precedente ammissione100ms e l’obiettivo D34 di10ms. L’ancora
di fase considera anche correzioni piccole cumulative. Le origini dei campioni
in attesa e gli orologi locali non vengono riscritti. Prove fisiche di questi
limiti restano necessarie. CAN non autenticato; tutti i partecipanti dati devono
usare il nuovo annuncio, i mittenti precedenti restano non confermati.

Passano108/108 prove complete (139,82s),14 gruppi UBSan (27,70s),17 casi core
e33 collegamento. Il caso che accettava come fresco un campione di1s nella
rete a66,536s ora viene rifiutato, con prove anche su scadenza/rinnovo, RX vecchia,
wrap, revoca, callback in ritardo, fase cumulativa e cambio nodo tramite UID reale.
La prova CAN concorrente usa i cinque contesti effettivi: warmup3,4s,10s con
gli stessi limiti di traffico precedenti, poi perdita e recupero; passa16,65s.
Non certifica l’intera suite concorrente o la matrice di dati con partizioni
asimmetriche. Tre build ESP32 riuscite:0x15d540/0x64d80/0x15c110.

Stato target: core72B, clock176B, sorgente16B, ricevitore9728B. Metadati privati
compattati senza ridurre ID, contatori o capacità. Picco modello2088954/2097152B,
8198 liberi, appena6B oltre la riserva8192 invariata; non è misura dell’heap SDK.
14 sottoscrizioni iniziali più5 risposte pigre lasciano192 soggetti applicativi.
Restano audit precedenti, diversità massima dei grafi e prove fisiche alla fine.
Contatore102/106 invariato.


## Conflitto simultaneo degli indirizzi CAN · 15/12/2026

La regola del numero automatico (1+CRC32 UID modulo120) e la chiave0x0040
restano invariate. Presenze identiche e simultanee potevano lasciare due schede
sullo stesso numero senza attivare il confronto GetInfo. Ora il primo annuncio
attende1..100ms; gli annunci successivi variano l'intervallo programmato fra
901 e1000ms. La variazione continua anche se la prima presenza è coincisa.
Non aumenta oltre1s l'intervallo programmato in assenza di congestione o prove
di conflitto; questi possono comunque ritardare la consegna fisica.

Le prove GetInfo partono dopo1..100ms e riprovano dopo501..600ms, al massimo
tre tentativi accodati. La durata del frame richiesto resta500ms. Coda piena:
nuova attesa1..100ms senza consumare un tentativo accodato. L'indirizzo
temporaneo viene ricontrollato prima dell'invio. Risposte prima del primo
tentativo, fuori dalla finestra o con transfer-ID diverso non cambiano il nodo.
Confronto UID, salvataggio solo in Comm, sparizione dopo3s e quarantena dati
restano. D36 dei comandi resta100ms, distinto dalle prove d'identità.

Le attese usano Xorshift64* inizializzato con tutto il UID64, non solo il CRC:
identità diverse possono avere lo stesso CRC completo. È un meccanismo di
contesa, non autenticazione o entropia crittografica; non accende le radio.
Aggiunge8B di controllo interno, senza task o allocazioni PSRAM.
