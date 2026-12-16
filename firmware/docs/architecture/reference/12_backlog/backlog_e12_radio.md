---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-15
tags: [backlog, firmware, implementazione, epic/e12]
---

# 12.13 · Backlog · E12 Wi-Fi e Bluetooth (futuro)

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e11_aggiornamento_firmware]]

> **Milestone:** Flow collegato senza cavo, stessi messaggi della USB.

**Prima di questo epic:** [[backlog_e4_canale_caricatore|E4 Canale Flow e caricatore]]. Ticket: 4 · punti: 16.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 103 | [[backlog_e12_radio#RAD-01 · Studiare la HAL radio\|RAD-01]] · Studiare la HAL radio | spike | bassa | 3 | HAL-01 |
| 104 | [[backlog_e12_radio#RAD-02 · Collegare Flow via Wi-Fi\|RAD-02]] · Collegare Flow via Wi-Fi | story | bassa | 5 | RAD-01 · COM-05 |
| 105 | [[backlog_e12_radio#RAD-03 · Collegare Flow via Bluetooth\|RAD-03]] · Collegare Flow via Bluetooth | story | bassa | 5 | RAD-01 · COM-05 |
| 106 | [[backlog_e12_radio#RAD-04 · Abbinare i dispositivi e bloccare i messaggi ripetuti\|RAD-04]] · Abbinare i dispositivi e bloccare i messaggi ripetuti | story | bassa | 3 | RAD-02 |

## Dipendenze

```mermaid
flowchart LR
    RAD_01["RAD-01"]
    RAD_02["RAD-02"]
    RAD_03["RAD-03"]
    RAD_04["RAD-04"]
    HAL_01 --> RAD_01
    RAD_01 --> RAD_02
    COM_05 --> RAD_02
    RAD_01 --> RAD_03
    COM_05 --> RAD_03
    RAD_02 --> RAD_04
    COM_05["COM-05"]:::fuori
    HAL_01["HAL-01"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## RAD-01 · Studiare la HAL radio

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| spike | E12 Wi-Fi e Bluetooth (futuro) | bassa | 3 | [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]] | [[backlog_e12_radio#RAD-02 · Collegare Flow via Wi-Fi\|RAD-02]] · [[backlog_e12_radio#RAD-03 · Collegare Flow via Bluetooth\|RAD-03]] |

**Obiettivo.** Capire come realizzare la famiglia HAL radio (Wi-Fi e BLE) sul micro e cosa cambia per le righe analogiche; risultato: una nota con proposta, nessun codice da unire.

**Da leggere prima.** [[canale_1_collegamento#Un canale, più trasporti]] · [[interfacce_blocchi#HAL (famiglie)]] · [[mappa_hardware_backbone#Righe]]

**Dove.** nota nel vault

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `VAULT_ARCHITETTURA_FIRMWARE/11_implementazione/` (nota) | pagina nuova con: firme C della famiglia `radio` (al posto delle 2 di [[backlog_e1_hal_bsp#HAL-01 · Scrivere le interfacce della HAL\|HAL-01]]), memoria e carico misurati, effetto sulle righe dell'ADC2, proposta di file per [[backlog_e12_radio#RAD-02 · Collegare Flow via Wi-Fi\|RAD-02]]..04 |
| `platform/esp32s3/bench/bench_radio.c` (solo nel ramo dello spike) | prove di Wi-Fi e BLE |

**Strutture.** Nessuna struttura nuova.

**Funzioni**

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `radio_enable` · `radio_connect` · `radio_send` · `radio_receive` · `radio_status` | — | — | — |

**Algoritmo**

```mermaid
flowchart LR
    A["Prove sul micro"] --> B["Memoria e carico"] --> C["Effetto sulle righe UP3…UP8"] --> D(["Nota con proposta"])
```

**Passi suggeriti.**
1. Prova Wi-Fi e BLE.
2. Misura di memoria e carico.
3. Nota.

**Valori.** D55 · D76.

**Non fare.** Codice di produzione.

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| spike chiuso | — | nota nel vault con proposta e rischi |

**Fatto quando.** Test al PC verdi + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

### Stato RAD-01 · 14 dicembre 2026

Preparata [[spike_hal_radio|proposta HAL radio]] con firme C, ownership Flow,
Wi-Fi TCP, BLE/NimBLE, abbinamento e anti-replay, vincoli ADC2 e persistenza
cifrata. Compilata una sonda standalone Wi-Fi+BLE per ESP32-S3 con ESP-IDF5.5.4:
953360byte; NON collegata alla produzione. Dati statici di link separati dalle
misure runtime. Flash, memoria/CPU reali e coesistenza ADC/radio NON misurati,
rinviati alla fase finale dall'utente. Lo spike hardware non è dichiarato chiuso;
la nota permette di proseguire con l'implementazione software RAD-02..04 senza
fabbricare misure. Nessun eFuse/provisioning o cambio di partizione eseguito.

## RAD-02 · Collegare Flow via Wi-Fi

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E12 Wi-Fi e Bluetooth (futuro) | bassa | 5 | [[backlog_e12_radio#RAD-01 · Studiare la HAL radio\|RAD-01]] · [[backlog_e4_canale_caricatore#COM-05 · Gestire collegamento e scollegamento di Flow\|COM-05]] | [[backlog_e12_radio#RAD-04 · Abbinare i dispositivi e bloccare i messaggi ripetuti\|RAD-04]] |

**Obiettivo.** Flow si collega alla scheda via Wi-Fi con gli stessi messaggi della USB; per il resto del firmware è solo un altro canale.

**Da leggere prima.** [[canale_1_collegamento#Un canale, più trasporti]] · [[dati_2_protocollo_flow#Regole]]

**Dove.** `platform/<micro>/` famiglia `radio` + `middleware/flow_channel`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| da scrivere alla chiusura di [[backlog_e12_radio#RAD-01 · Studiare la HAL radio\|RAD-01]] | file e firme li decide lo spike; finché non c'è la nota il ticket resta bloccato |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `send` (canale Wi-Fi) | messaggio | — | `COM_*` |

**Algoritmo**

```mermaid
flowchart LR
    F["Flow"] -- Wi-Fi --> R["HAL radio"] --> C["Canale Flow"] --> S["Smistamento uguale alla USB"]
```

**Passi suggeriti.**
1. Trasporto Wi-Fi.
2. Stesso canale.

**Valori.** D76. · dettagli da definire nello spike [[backlog_e12_radio#RAD-01 · Studiare la HAL radio|RAD-01]]

**Non fare.** MQTT (versioni successive).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| Flow su Wi-Fi | caricamento di un programma | uguale alla USB |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## RAD-03 · Collegare Flow via Bluetooth

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E12 Wi-Fi e Bluetooth (futuro) | bassa | 5 | [[backlog_e12_radio#RAD-01 · Studiare la HAL radio\|RAD-01]] · [[backlog_e4_canale_caricatore#COM-05 · Gestire collegamento e scollegamento di Flow\|COM-05]] | — |

**Obiettivo.** Flow si collega via BLE con gli stessi messaggi.

**Da leggere prima.** [[canale_1_collegamento#Un canale, più trasporti]]

**Dove.** `platform/<micro>/` famiglia `radio` + `middleware/flow_channel`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| da scrivere alla chiusura di [[backlog_e12_radio#RAD-01 · Studiare la HAL radio\|RAD-01]] | file e firme li decide lo spike; finché non c'è la nota il ticket resta bloccato |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `send` (canale BLE) | messaggio | — | `COM_*` |

**Algoritmo**

```mermaid
flowchart LR
    F["Flow"] -- BLE --> R["HAL radio"] --> C["Canale Flow"]
```

**Passi suggeriti.**
1. Trasporto BLE.

**Valori.** D76. · dettagli da definire nello spike [[backlog_e12_radio#RAD-01 · Studiare la HAL radio|RAD-01]]

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| Flow su BLE | `Status` | risposta uguale alla USB |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## RAD-04 · Abbinare i dispositivi e bloccare i messaggi ripetuti

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E12 Wi-Fi e Bluetooth (futuro) | bassa | 3 | [[backlog_e12_radio#RAD-02 · Collegare Flow via Wi-Fi\|RAD-02]] | — |

**Obiettivo.** Sui canali senza cavo serve l'abbinamento e una protezione contro i messaggi ripetuti; USB e CAN non cambiano.

**Da leggere prima.** [[dati_2_protocollo_flow#Regole]]

**Dove.** `middleware/flow_channel`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| da scrivere alla chiusura di [[backlog_e12_radio#RAD-01 · Studiare la HAL radio\|RAD-01]] | file e firme li decide lo spike; finché non c'è la nota il ticket resta bloccato |

**Strutture.**
- Campo sicurezza opzionale: [[dati_2_protocollo_flow#Regole]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| abbinamento | codice | chiave salvata cifrata | `COM_*` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Messaggio senza cavo"]) --> B{"Abbinato e nuovo?"}
    B -- no --> X(["Scarta"])
    B -- sì --> C(["Smista"])
```

**Passi suggeriti.**
1. Abbinamento.
2. Contatore anti-ripetizione.

**Valori.** D76. · dettagli da definire nello spike [[backlog_e12_radio#RAD-01 · Studiare la HAL radio|RAD-01]]

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| messaggio registrato e rimandato | ricezione | scartato |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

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


### 15 dicembre: Client BLE verso applicazione e OTA su CAN

Sei nuove prove con tre firmware indipendenti eseguono il Client Bluetooth di
produzione e BleTransport fino al gateway/CAN: controllo radio e PAIR tramite
vera USB, poi scollegamento; prove reciproche, chiavi nuove per sessione e MAC
prima dei gestori e dei callback. L'applicazione verifica topologia/caricamento/
avvio, notifiche firmate, LED remoto, Stop con MAC errato rifiutato, controllo
positivo Stop/isolare riga/Start e perdita sorgente. OTA verifica due remote e
gateway per ultimo, prova SHA dopo avvio, risposta finale firmata, poi casi di
CAN interrotto, corruzione, avvio bloccato/rollback e vera disconnessione del peer
BLE: il piano non prosegue sulle schede successive.

Il modello sostituisce soltanto Bleak/GATT del sistema operativo e la HAL fisica
simulata, non dispatcher, inventario, prove o risultati. Scritture con risposta
e notifiche244byte trasportano i veri byte; i cinque contesti e la rete CAN
avanzano in passi100us, con accesso serializzato ai processi dal thread PC.
Non è una prova di concorrenza nativa MCU, SMP/negoziazione sicurezza o RF reale.
Tutti i processi mantengono limite raw2MiB e avvii/riavvii distinti.

Passano applicazione1/1 e OTA5/5 nel SIM; tutti6/6 passano con UBSan (126,51s).
Dettagli in test/radio_stream/RADIO_CAN.md. Modificati solo fixture/test/documenti;
codice di produzione, memoria e binari ESP32 invariati. Restano audit nativi/
ASan e prove fisiche finali di heap/CPU/ADC2/RF/stack/IRQ/cache/ACK/rollback.
Contatore102/106 invariato; nessun flash, eFuse, commit o push.

Regressione finale completa126/126 passata in394,82s, inclusi i percorsi USB,
TCP e BLE. La produzione è verificata identica al checkpoint precedente;
restano valide le compilazioni ESP32 e l'audit memoria già conservati, senza
nuove misure fisiche dichiarate. Prossimi audit nativi/ASan, poi prove fisiche.
