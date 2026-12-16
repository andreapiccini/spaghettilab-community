---
tipo: spike
livello: 11
area: [comunicazione, sistema, misura]
aggiornato: 2026-12-15
tags: [firmware, implementazione, radio, epic/e12]
---

# RAD-01 · Proposta HAL radio per Backbone ESP32-S3

[[backlog_e12_radio]] · [[interfacce_blocchi]] · [[canale_1_collegamento]]

**Stato:** studio e sonda isolata preparati; misure sul micro NON eseguite.
L'utente ha rinviato flash e prove sulla scheda alla fase finale. Non si dichiara
chiuso lo spike hardware, né si trasformano stime o dati PC in misure ESP.
La proposta seguente permette di sviluppare RAD-02..04 e i test software;
la validazione fisica, memoria e CPU resta un gate esplicito di accettazione.
Nessun codice dello spike viene collegato alla produzione.

## Base verificata e vincoli

Repository dopo checkpoint FW-04 #102, ESP-IDF **5.5.4**, target ESP32-S3,
flash 4 MiB, PSRAM 2 MiB. Le due attuali firme hal_radio_enable/status non hanno
utilizzatori funzionali; il simulatore restituisce HAL_NOT_SUPPORTED. Flow ha
un solo proprietario logico e Frame.security di massimo 32 byte. Il nuovo
trasporto deve conservare questa proprietà, gli epoch, i timeout e le barriere
Runtime: non creare un caricatore separato o aggirare Stop/Hi-Z.

La documentazione specifica S3 distingue ADC oneshot e continuo: ADC2 è condiviso
con Wi-Fi; una conversione oneshot può non essere disponibile e il driver può
restituire timeout. Non vale l'assunzione che ogni oneshot ADC2 fallisca sempre
con radio attiva. Un risultato non valido non deve diventare una tensione buona.
[ADC oneshot ESP-IDF 5.5.4](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/peripherals/adc_oneshot.html).

ADC2 continuo/DMA su S3 non è supportato normalmente per risultati instabili;
non abilitare l'opzione di forzatura per far passare una prova. La policy attuale
ADC1-only del flusso continuo resta valida. La sonda usa solo oneshot e misura
successi/timeout, non certifica precisione né frequenza di campionamento.
[ADC continuo ESP-IDF 5.5.4](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/peripherals/adc_continuous.html).

Mappa confermata da mappa_hardware_backbone e board_rows: UP3 GPIO17/ADC2 CH6,
UP4 GPIO18/CH7, UP5 GPIO15/CH4, UP6 GPIO16/CH5, UP7 GPIO14/CH3,
UP8 GPIO13/CH2. Le sei righe conservano I/O digitale e reti se autorizzati dal
normale proprietario; le misure analogiche indisponibili devono propagare
HAL_BUSY/qualità non buona senza valori fittizi. Da verificare anche ADC1,
CurrentMonitor, generatore e supervisione durante traffico radio, senza
allentare soglie o deadline esistenti.

Wi-Fi in modalità SoftAP e station sono supportati dal driver. Proposta v1:
SoftAP WPA2 con password non vuota, opzionale station configurata via USB;
un client TCP alla volta sulla porta 3333. TCP è un flusso di byte: stessi
Frame protobuf/COBS/delimitatore di USB, con ricezione frammentata e scritture
parziali/backpressure. Nessun HTTP, MQTT o cloud necessario.
[Driver Wi-Fi S3](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-guides/wifi.html).

BLE usa NimBLE, una sola connessione periferica, servizio GATT dedicato con
RX write e TX notify; i Frame possono attraversare più ATT packet. Il confine
è il delimitatore COBS, non MTU o singola write. Callback limitate a copiare
byte in code bounded. Il thread host NimBLE resta dettaglio di platform.
[NimBLE ESP-IDF 5.5.4](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/bluetooth/nimble/index.html).

## Interfaccia C proposta

I tipi SDK restano solo in platform. Nomi e semantica da fissare nei test prima
della prima implementazione; queste dichiarazioni non modificano la HAL esistente.

```c
typedef enum { RADIO_WIFI, RADIO_BLE } RadioTransport;
typedef enum { RADIO_OFF, RADIO_STARTING, RADIO_LISTENING,
               RADIO_CONNECTED, RADIO_ERROR } RadioState;
typedef struct {
    uint8_t wifi_station;          /* 0 SoftAP; 1 station */
    char ssid[33], password[65];  /* validazione bounded, mai loggare segreti */
    uint16_t port;                /* default 3333 */
} RadioConfig;
typedef enum { RADIO_DATA, RADIO_CONNECTED_EVENT,
               RADIO_DISCONNECTED_EVENT } RadioEventKind;
typedef struct {
    uint32_t generation;
    uint8_t kind, transport, length, data[64];
} RadioEvent;
typedef struct {
    uint32_t generation;
    uint8_t state, connected;
    ErrorCode error;
} RadioStatus;

ErrorCode hal_radio_enable(uint8_t on);
ErrorCode hal_radio_connect(RadioTransport transport, const RadioConfig *config);
ErrorCode hal_radio_send(RadioTransport transport, uint32_t generation,
                        const uint8_t *bytes, uint16_t length, uint16_t *sent);
ErrorCode hal_radio_receive(RadioEvent *event);  /* polling non bloccante */
ErrorCode hal_radio_status(uint8_t *enabled);  /* preserva firma HAL-01 */
ErrorCode hal_radio_link_status(RadioTransport transport, RadioStatus *status);
ErrorCode hal_radio_disconnect(RadioTransport transport, uint32_t generation);
```

RX usa una sola coda bounded interna alla HAL; Comm la drena con receive non
bloccante e quota per giro. Non esporre una seconda coda alla stessa sessione.
TCP smette di leggere quando la coda è piena; BLE rifiuta la write con risposta
oppure disconnette se non può segnalare backpressure. Nessun byte perso viene
accettato come continuità del flusso. Riservare spazio agli eventi di perdita
link e svuotare la generazione precedente prima della riconnessione.
Enable non prova una connessione; connect ammette l'avvio asincrono. Ogni nuova connessione cambia generation; vecchi
byte, disconnect e completamenti non possono chiudere una nuova sessione.
Send restituisce quanti byte sono stati davvero accettati. Zero/busy conserva
il suffisso per il prossimo giro, non ripete l'operazione applicativa.
Nessuna attesa socket/ATT nel contesto Safety/Runtime/Comm, nessun flash in
callback Wi-Fi/BLE. Disable/disconnect annullano tutto il lavoro della vecchia
generazione. Le firme di sicurezza vanno definite separatamente (sotto).

FlowChannel aggiunge WIFI/BLE; la gestione di loader, Status, log, KeepAlive,
CRC, deduplica COM-04 e timeout COM-05 è comune. Un solo controller: USB già
collegata logicamente ha precedenza su una richiesta radio; una radio non può
sostituirla con Hello. CAN tunnel resta una destinazione, non un collegamento
radio alternativo. Proprietà, epoch, reply/notifiche e disconnessioni devono
riferirsi al trasporto effettivamente titolare, non al solo bit USB connected.
Il gateway radio autorizzato può inoltrare richieste CAN come USB: verifica e
rimuove la sicurezza radio prima del tunnel, la riapplica sulle risposte al PC.
I firmware Begin/Chunk/End restano staging sul gateway fisico, senza secondo hop.

## Abbinamento e anti-replay RAD-04

Default radio spenta; configurazione/abbinamento/revoca attraverso USB fisica.
Nessuna chiave di default, derivata dal solo UID o fissa nel binario. Codice di
abbinamento con almeno 128 bit casuali, mostrato una sola volta al proprietario
USB e trasferito al client; un PIN breve non è una PSK resistente ad attacchi
su un MAC registrato. PSK di 32 byte derivata con funzione standard documentata.
Le primitive appartengono alla famiglia HAL/platform, non ai moduli che usano SDK.

Dopo un challenge fresco della scheda, sessione casuale 64 bit, chiave derivata
per sessione/direzione; Frame.security contiene sessione LE64, contatore LE64 e
MAC SHA-256 troncato a 16 byte (totale 32). Il MAC copre versione/direzione,
UID e Frame canonico con campo tag azzerato. Confronto constant-time. Su radio
rifiutare codifiche non canoniche/ambigue; verificare MAC e contatore prima di
qualsiasi handler, deduplica, inoltro o aggiornamento dell'ultimo KeepAlive.
Contatori TX/RX separati e strettamente crescenti, senza wrap; nuova sessione
prima del limite. Reinvio legittimo usa contatore nuovo e stesso request_id:
COM-04 può restituire la risposta conservata senza rieseguire. Il pacchetto
registrato identico è scartato, anche dopo riconnessione/riavvio. Notifiche e
risposte sono protette nella direzione opposta. USB/CAN mantengono security vuoto.
Il MAC non cifra il corpo: riservatezza radio fornita da WPA2 e BLE cifrata;
non dichiarare cifratura applicativa end-to-end che non è stata implementata.

Credenziali persistenti: chiave riservata 0x0070, nessun conflitto con record
firmware 0x0053. Devono essere cifrate; non salvare root plaintext accanto al
ciphertext né usare UID pubblico come chiave di cifratura. Backend ESP con NVS
protetta da hardware/provisioning verificabile; senza protezione richiesta,
persistenza fallisce chiusa e radio autenticata non diventa operativa con chiavi
non protette. Preparare schema di provisioning e backend simulato nei RAD-02..04;
non bruciare eFuse o cambiare protezioni flash come effetto implicito del comando
pairing. Eventuale provisioning irreversibile è separato, alla fase finale e
con autorizzazione esplicita. Il solo build non prova protezione delle chiavi.

La piattaforma S3 supporta NVS cifrata con schema basato su HMAC/eFuse; la root
resta hardware e deve essere già provisionata con lo scopo corretto. La prima
implementazione deve verificare quello stato e restituire errore se assente,
mai sostituirlo con una chiave pubblica o scriverlo automaticamente.
[NVS encryption S3](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/storage/nvs_encryption.html),
[HMAC S3](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/peripherals/hmac.html).

La NVS esistente contiene impostazioni e calibrazioni in chiaro: non attivare
implicitamente la cifratura della partizione di default e non cancellarla per
migrare le credenziali radio. Proposta: partizione NVS radio privata nella zona
flash attualmente libera, inizializzata cifrata esplicitamente con root HMAC;
verificare offset/spazio e migrazione nella RAD-04, mantenendo fermi gli offset
degli slot e delle partizioni esistenti. Se la vecchia tabella partizioni non
la espone, il backend radio resta indisponibile senza impedire l'avvio USB/CAN.
Il reset di fabbrica deve revocare anche questa partizione, mantenendo protetta
la calibrazione. Tabella partizioni e provisioning restano verifiche finali
separate dal semplice aggiornamento dell'applicazione via USB/CAN.

## Sonda isolata e misure ancora da raccogliere

Sorgente isolata RAD-01: work/radio-spike/main/bench_radio.c nel task Codex,
NON platform/esp32s3 della produzione. ESP-IDF 5.5.4, NimBLE + Wi-Fi AP WPA2,
echo TCP 3333 per generare carico esterno; GAP/GATT standard di NimBLE per
connessione BLE. Nome AP/credenziali pubblici della sola sonda, mai credenziali
di produzione. Nessuna cancellazione automatica NVS, cambio slot o scrittura
eFuse. Non contiene il protocollo Flow né la sicurezza RAD-04.

CSV prodotti solo quando eseguita sul micro:

| Record | Misura | Stato attuale |
|---|---|---|
| MEM | heap interno libero/minimo/blocco massimo, PSRAM, numero task | NON MISURATO |
| CPU | intervallo us e delta idle per core, contatori ESP timer | NON MISURATO |
| ADC | 100 conversioni per pin: successi, timeout, altri errori, ultimo raw e durata | NON MISURATO |
| traffico TCP/BLE | carico e latenza con client esterno, disconnessione/backpressure | NON MISURATO |

Confrontare radio-off, Wi-Fi AP, Wi-Fi+BLE, client connessi e traffico simultaneo,
poi disconnessione/disable e recupero delle risorse. CPU busy per core =
1 - delta_idle/intervallo_us, solo con snapshot valido e contatori coerenti;
non inferire CPU ESP dal tempo dei test PC. Memoria linkata e dimensione del
binario sono evidenza diversa dal picco heap durante uso reale.

Nel firmware completo ripetere con carico VM massimo, capture/recorder,
192 sottoscrizioni CAN e aggiornamento firmware. Non ridurre le capacità
pubblicizzate per nascondere la memoria usata dalla radio; se manca memoria,
correggere allocazioni e riportare i vincoli effettivi. Il budget pieno è già
un audit obbligatorio distinto dai test della demo entro 2 MiB.

## File per i ticket successivi e accettazione

RAD-02: hal/radio/include/hal_radio.h; platform/sim/hal_radio_sim.c;
platform/esp32s3/hal_radio_esp32s3.c e radio_wifi.c; CMake/Kconfig dedicati;
middleware/flow_channel radio ingress/egress e ownership; nuovi controlli
radio configurabili solo da USB; tools/flow_cli.py client TCP. Test parziali,
reconnect/generazione, backpressure, caricamento e firme dei messaggi uguali USB.

RAD-03: platform/esp32s3/radio_ble.c, GATT RX/TX, gestione MTU/notifiche;
client BLE in tools con dipendenza opzionale. Test stream frammentato, Status,
disconnessione a metà Frame, vecchi callback e una sola sessione Flow.

RAD-04: middleware/flow_channel/radio_security.c; primitive HAL crypto/random/
storage cifrato, messaggi challenge/configurazione/abbinamento/revoca; CLI;
test vettori noti, tag alterato, replay, nuovo counter con request_id vecchio,
riavvio, direzione/trasporto sbagliati, chiavi persistenti e provisioning assente.
Misurare anche il costo del MAC e testare che richieste non autenticate non
provochino azioni, notifiche riservate o rinnovo del link.

Non si considera accettato l'insieme senza misure reali memoria/CPU/coexistence,
prove ADC2/Safety e cifratura persistente verificata. Queste prove sono rinviate
alla fase finale su istruzione dell'utente; la proposta non fabbrica un esito.


### Evidenza di sola compilazione dello spike · 14 dicembre 2026

Compilato con ESP-IDF 5.5.4 per ESP32-S3, Wi-Fi+NimBLE e coexistence abilitati.
Log /tmp/rad103-spike-verified-build.log, sezioni ELF /tmp/rad103-spike-verified-sections.log.
Binario 0xe8c10 = 953360 byte, entro la partizione app isolata da 1 MiB.
ELF .dram0.data 21772 B e .dram0.bss 16936 B; .iram0.text 112679 B.
Questi sono dati statici del solo spike, NON heap a radio accesa né memoria
disponibile del firmware completo. Nessun dato CPU o ADC è stato misurato.

La sonda standalone usa la tabella partizioni ESP-IDF di default, diversa da
quella della produzione. Non eseguire il comando flash suggerito dal build
sopra la scheda di lavoro senza backup e piano di ripristino alla fase finale.
Il sorgente resta fuori dalla repo di produzione. probe.py prepara carico echo
TCP e connessione GAP BLE opzionale (bleak separato), controlla i byte ritornati
e riporta latenza/throughput del client. Verificati sintassi e --help; NON è
stato eseguito contro una scheda e non valida ancora il protocollo Flow radio.

## Fondamenta radio verificate · 15 dicembre 2026

Implementati nel firmware il nucleo HAL con code limitate e generazioni delle
connessioni, il trasporto TCP condiviso POSIX/lwIP e il backend Wi-Fi ESP32-S3.
La radio resta spenta all'avvio e non entra ancora nei gestori Flow: proprietà
del canale, autenticazione, protezione replay e BLE di produzione restano aperti.
Questo avanzamento non chiude RAD-02..04 e non cambia il checkpoint 102/106.

La compilazione Wi-Fi ha richiesto la revisione della memoria: metadati usati
solo dai task in PSRAM, quattro Frame duplicati eliminati, verificatore con
rappresentazione compatta senza ridurre limiti o riserva di 8192 byte.
Test massimo: avvio 2000663 B, picco verifica 2088126 B entro 2 MiB; il caso
combinato 192 sottoscrizioni CAN attive + programma massimo + radio resta aperto.
Buffer IRQ/RMT conservati in memoria interna.

Verifiche software: SIM 78/78, UBSan 78/78, gruppi concorrenti nativi 25/25,
TCP loopback nativo 1/1; compilazioni ESP32 board/bench/demo superate.
Questi risultati non sono misure fisiche: memoria libera, CPU, ADC2 e radio
sulla scheda restano NON MISURATI. Il difetto intermittente CAN/lettura corrente
resta da indagare anche se quest'ultima esecuzione passa.

## Autenticazione dei Frame · 15 dicembre 2026

Implementato il profilo MAC canonico proposto sopra, con HMAC-SHA-256,
chiavi distinte per direzione, sessione/challenge freschi e contatori senza wrap.
La verifica rifiuta codifiche ambigue e replay prima di ammettere un messaggio.
Nessuna copia aggiuntiva di Frame: codifica nanopb direttamente nel MAC.
Client Python e peer C di prova concordano anche con payload binari da512byte;
alterazioni, messaggi ripetuti e campi duplicati/ignoti vengono scartati.
Suite SIM79/79 e UBSan79/79; nuove prove Python e incrociate passate separatamente
anche in modalità nativa; tre firmware ESP32 compilati.
Dettagli riproducibili: middleware/flow_channel/RADIO_SECURITY.md.
Abbinamento, challenge hardware autenticato, persistenza protetta, proprietà
del canale e dispatch Wi-Fi/BLE restano da integrare: radio spenta all'avvio,
RAD-02..04 aperti, checkpoint102/106. Nessuna prova sulla scheda eseguita.

## Credenziali radio protette · 15 dicembre 2026

Implementata una partizione NVS radio_sec separata,24KiB a0x374000, senza
spostare dati esistenti. PSK32byte a chiave logica0x0070; le API KV ordinarie
la rifiutano. Il micro usa AES-XTS con chiavi derivate dall'HMAC hardware:
richiede BLOCK_KEY3 già predisposto con scopo HMAC_UP e protezioni di lettura,
scrittura e scopo. Il firmware non programma eFuse né ripiega su chiavi fisse,
UID o salvataggio in chiaro; defaultNVS e calibrazioni restano indipendenti.
La predisposizione fisica del root resta alla fase finale autorizzata.

Il ripristino KV revoca prima lo storage radio, preservando0x60..0x6F.
Letture casuali ammesse solo con RF Wi-Fi attivo; una variazione di operazione
prima/durante la lettura annulla i byte. Nessuna sorgente di entropia SAR ADC
viene accesa. La simulazione non prova cifratura o qualità casuale hardware.
Sette casi credenziali/entropia e cinque casi compilando il vero sorgente ESP
contro un confine SDK ristretto passano suSIM, UBSan e nativo. Compilazioni
board/bench/demo superate. SuiteSIM83/83; successive prove UBSan di rete
interrotte da sospensioni del Mac vengono registrate e ripetute separatamente.
Il difetto nativo CAN/chiusura processi resta da indagare.

Specifiche e limiti: platform/radio_core/CREDENTIALS.md. Pairing, challenge
autenticato, proprietà Flow, revoca delle sessioni RAM e BLE restano da integrare.
Radio spenta all'avvio, checkpoint102/106 invariato. Nessun flash/test fisico.

## Nucleo abbinamento e prova reciproca · 15 dicembre 2026

Implementati servizio C e client Python: codice casuale128bit via proprietario
USB, PSK32byte derivata e salvata prima di restituire il codice. Sostituzione e
revoca cancellano prima le sessioni RAM; commit ambiguo + revoca fallita bloccano
nuove autenticazioni finché una revoca esplicita riesce.
Entrambi i peer contribuiscono un nonce casuale32byte; tre prove HMAC distinte
coprono UID, sessione, trasporto e i due nonce. Il client verifica la propria
sfida fresca: una vecchia risposta della scheda non autentica un nuovo client.
Timeout5s, generazioni HAL, nessun refresh da duplicati, nessun reset dei contatori
da replay dell'handshake completato. Specifica esatta: RADIO_PAIRING.md.

Nove gruppi mirati SIM/UBSan/nativi e compilazioni ESP32 board/bench/demo superati;
scambio C/Python con veri confini HAL simulati, payload512byte, riconnessione,
replay e revoca. Disponibile firma di risposte cache non ancora protette, da
invocare solo dopo la selezione della coda: la relativa integrazione Flow resta
aperta. Anche prova CAN nativa passata una volta con diagnostica delle chiusure,
senza dichiarare risolto il difetto intermittente.

Restano protobuf/comandi CLI, permessi USB, proprietario Flow unico, coda/firma
radio, instradamento CAN, BLE cifrata e invalidazione al factory reset.
Non sono ancora comandi wireless utilizzabili: radio spenta all'avvio,
checkpoint102/106 invariato, nessun flash o test fisico eseguito.

## Protocollo radio e gestione USB · 15 dicembre 2026

Aggiunti Frame64 RadioControl e65 RadioHandshake senza modificare10..63.
Gestione USB locale effettivamente collegata: status, avvio Wi-Fi/BLE, stop,
abbinamento e revoca. CAN rifiuta questi controlli prima di aprire il proprietario
virtuale; i controlli USB verso UID stranieri non vengono inoltrati. Password mai
restituite; codice128bit solo dopo salvataggio riuscito. In recupero sono consentiti
status/stop/revoca, non avvio o pairing; aggiornamento limita i controlli a
status/stop. Il blocco da revoca fallita sopravvive a un nuovo Hello USB.

CLI: radio-status, radio-wifi, radio-ble, radio-stop, radio-pair, radio-revoke.
Password via prompt nascosto o --password-stdin; UID nel JSON come hex64bit.
Il comando BLE reale segnala non supportato finché manca NimBLE di produzione.
Il client tipizzato verifica identità/azione/stati e non accetta codici su errori.

Il confronto canonico rifiuta duplicati, campi ignoti, varint sovralunghi e stringhe
troncate da NUL. I ruoli handshake e le lunghezze32byte sono verificati; prove
C/Python usano ora i protobuf effettivi. SIM11/11, UBSan11/11, nativo7/7 mirati e
compilazioni board/bench/demo superati; ulteriori prove recupero SIM/UBSan2/2.
Nessuna nuova certificazione di suite completa o hardware viene dedotta.

Specifiche: middleware/flow_channel/RADIO_PROTOCOL.md e tools/FLOW_CLI.md.
Mancano ancora round RF, proprietà Flow, firma della coda/cache e instradamento
Wi-Fi/CAN, BLE cifrata e lifecycle factory reset. I comandi gestiscono la radio
via USB ma NON sono ancora un collegamento Flow wireless utilizzabile.
Radio spenta all'avvio, checkpoint102/106; nessun flash/eFuse/test fisico eseguito.

La chiave salvata viene riletta e confrontata prima di restituire il codice.
Lettura fallita o scrittura corrotta confermata revocano il candidato e non
pubblicano il codice; cinque gruppi finali passano SIM/UBSan/nativo.
Client CLI:70 casi Python, password stdin non ripetuta e UID64bit in hex.
Compilazioni finali: /tmp/rad-control-readback-*-build.log.


### Integrazione Flow radio autenticata — 15 dicembre 2026

Collegati eventi HAL a Comm, handshake canonico, MAC prima di dedup/keepalive, Hello per acquisire l'unico proprietario, priorità USB, firme dopo la selezione TX e cache senza firme. Pacchetti parziali protetti, riconnessione con chiavi nuove, inoltro CAN e risposte/notifiche rifirmate. Reset e OTA locale completata bloccano il normale traffico radio e attendono risposta finale e drenaggio prima del riavvio. Budget558byte unsigned; pagine adattate, Samples512byte preservati.

13casi sul percorso Flow/HAL e regressioni mirate SIM/UBSan superati, code concorrenti native2/2, tre compilazioni ESP32 superate. Il nuovo include esplicito corregge anche la ricompilazione dei12test SetRows tardivi, ora eseguiti sul sorgente attuale con arresto immediato in caso di errore di build. Nessuna prova fisica.

Wi-Fi usa il backend TCP reale; BLE resta un modello SIM e il backend ESP risponde NOT_SUPPORTED. Mancano ancora client TCP, NimBLE cifrato, verifica end-to-end delle applicazioni/OTA radio-CAN, RAM massima192sottoscrizioni+codice+VM+RF, gli altri audit aperti e tutte le prove sulla scheda. Checkpoint complessivo102/106 invariato.


### Client TCP e prova firmware completa — 15 dicembre 2026

Implementato Client/CLI TCP con UID del gateway obbligatorio e codice128bit nascosto o da stdin, handshake reciproco, nonce OS fresco, verifica MAC prima di callback e ritrasmissioni con stesso id ma contatore nuovo. Nessun fallback in chiaro; EOF chiude la sessione, senza ripetere comandi su una nuova connessione. Gestione radio riservata all'USB fisico.

Nove prove TCP reali contro i cinque contesti firmware e il socket pump condiviso passano su SIM/UBSan: righe, cattura512byte, loader797byte a più blocchi, cache, riconnessione, attesa proprietario USB, UID/codice errati, CLI con codice stdin, disconnessione, reset con errore di revoca e OTA locale con ACK prima del riavvio/trial simulato. Suite client86casi e gruppi nativi mirati3/3 superati. L'immagine OTA è un modello software: nessuna prova di esecuzione ESP, flash o perdita di alimentazione.

Mancano ancora NimBLE cifrato, verifica completa radio-CAN di applicazioni/OTA, massimo RAM192sottoscrizioni+codice+VM+RF, gli altri audit aperti e tutte le prove sulla scheda. Checkpoint102/106 invariato. Nessun flash, eFuse o test fisico eseguito.


### Backend BLE ESP32 — 15 dicembre 2026

Implementato il backend NimBLE GATT: una connessione periferica, Secure
Connections con autenticazione e chiave 128 bit, scritture confermate e notifiche
limitate a MTU-3/244 byte. Niente passkey predefinita, fallback legacy o chiavi
debug/persistenza SMP. Il PIN deriva dalla credenziale privata e dall’UID; PAIR
USB lo restituisce al PC per il dialogo del sistema operativo. Le prove Flow
reciproche e il MAC restano obbligatori dopo la cifratura del collegamento.
Callback isolate dal dispatcher, generazioni connessione/operazione, revoca,
backpressure atomica e arresto host prima della deinizializzazione. Un errore
SDK non riavvia l’epoca fallita. Entropia anche dal controller BLE con controllo
del ciclo di vita, senza inizializzare ADC/SAR. Radio spenta all’avvio.

Eliminate tre copie di Frame da 4752 byte usando il contenitore condiviso;
batch Values conservato nella dimensione di otto già imposta dal flusso.
Nessuna riduzione di protocollo, capacità VM, codice, acquisizione o nodi CAN.
La compilazione statica non certifica memoria libera durante l’esecuzione.

Verifica software: 12 casi sul vero sorgente BLE con modello delle sole API SDK,
profilo Python e vettore C indipendente; SIM/UBSan, regressioni Flow/credenziali/
TCP reale e tre gruppi concorrenti nativi. Compilazioni SDK board/bench/demo.
Dettagli e limiti: tools/RADIO_BLE.md. Nessuna prova fisica o flash eseguito.
Restano client desktop BLE operativo, percorso applicazioni/OTA radio-CAN,
audit 192 sottoscrizioni+programma massimo+RF, altri audit aperti e tutte le
prove su scheda. RAD-02..04 e checkpoint complessivo 102/106 ancora aperti.


### Client desktop BLE e Status — 15 dicembre 2026

Collegato il client ai servizi GATT cifrati tramite Bleak3.x opzionale
(Python3.11+). CLI --ble con indirizzo/UUID macOS, UID atteso obbligatorio,
codice privato richiesto senza eco e PIN SMP derivato per il dialogo OS.
Stesso Client e dispatcher Flow: prove reciproche legate a BLE, nuove chiavi
per connessione, Hello/proprietario unico, MAC prima di ogni risposta/callback.
Trasporti USB/TCP/BLE mutuamente esclusivi; nessun controllo radio da wireless.
Notifiche con coda limitata; frammenti MTU-3/244 scritti con risposta. Solo il
rifiuto atomico ATT0x11 viene ritentato, senza ripetere prefissi accettati;
altri errori o disconnessione chiudono la sessione. Nessuna riconnessione o
ripetizione automatica di comandi applicativi. USB conserva la priorità.

Aggiunto Status a Client e CLI per tutti i trasporti. La prova su firmware
simulato confronta la risposta BLE con lo snapshot del vero gestore USB.
Sei prove BLE con tutti i contesti firmware coprono Status, autenticazione,
righe/cattura512byte/cache, loader797byte/riconnessione, UID/codice errati,
rifiuto controlli USB e validazione argomenti. Nove prove del trasporto asincrono
coprono frammenti20/244byte, rifiuto dopo un prefisso già accettato, timeout,
overflow, disconnessione e chiusura. Suite client/codec93casi superata.
Verifiche SIM4/4 (include TCP reale), UBSan9/9 più TCP reale, nativo4/4 mirati;
compilazioni ESP32 board/bench/demo conservate. Nessun dispositivo Bluetooth
fisico usato da queste prove; l’OS GATT e i confini HAL sono modelli dichiarati.

Istruzioni: tools/RADIO_BLE.md e FLOW_CLI.md. Attendere la scadenza del vecchio
proprietario USB prima di collegarsi e conservare un Client per le operazioni
legate alla sessione. Restano applicazioni/OTA radio-CAN complete, audit memoria
massima e altri audit aperti, quindi tutte le prove fisiche finali. Checkpoint
complessivo102/106 ancora aperto. Nessun flash, eFuse o test su scheda eseguito.


### Memoria CAN/programma/radio — 15 dicembre 2026

Corretto il costo fisso delle sottoscrizioni libcanard: indice sparso a piccoli
gruppi da otto, senza ridurre gli ID0..127, senza allocatori esterni al vero
O1Heap16KiB e preservando replay, timeout, CRC, payload pendenti e rilascio.
La variante iniziale con vettore contiguo grande è stata scartata: non poteva
riallocare tutti128nodi nel vero16KiB. La versione a gruppi passa cinque prove
dirette, comprese allocazioni fallite e spostamento di payload in corso.
La modifica locale alla libreria fissata è esplicita in LOCAL_CHANGES.md.

Il ponte ora riserva16slot di protocollo oltre192applicativi: i nove servizi
attivi all’avvio rendevano insufficiente il vecchio totale200. Nessuna capacità
applicativa viene ridotta. La lista topologica conserva snapshot e richiesta
compatta, ricostruendo le pagine nel Frame condiviso: recuperati4752byte PSRAM.
Il verificatore riprova solo OOM del formato denso usando ID compatti senza
perdita, liberando prima tutti i blocchi e condividendo il limite20milioni di
passi. Nessun indebolimento di tipi/ritorni; riserva8192byte controllata anche
prima di scratch e tabella. Verificato un grafo con301stati a tre budget <=2MiB.

Caso combinato reale nel simulatore: avvio firmware completo,192sottoscrizioni
con trasferimenti CAN effettivamente ricevuti, Wi-Fi/BLE+PAIR tramite Flow USB,
tutti i buffer fissi e verifica65535byte in tre forme. Dopo la pressione di
memoria tutti192ricevitori accettano nuovi valori/TID. Conteggio richieste raw:
avvio1986911B;192+radio+1024B di limiti compilati per i due backend2017423B;
picco2088950B su2097152B, differenza8202B. Questo non include overhead o misure
fisiche SDK. Il vecchio caso di riserva14KiB per storici è separato: non prova
la contemporaneità di tutti gli storici tardivi e del massimo grafo tipizzato.
La verifica massima completa resta aperta insieme al carico reale radio-CAN.

Suite SIM completa95/95, poi nuova regressione budget mirata2/2; UBSan11/11
mirati più9/9 finali (incluse reti OTA, interruzione/corruzione e TCP/BLE client);
nativo5/5 mirati. Compilazioni ESP board/bench/demo superate. Dal vero ELF32bit:
CanSubscription72B, RxSubscription48B, sessione32B, chunk264B, WiFi240B, BLE96B.
Controllo ripetibile: tools/audit_esp_memory.py; dettagli e limiti in
platform/radio_core/MEMORY.md. Non confondere margine del linker con heap libero.
Restano heap interno dinamico SDK, stack/overhead/frammentazione, CPU/radio/ADC2
sulla scheda; applicazioni/OTA radio-CAN complete e altri audit aperti.
Checkpoint102/106 invariato. Nessun flash, eFuse o test fisico eseguito.


### Storici CAN reali e verificatore compatto —15 dicembre2026

Il test combinato non usa più soltanto il vecchio margine sintetico: attiva
le vere tabelle di rotta, quarantena TID dei comandi e del tunnel, tutte cinque
le sottoscrizioni di risposta dei servizi interni, e la cache reale64risultati
mediante richiesta CAN ricevuta dal vero gestore. La prova verifica separatamente
che proprio la richiesta ricevuta allochi la cache. Il confine inventario del
test risolve UID/nodo/lifetime nella vera tabella management, senza sostituire
il dispatcher o la gestione comandi. Le allocazioni reali aggiungono11832byte.

Ridotta memoria temporanea del verificatore senza ridurre il programma:
confini istruzione con primo confine valido ogni256byte e decodifica esatta
limitata del segmento (7936byte recuperati al massimo); lavoro pendente con
un bit per blocco leader e ricerca inversa del PC (5461byte recuperati nella
catena JMP massima). Controlli su operandi, ritorni, tipi e join invariati;
nessuna modifica a VM/buffer/capacità/storici. Tutto il lavoro usa il precedente
limite20milioni e i punti heartbeat; limite e watchdog non diventano errori
semantici tramite una prova annidata. Riserva8192byte invariata.

Caso firmware simulato:192ricevitori ancora attivi, tutti questi storici,
Wi-Fi/BLE+PAIR e limiti dei backend reali, buffer fissi e verifica65535byte in
tre forme. Stato persistente2029255B; picco2088170B/2097152B, differenza8982B.
Tutti192accettano nuovi valori/TID dopo la pressione di memoria. Prove aggiunte
per istruzione lunga a cavallo di byte256 e due capitoli nello stesso segmento:
salti validi accettati, ogni salto dentro un operando rifiutato. Resta separata
la prova301stati tipizzati, non dimostrata simultaneamente con tutti gli storici.

Suite SIM completa95/95, UBSan13/13mirati; rifiniture finali4/4SIM e4/4UB più
prova specifica di allocazione cache. Nativo4/4mirati, compilazioni ESP32
board/bench/demo superate. Nessuna certificazione dell’intero nativo/ASan,
nessuna misura fisica di heap SDK/overhead/frammentazione/CPU o di RF/ADC2.
Dettagli aggiornati in platform/radio_core/MEMORY.md. Restano applicazioni/OTA
radio-CAN complete, audit più ampi e altri audit aperti. Checkpoint102/106 ancora
aperto; nessun flash, eFuse o test su scheda eseguito.


### Percorso TCP radio-CAN completo nel software —15 dicembre2026

Sei nuove prove con tre processi firmware indipendenti collegano il Client TCP
reale, abbinamento/prove reciproche/MAC, socket del kernel e pump POSIX/lwIP,
ponte CAN, topologia/caricatori/VM e aggiornamento firmware. La configurazione
radio e PAIR passano dal vero Flow USB, poi USB viene scollegata. Nessun handler
alternativo, inventario precompilato o prova accettata manualmente. Il wrapper
del socket serve soltanto a far avanzare il tempo cooperativo: i byte percorrono
la vera connessione locale e tutti i gestori sono sorgente di produzione.

Applicazione: topologia applicata al gateway e alla remota, programmi caricati e
avviati su entrambe, temperatura verso LED remoto, notifiche CAN rifirmate e
Status autenticato. Stop remoto con MAC errato rifiutato; lo stesso corpo con
firma valida ferma realmente la VM e isola la riga, poi Start esplicito riparte.
Perdita della sorgente spegne il LED con qualità irraggiungibile. Le sessioni
fisiche vengono cambiate tra operazioni, con nuove prove e chiavi.

OTA: immagine modello10KiB verso due remote, conferma SHA dopo riavvio sano,
gateway elencato nel mezzo ma aggiornato/riavviato per ultimo, risposta finale
firmata prima della chiusura. Casi distinti di CAN interrotto, immagine corrotta,
avvio bloccato/rollback e vera chiusura del peer radio: il piano non prosegue
sulle altre schede o sul gateway; dopo disconnessione termina soltanto il target
corrente. Tutti i processi hanno limite raw2MiB e orologi locali/riavvii diversi.

SIM9/9mirati (sei radio-CAN più tre percorsi USB originali); UBSan6/6radio-CAN.
Controllo positivo Stop/riavvio rifinito e ripassato SIM/UB. Nessuna modifica C
alla produzione richiesta per queste prove; modificati solo fixture e documenti.
Dettagli e limiti in test/radio_stream/RADIO_CAN.md. Le prove a tre schede usano
TCP, non dimostrano ogni combinazione BLE/multischeda. Non sono misure fisiche
RF/CAN/ADC2, tempi sensore o esecuzione ESP dell’immagine modello. I test BLE
locali/client/backend restano evidenze separate. Altri audit e gate hardware
restano aperti, compreso massimo stato tipizzato/carico e heap interno SDK.
Checkpoint102/106 invariato. Nessun flash, eFuse o test su scheda eseguito.
