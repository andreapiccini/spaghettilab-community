---
tipo: backlog
livello: 12
area: []
aggiornato: 2026-12-14
tags: [backlog, firmware, implementazione, epic/e11]
---

# 12.12 · Backlog · E11 Aggiornamento firmware

[[00_indice|Indice]] · [[moc_backlog|Cap. 12 · Backlog]] · Indietro: [[backlog_e10_piu_schede]] · Avanti: [[backlog_e12_radio]]

> **Milestone:** aggiornamento via USB e via CAN, con ritorno automatico.

**Prima di questo epic:** [[backlog_e8_sistema|E8 Sistema]] · [[backlog_e10_piu_schede|E10 Più schede (CAN)]]. Ticket: 4 · punti: 16.

## Ticket in ordine

| # | Ticket | Tipo | Priorità | Stima | Dipende da |
|---|--------|------|----------|-------|------------|
| 99 | [[backlog_e11_aggiornamento_firmware#FW-01 · Ricevere il firmware via USB\|FW-01]] · Ricevere il firmware via USB | story | alta | 5 | COM-04 · HAL-10 · LED-02 |
| 100 | [[backlog_e11_aggiornamento_firmware#FW-02 · Confermare o tornare indietro al primo avvio\|FW-02]] · Confermare o tornare indietro al primo avvio | story | alta | 3 | FW-01 · SYS-01 |
| 101 | [[backlog_e11_aggiornamento_firmware#FW-03 · Aggiornare un'altra scheda dal master\|FW-03]] · Aggiornare un'altra scheda dal master | story | alta | 3 | FW-01 · CAN-04 |
| 102 | [[backlog_e11_aggiornamento_firmware#FW-04 · Aggiornarsi via CAN dalla scheda destinataria\|FW-04]] · Aggiornarsi via CAN dalla scheda destinataria | story | alta | 5 | FW-02 · CAN-01 |

## Dipendenze

```mermaid
flowchart LR
    FW_01["FW-01"]
    FW_02["FW-02"]
    FW_03["FW-03"]
    FW_04["FW-04"]
    COM_04 --> FW_01
    HAL_10 --> FW_01
    LED_02 --> FW_01
    FW_01 --> FW_02
    SYS_01 --> FW_02
    FW_01 --> FW_03
    CAN_04 --> FW_03
    FW_02 --> FW_04
    CAN_01 --> FW_04
    CAN_01["CAN-01"]:::fuori
    CAN_04["CAN-04"]:::fuori
    COM_04["COM-04"]:::fuori
    HAL_10["HAL-10"]:::fuori
    LED_02["LED-02"]:::fuori
    SYS_01["SYS-01"]:::fuori
    classDef fuori fill:#eee,stroke:#999,stroke-dasharray: 3 3
```

In grigio i ticket di epic precedenti.

---

## FW-01 · Ricevere il firmware via USB

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E11 Aggiornamento firmware | alta | 5 | [[backlog_e4_canale_caricatore#COM-04 · Ricomporre i messaggi grandi e ricordare le risposte\|COM-04]] · [[backlog_e1_hal_bsp#HAL-10 · Realizzare la memoria persistente e gli slot\|HAL-10]] · [[backlog_e5_righe_sicurezza#LED-02 · Mostrare la modalità con i LED\|LED-02]] | [[backlog_e11_aggiornamento_firmware#FW-02 · Confermare o tornare indietro al primo avvio\|FW-02]] · [[backlog_e11_aggiornamento_firmware#FW-03 · Aggiornare un'altra scheda dal master\|FW-03]] |

**Obiettivo.** Flow manda un nuovo firmware a pezzi; la scheda ferma il programma, lo scrive nello slot libero, controlla SHA-256 e hardware, e si riavvia.

**Da leggere prima.** [[interno_16_aggiornamento_firmware#Ricezione]] · [[firmware_1_slot#Slot]] · [[firmware_1_slot#Regole]] · [[firmware_1_slot#Compatibilità]] · [[firmware_2_passi#Passi]] · [[dati_10_campi_messaggi#Messaggi]] · [[scelte_implementazione#Memoria persistente (flash 4 MB)]]

**Dove.** `middleware/firmware_update`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/firmware_update/include/firmware_update.h` | `ErrorCode firmware_update_init(void);` · `ErrorCode firmware_update_confirm(void);` (la chiama il Gestore modalità quando l'avvio è completo, [[backlog_e11_aggiornamento_firmware#FW-02 · Confermare o tornare indietro al primo avvio\|FW-02]]) |
| `middleware/firmware_update/firmware_update.c` | stato `FirmwareUpdateState`; gestori `FirmwareBegin`, `FirmwareChunk`, `FirmwareEnd` (con `flow_channel_register`; i pezzi e gli `Ack` li gestisce già `flow_channel`, [[backlog_e4_canale_caricatore#COM-04 · Ricomporre i messaggi grandi e ricordare le risposte\|COM-04]]). `Begin`: `hardware` diverso dalla stringa di questa scheda (costante in `decisions.h`) → `FW_HARDWARE_MISMATCH`; dimensione > 1536 KB → `FW_INVALID_IMAGE`; programma fermato (riga "fermare il programma" qui sotto); slot libero = l'altro rispetto a `hal_boot_info`; `hal_storage_erase` dello slot. `Chunk`: `hal_storage_write`, SHA-256, `led_manager_show_mode` (modalità Aggiornamento, percentuale). `End`: SHA-256 uguale → `hal_boot_slot(slot, 1)`, `Result` ok, `hal_restart` dopo 100 ms; diverso → `FW_INVALID_IMAGE`. Scollegamento di Flow a metà → `FW_TRANSFER_INTERRUPTED`, stato iniziale |
| **fermare il programma** | `firmware_update` è nel middleware e non può usare lo scheduler (app): pubblica il topic di sistema `0x0020` `firmware_update_request` (evento, proprietario `firmware_update`, già in [[dati_9_tabelle_sistema#Topic di sistema]]; da aggiungere in `system.yaml`); il Gestore modalità (app) è iscritto e passa in modalità Aggiornamento, che ferma il programma |
| `middleware/firmware_update/CMakeLists.txt` | `REQUIRES common generated flow_channel storage checksum led_manager internal_bus system diagnostics` |
| `test/firmware_update/test_firmware_update.c` | immagine finta di 10 KB a pezzi; SHA sbagliato; hardware sbagliato |

**Strutture.**
- `FirmwareUpdateState`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `fw_begin` · `fw_chunk` · `fw_end` | dimensione, hardware · indice, dati · — | esito | `FW_INVALID_IMAGE`, `FW_HARDWARE_MISMATCH`, `FW_TRANSFER_INTERRUPTED` |

**Algoritmo**

```mermaid
flowchart TB
    A(["FirmwareBegin"]) --> B{"Dimensione e hardware ok?"}
    B -- no --> R(["Rifiuto"])
    B -- sì --> C["Ferma programma, righe Hi-Z, LED blu"] --> D["Cancella slot libero"]
    E(["FirmwareChunk"]) --> F["Scrivi"]
    G(["FirmwareEnd"]) --> H{"SHA-256 ok?"}
    H -- no --> R
    H -- sì --> I["Slot da provare"] --> J(["Riavvio"])
```

**Passi suggeriti.**
1. Topic `firmware_update_request` in `system.yaml` e iscrizione del Gestore modalità.
2. `Begin` con i controlli e cancellazione dello slot.
3. `Chunk` con SHA-256 e LED.
4. `End`, scelta dello slot e riavvio.
5. Banco: aggiornamento vero con `tools/flow_cli.py firmware build/board/backbone.bin`.

**Valori.** D51 · D52 (solo SHA-256 in v1) · D53.

**Non fare.** Primo avvio ([[backlog_e11_aggiornamento_firmware#FW-02 · Confermare o tornare indietro al primo avvio|FW-02]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| immagine valida | aggiornamento | riavvio sulla nuova versione |
| immagine per un altro hardware | `FirmwareBegin` | `FW_HARDWARE_MISMATCH` |
| USB staccata a metà | — | resta la versione attuale |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---


### Stato software FW-01 · ticket 99 (14 dicembre 2026)

Implementati i gestori Flow FirmwareBegin/Chunk/End e il comando
`tools/flow_cli.py firmware build/board/backbone.bin`. L'identità `backbone`
è generata in decisions.h e condivisa con Hello. Prima della cancellazione,
il topic 0x0020 chiede al Gestore modalità una barriera nel Runtime: esecuzione
ferma, periferiche annullate, righe con Hi-Z confermato dal readback. Il programma
salvato, le impostazioni e la topologia restano intatti. Programma già fermo o
inattivo in modalità sicura non viene avviato per poter aggiornare.

Scrittura sullo slot opposto, un settore da 4 KiB per giro; SHA-256 dei dati
ricevuti e riletti dalla flash, verifica limitata a 4 KiB per giro con scratch di
256 byte. Dimensione massima 1536 KiB, immagine vuota/hardware diverso rifiutati.
Uno slot attualmente in prova protegge la precedente immagine di ritorno:
nessun altro aggiornamento prima della conferma. Solo l'immagine verificata
seleziona lo slot da provare; Result OK precede il riavvio di almeno 100 ms,
attendendo anche lo smaltimento dell'uscita del trasporto.

Scollegamento fisico o nuovo Hello prima della selezione annulla il candidato
(FW_TRANSFER_INTERRUPTED nel log). Errore o interruzione libera la barriera,
lasciando fermo il programma; un programma salvato ma non caricato resta tale.
Dopo la selezione dello slot, scollegarsi non annulla il riavvio in prova.
Le transizioni specifiche del flusso firmware permettono ingresso da
Idle/Normale/Attesa/Sicura con barriera confermata e ritorno per errore a
Idle/Attesa; non autorizzano quelle transizioni a richieste generiche di modalità.

Prove PC: writer 10 casi; percorso USB reale 12 casi (immagine finta da 10 KiB,
hardware errato, SHA/CRC, ripetizioni, scrittura/cancellazione fallita,
isolamento non confermato, programma attivo/fermo/inattivo, scollegamento e nuovo
Hello, interruzione dopo commit); regressioni SIM/UBSan, thread e compilazioni
ESP32 verificate nei registri del checkpoint. L'immagine finta prova selezione
slot e richiesta di riavvio nel simulatore, non l'esecuzione di un binario ESP.
Flash e prove fisiche rimandate alla fine su indicazione dell'utente; conferma
primo avvio/rollback resta FW-02, aggiornamento CAN master/destinataria FW-03/04.
Non è dichiarata completata l'accettazione hardware del ticket.

## FW-02 · Confermare o tornare indietro al primo avvio

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E11 Aggiornamento firmware | alta | 3 | [[backlog_e11_aggiornamento_firmware#FW-01 · Ricevere il firmware via USB\|FW-01]] · [[backlog_e8_sistema#SYS-01 · Scegliere la modalità all'avvio\|SYS-01]] | [[backlog_e11_aggiornamento_firmware#FW-04 · Aggiornarsi via CAN dalla scheda destinataria\|FW-04]] |

**Obiettivo.** La nuova versione diventa definitiva solo se si avvia completamente; altrimenti si torna da soli alla precedente.

**Da leggere prima.** [[interno_16_aggiornamento_firmware#Primo avvio della nuova versione]] · [[firmware_2_passi#Se qualcosa cade a metà]] · [[firmware_3_esempi]]

**Dove.** `middleware/firmware_update`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/firmware_update/firmware_update.c` | `firmware_update_confirm`: se `hal_boot_info` dice "da provare" → `hal_boot_confirm()`. All'init: se `last_trial_failed` → al primo collegamento di Flow manda `Error` con `FW_BOOT_FAILED` |
| `app/mode_manager/mode_manager.c` | quando la modalità è raggiunta e il canale Flow è pronto (`flow_channel_init` fatto) entro 30 s dall'avvio → `firmware_update_confirm()`; altrimenti niente (il riavvio successivo torna indietro da solo) |
| `test/firmware_update/test_firmware_update.c` | `hal_boot_info` simulato con "da provare" e con "prova fallita" |
| `app/mode_manager/CMakeLists.txt` | `REQUIRES` aggiunge `firmware_update` |

**Strutture.**
- `FirmwareUpdateState`: [[macchine_a_stati]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| conferma | — | slot definitivo | `FW_BOOT_FAILED` |

**Algoritmo**

```mermaid
flowchart LR
    A(["Avvio da slot da provare"]) --> B{"Avvio completo in tempo?"}
    B -- sì --> C["Conferma"] --> D(["Result ok al collegamento"])
    B -- no --> E["Riavvio sul precedente"] --> F(["Result errore"])
```

**Passi suggeriti.**
1. Conferma dal Gestore modalità.
2. Segnalazione della prova fallita a Flow.
3. Banco: firmware di prova che si blocca all'avvio (un `while(1)` in `firmware_start` solo in quella build) → la scheda torna alla versione precedente.

**Valori.** —

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| firmware che si blocca all'avvio | — | torna alla versione precedente, `FW_BOOT_FAILED` a Flow |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---


### Stato software FW-02 · ticket 100 (14 dicembre 2026)

La conferma del firmware in prova viene dal Gestore modalità nel contesto Comm,
solo dopo la creazione riuscita di tutti i servizi e contesti, il loro primo
giro completato, il watchdog System armato, Flow inizializzato,
modalità Idle/Normale/Attesa/Sicura raggiunta e nessun arresto del supervisore.
Non serve una connessione USB. Recupero, Avvio, Aggiornamento e completamento
oltre 30 secondi dal reset non confermano un firmware in prova.

Un timer indipendente di 30 secondi è armato nell'entry ESP prima di
firmware_start, e anche nell'entry comune per i chiamanti PC. Non viene esteso
da chiamate ripetute; resta attivo se l'inizializzazione si blocca anche prima
dei cinque contesti. Il callback inibisce le uscite controllate dal MCU e chiede
riavvio. La conferma riuscita lo annulla. Il watchdog esistente non è allentato.

Il simulatore ora distingue slot selezionato e firmware in esecuzione:
hal_boot_slot seleziona il prossimo avvio, boot_info descrive quello attuale;
il primo reset entra in prova, un secondo reset senza conferma torna indietro.
La conferma mantiene il nuovo slot ai reset successivi. Il clock del timer nativo
è attivo anche senza code o contesti del firmware; i metadati letti in parallelo
sono atomici.

Esito al primo collegamento Flow di quell'avvio: Result OK dopo una conferma,
Error FW_BOOT_FAILED dopo rollback. La coda conserva la conoscenza della
consegna completa anche se arriva un nuovo Hello prima che il produttore la
osservi. Coda piena, espulsione per priorità, scritture USB parziali e perdita di
sessione ritentano l'avviso senza duplicarlo dopo la consegna. Si usa il Frame
condiviso e un marcatore compatto, senza nuova immagine o Frame persistente.

Prove PC: dieci casi di boot/Flow, incluse conferma senza PC, scadenza, avvio
hardware fallito, rollback, pressione della coda, perdita di sessione e nessun
esito duplicato. Un caso nativo verifica separatamente il timer senza contesti
e l'avvio completo con cinque contesti concorrenti. Regressioni SIM/UBSan,
thread e compilazioni ESP32 sono registrate nel checkpoint. La verifica nativa
completa ha 23/24 casi superati: can_tunnel_threads fallisce per dato di corrente
non fresco e isolamento della riga. Anche una copia ricostruita del checkpoint
99 riproduce lo stesso errore: resta un audit obbligatorio del progetto, non un
controllo saltato o dichiarato verde. La soglia di 3 ms non è stata cambiata e
non si attribuisce la causa al solo ritardo del PC senza ulteriori misure.
AddressSanitizer
non è certificato qui: sia il test di boot sia una sonda minimale con puts/return
si bloccano nell'ambiente; non è riportato come controllo superato.
Il vero binario che si blocca, il rollback ESP, interruzione di alimentazione e
misure fisiche sono ancora da provare sulla scheda alla fase finale. Il ticket
è implementato e verificato software, non dichiarato accettato hardware.

## FW-03 · Aggiornare un'altra scheda dal master

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E11 Aggiornamento firmware | alta | 3 | [[backlog_e11_aggiornamento_firmware#FW-01 · Ricevere il firmware via USB\|FW-01]] · [[backlog_e10_piu_schede#CAN-04 · Inoltrare i messaggi di Flow a un'altra scheda\|CAN-04]] | — |

**Obiettivo.** Il master, ricevuta l'immagine da Flow, comanda alla scheda destinataria di aggiornarsi e le serve i pezzi su richiesta, una scheda alla volta.

**Da leggere prima.** [[firmware_2_passi#Altre schede via CAN]] · [[firmware_2_passi#Regole per più schede]] · [[firmware_3_esempi]]

**Dove.** `middleware/firmware_update`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/firmware_update/include/firmware_update.h` | `ErrorCode firmware_update_board(uint64_t board);` (master) |
| `middleware/firmware_update/firmware_update.c` | il master, dopo `FirmwareEnd` con un `target_board` diverso da sé, **non** cambia lo slot di avvio: tiene l'immagine nello slot libero. `firmware_update_board`: `can_bridge_request(nodo, 435 ExecuteCommand, comando 65533, parametro = nome file + dimensione + SHA-256)`; serve `file.Read` (408) leggendo lo slot con `hal_storage_read`; una scheda alla volta (coda delle schede da aggiornare); il master si aggiorna per ultimo con `hal_boot_slot` |
| `middleware/firmware_update/CMakeLists.txt` | `REQUIRES` aggiunge `can_bridge` |
| `test/firmware_update/test_firmware_update.c` | richieste `file.Read` iniettate, risposte controllate |

**Strutture.**
- Servizi standard Cyphal (ExecuteCommand, file.Read): [[dati_3_protocollo_can#Messaggi]]

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `fw_update_board` | scheda, immagine già ricevuta | esito a fine prova | `FW_*` |
| `fw_serve_chunk` | offset, quanti byte | pezzo | — |

**Algoritmo**

```mermaid
flowchart LR
    F["Flow"] -- "FirmwareBegin con scheda = B" --> M["Master"] -- "ExecuteCommand" --> B["Scheda B"]
    B -- "file.Read offset" --> M -- pezzo --> B
```

**Passi suggeriti.**
1. Immagine tenuta nello slot libero del master.
2. Comando di inizio.
3. Servizio dei pezzi.
4. Coda delle schede e master per ultimo.

**Valori.** D60.

**Non fare.** Lato destinataria ([[backlog_e11_aggiornamento_firmware#FW-04 · Aggiornarsi via CAN dalla scheda destinataria|FW-04]]).

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| 3 schede | aggiornamento di tutte | una alla volta, master per ultimo |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].

---

## FW-04 · Aggiornarsi via CAN dalla scheda destinataria

| Tipo | Epic | Priorità | Stima | Dipende da | Blocca |
|------|------|----------|-------|------------|--------|
| story | E11 Aggiornamento firmware | alta | 5 | [[backlog_e11_aggiornamento_firmware#FW-02 · Confermare o tornare indietro al primo avvio\|FW-02]] · [[backlog_e10_piu_schede#CAN-01 · Avviare Cyphal con identità e presenza\|CAN-01]] | — |

**Obiettivo.** Una scheda senza USB riceve il comando, chiede i pezzi al master, controlla SHA-256 e si riavvia con lo stesso primo avvio della versione USB.

**Da leggere prima.** [[interno_16_aggiornamento_firmware#Via CAN (schede senza USB)]] · [[firmware_2_passi#Se qualcosa cade a metà]] · [[firmware_3_esempi]] · [[dati_10_campi_messaggi#CAN]]

**Dove.** `middleware/firmware_update`

**File da creare o modificare.**

| File | Cosa aggiungere |
|------|-----------------|
| `middleware/firmware_update/firmware_update.c` | `can_bridge_serve(435)`: comando 65533 → controlli (hardware, dimensione), cancellazione dello slot libero, poi richieste `file.Read` (408) al master da 256 B, ognuna con timeout 500 ms e 3 tentativi (`FW_TRANSFER_INTERRUPTED` al terzo fallito, slot ignorato); a fine file SHA-256, `hal_boot_slot(slot, 1)`, riavvio. Il primo avvio è uguale a [[backlog_e11_aggiornamento_firmware#FW-02 · Confermare o tornare indietro al primo avvio\|FW-02]] |
| `test/firmware_update/test_firmware_update.c` | il test fa da master rispondendo alle richieste |

**Strutture.** Nessuna struttura nuova.

**Funzioni** ([[interfacce_blocchi#Middleware]])

| Funzione | Ingressi | Uscite | Errori |
|----------|----------|--------|--------|
| `fw_begin_from_can` | file, dimensione, SHA-256 | — (poi chiede i pezzi) | `FW_TRANSFER_INTERRUPTED`, `FW_HARDWARE_MISMATCH` |

**Algoritmo**

```mermaid
flowchart TB
    A(["Comando di inizio"]) --> B{"Hardware e dimensione ok?"}
    B -- no --> R(["Rifiuto al master"])
    B -- sì --> C["Ferma, Hi-Z, cancella slot"] --> D["Chiedi pezzo all'offset"] --> E{"Risposta?"}
    E -- "no, tentativi finiti" --> X(["FW_TRANSFER_INTERRUPTED"])
    E -- sì --> F["Scrivi"] --> G{"Finito?"}
    G -- no --> D
    G -- sì --> H{"SHA-256 ok?"}
    H -- sì --> I(["Da provare, riavvio"])
```

**Passi suggeriti.**
1. Servizio 435 con i controlli.
2. Ciclo di richieste con timeout e tentativi.
3. Controllo finale e riavvio; banco con il cavo staccato a metà.

**Valori.** D35 (3 tentativi) · D51 · D60.

**Non fare.** —

**Accettazione.**

| Dato | Quando | Allora |
|------|--------|--------|
| cavo CAN staccato a metà | — | `FW_TRANSFER_INTERRUPTED`, versione attuale intatta |
| trasferimento completo | — | nuova versione confermata |

**Fatto quando.** Test al PC verdi + prova sulla scheda come in [[verifica_e_fatto#Come si testa ogni blocco]] + [[verifica_e_fatto#Fatto quando (vale per ogni task)]].


### Stato software FW-03/04 · ticket 101–102 (14 dicembre 2026)

Il gateway riceve e verifica l'immagine nel proprio slot inattivo, anche con
un destinatario remoto. FirmwareBegin.boards aggiunge la lista esplicita di
1–32 UID distinti non nulli, massimo 31 remoti; master sempre ultimo, nessun
broadcast implicito. Senza lista vale il singolo destinatario del Frame.
CLI firmware --targets permette la lista; Hello riguarda il gateway.

Servizi standard ExecuteCommand 435/comando 65533 e file.Read 408. Il parametro
è un normale nome ASCII canonico sbb-fw1/hardware/versionehex/dimensionehex/sha.bin,
con hardware, dimensione e SHA completo. Il ricevitore usa la stessa barriera
Runtime Stop/Hi-Z di USB prima di cancellare lo slot opposto. Pull da 256 byte,
timeout 500 ms e tre tentativi; EOF esatto, SHA ricevuto e rilettura flash.
Non serve USB né Hello sulla destinataria.

Un'accettazione 65533 non conclude la scheda. Il master attende il comando vendor
0x5B01 con dimensione LE32 + SHA-256 dell'immagine avviata e confermata. La chiave
NVS privata 0x0053 conserva 48 byte FWC1 con slot/dimensione/SHA/CRC, scritti dopo
verifica e prima della selezione di prova. Il fallimento della scrittura blocca
la selezione. Conferma solo con slot in esecuzione corrispondente, avvio sano,
nessuna prova attiva e SHA della flash riletta; registro assente/corrotto o
rollback non danno successo. 0x0070 resta riservata alla radio. Il contratto
completo è middleware/firmware_update/PROTOCOL.md nella repository.

Callback CAN limitati a mailbox e replay immutabile; flash e ciclo nel contesto
Comm, UID/nodo/lifetime e permessi correlati verificati. Scollegare Flow completa
solo la remota già ammessa e ferma il resto, senza aggiornare il master. Un
errore remoto blocca le successive e il master; nuovo Hello non riparte da solo.

Prove software: parser/piano/master/ricevitore/registro; percorso USB reale;
cinque prove con TRE processi firmware completi, USB/CAN effettivi del simulatore,
discovery e barriera reali, 2 MiB PSRAM e orologi diversi dopo i riavvii. Coperti
ordine 200/300/100 con lista [200,100,300], conferma, cavo CAN interrotto, file
corrotto con CRC CAN valido, avvio bloccato 30 s/rollback e scollegamento USB.
SIM/UBSan e build ESP32 sono registrate nel checkpoint della repo; native mirate
4/4. Resta l'errore nativo CAN/corrente già documentato, da risolvere nell'audit
complessivo; nessun allentamento della soglia 3 ms, nessuna certificazione ASan.
L'immagine finta da 10 KiB verifica il ciclo software, non l'esecuzione di un
binario ESP. Flash e prove fisiche rimangono alla fase finale autorizzata.
Prossimo: RAD-01 (#103), poi RAD-02..04 e tutti gli audit residui.
