---
tipo: architettura
livello: 11
area: []
aggiornato: 2026-12-12
tags: [architettura, firmware, implementazione, scelte]
---

# 11.6 · Implementazione · Scelte di implementazione

[[00_indice|Indice]] · [[moc_implementazione|Cap. 11 · Implementazione]] · Indietro: [[struttura_progetto]] · Avanti: [[contesti_esecuzione]]

L'architettura dei capitoli 1–10 resta astratta. Questa pagina è l'unico posto dove si scelgono linguaggio, strumenti, micro e librerie: se cambia una scelta, cambia solo qui e in `platform/`.

```mermaid
flowchart LR
    Y["definitions/*.yaml"] -- "tools/gen (Python)" --> G["file generati<br/>C + .proto"]
    G --> C["firmware in C11"]
    C -- "CMake preset sim" --> PC["eseguibile al PC<br/>+ test Unity"]
    C -- "ESP-IDF" --> IMG["immagine per la scheda"]
    T["tools/asm (Python)"] --> P["pacchetti di prova"] --> PC
```

## Linguaggio e strumenti

| Cosa | Scelta | Note |
|------|--------|------|
| Firmware | **C11** | stesso codice al PC e sulla scheda; niente memoria dinamica dopo l'avvio |
| Strumenti (generatore, assembler) | **Python 3.11+** | in `tools/`, eseguiti dalla build |
| Build | **CMake**, due preset: `sim` e `board` | `sim` usa gcc o clang; `board` usa il sistema di build di ESP-IDF |
| Comandi | `cmake --preset sim && cmake --build --preset sim && ctest --preset sim` · `idf.py -B build/board build` | un comando per destinazione (FND-01) |
| Test al PC | **Unity** + CTest | un eseguibile di test per modulo in `test/<modulo>/` |
| Integrazione continua | **GitHub Actions** | job `sim` (build + test) e job `board` (build nel container ufficiale ESP-IDF) |
| Stile | `clang-format` (file nella radice) | funzioni pubbliche `<modulo>_<funzione>` (es. `internal_bus_publish`); HAL `hal_<famiglia>_<funzione>`; tipi `PascalCase`; enum e costanti `UPPER_CASE` |
| Errori nel codice | `typedef uint16_t ErrorCode`; `0` = `ERR_OK` | codici di [[catalogo_errori]] |
| Versione | `MAJOR.MINOR.PATCH` dal tag git | stampata all'avvio e mandata in `Info` |

## Micro e librerie

| Cosa | Scelta | Dove si usa |
|------|--------|-------------|
| Micro | **ESP32-S3** (modulo N4R2: 4 MB flash, 2 MB PSRAM), due core | solo `platform/esp32s3/` |
| SDK | **ESP-IDF 5.x** e il suo FreeRTOS | solo `platform/esp32s3/` |
| Bootloader | bootloader di ESP-IDF con **ritorno automatico** (app rollback) e due partizioni app | [[firmware_1_slot]] |
| Protocol Buffers | **nanopb** | `middleware/message_codec` |
| Cyphal su CAN | **libcanard v4** + **o1heap** (16 KB) | `middleware/can_bridge` |
| CRC-32, SHA-256, COBS | codice portabile in `lib/` (nessun SDK) | caricatore, canale Flow, aggiornamento |
| Librerie esterne | cartella `lib/` (sopra `hal`, senza SDK) | regola 3 di [[struttura_progetto#Regole di dipendenza]] |

## Numeri e formati binari

| Regola | Valore |
|--------|--------|
| Ordine dei byte | **little-endian** in pacchetto, messaggi CAN, memoria persistente |
| Decimali | IEEE-754 a 32 bit |
| Ora interna | `uint64_t` in µs dall'avvio (`hal_time_us`) |
| Ora nel bytecode e su CAN | 32 bit (µs) o 16 bit (ms), confrontata per differenza |

## Memoria persistente (flash 4 MB)

| Partizione | Tipo | Dimensione | Contenuto |
|------------|------|------------|-----------|
| `nvs` | dati NVS | 24 KB | impostazioni ([[dati_9_tabelle_sistema#Chiavi delle impostazioni]]) |
| `otadata` | dati | 8 KB | quale slot firmware avviare e se è da provare |
| `phy_init` | dati | 4 KB | taratura radio dell'SDK |
| `fw_0`, `fw_1` | app | 1536 KB ciascuno | i due slot firmware (D53) |
| `pkg_0`, `pkg_1` | dati grezzi | 128 KB ciascuno | i due slot del pacchetto: 64 KB codice + dati (D53) |
| `topology` | dati grezzi | 64 KB | ultima topologia (D41) |
| `blackbox` | dati grezzi | 16 KB | copia della scatola nera dopo un crash |

Zona che sopravvive al riavvio (scatola nera, ~200 record da 16 B): memoria RTC lenta del micro, 4 KB, con un numero magico che dice se è valida.

## Memoria di lavoro (PSRAM 2 MB)

| Uso | Dimensione |
|-----|------------|
| Buffer di cattura (D53) | 512 KB |
| Registratore segnali (D58) | 512 KB |
| Buffer grandi dei programmi | fino a 768 KB (non 1 MB: il resto serve al sistema) |
| Sistema (code, rete, riserva) | 256 KB |

## Controlli automatici della build

| Controllo | Come |
|-----------|------|
| Regola 3 (niente SDK sopra `hal`) | i componenti `app`, `middleware`, `hal`, `lib` non dichiarano dipendenze dall'SDK; uno script in CI cerca `#include` di `esp_`, `freertos/`, `driver/` in quelle cartelle e fallisce con il nome del file |
| Definizioni | il generatore gira a ogni build; i file generati non sono nel repository |

## Decisioni (12/12/2026, valori iniziali rivedibili)

- D78 · Linguaggio e strumenti: **C11 per il firmware, Python per gli strumenti, CMake, Unity, GitHub Actions**
- D79 · Micro, SDK e bootloader: **ESP32-S3 N4R2, ESP-IDF 5.x solo in `platform/`, bootloader ESP-IDF con ritorno automatico**
- D80 · Librerie: **nanopb, libcanard v4 + o1heap, CRC/SHA/COBS portabili in `lib/`**
- D81 · Formati binari: **little-endian, IEEE-754, ora interna 64 bit in µs**
- D82 · Partizioni e PSRAM: **come nelle tabelle sopra; buffer grandi dei programmi fino a 768 KB**

Registro completo: [[00_indice#Registro delle decisioni|indice]]


### Verifica HAL bus nel simulatore — 15 dicembre 2026

Il modello UART ignora l'indirizzo e ammette un solo peer configurato. Senza
input la lettura termina con timeout e zero byte; una sola trasmissione può
riuscire. SPI ammette solo CS0: altri CS terminano asincronamente con parametro
non valido. Senza peer, CS0 legge il livello alto convenzionale 0xff: non è una
prova di presenza del chip o del livello elettrico reale. Il NACK resta I2C.
I peer configurati mantengono l'astrazione di registri, senza simulare i protocolli
fisici. Setup e rimozione sono controlli di test a bus fermo. Nessuna modifica
ai pin UART provvisori: lo schema della scheda deve ancora confermarli.
La documentazione ripetibile e i risultati sono in tools/BUS_HAL.md e
 tools/ACCEPTANCE_AUDIT.md della repository. Le prove fisiche restano alla fine.


### Comandi diagnostici PWM/cattura e interrupt — 16 dicembre 2026

I parametri vengono verificati prima di convertirli: righe0..15, duty0..1000,
riferimento0..3300mV; la durata in millisecondi non può traboccare nella
conversione a microsecondi. La cattura mantiene1024 fronti e attende la finestra
richiesta più1s per la diagnosi. Scaduta l'attesa, il buffer resta riservato fino
alla conferma correlata; non viene considerato annullato né riutilizzato.
La diagnosi IRQ propaga gli errori, distacca le notifiche dopo un errore e limita
lo svuotamento per giro a64 eventi. Distaccare notifiche non disabilita l'IRQ.
Nove casi del codice reale dei comandi e i precedenti dieci casi diagnostici
passano anche con ASan/UBSan; quattro firmware compilano. Dettagli e limiti in
tools/BENCH_DIAGNOSTICS.md. Frequenza PWM, tensioni, fronti fisici e tempi ISR
restano da verificare sulla scheda. L'audit del driver LED è ancora aperto.


### Driver LED e conferme — 16 dicembre 2026

Il vecchio driver poteva perdere la conferma con coda piena e riaccettare una
scrittura, o segnalare un errore dopo avere già avviato parte del frame. Il
driver ora riserva atomicamente una copia privata dei16 colori; un worker
persistente gestisce RMT, svuotamento, rilascio verificato e conferma con retry.
Un errore dopo un prefisso accettato non ripete il prefisso. I rilasci rifiutati
dall'SDK conservano risorse e lavoro, senza fingere quiescenza. Il worker usa
stack richiesto3072B, priorità2/core0: margine heap e picco stack restano da
misurare sulla scheda. Il formato GRB,10MHz e reset basso300us sono invariati.
Anche i comandi LED verificano colori/durata e correlano le conferme dopo un
timeout.33 casi mirati passano con ASan/UBSan; quattro firmware compilano.
Il modello verifica anche10s/500 aggiornamenti, senza certificare tremolio o
carico reale<5%. Dettagli, prove e limiti in tools/LED_DRIVER.md della repository.


### Diagnostica della memoria persistente — 16 dicembre 2026

I comandi verificano integralmente numeri, intervalli e dimensione della zona
conservata al riavvio. part_write cancella tutti i settori toccati dal testo e
verifica l'intero intervallo con una lettura prima di cancellare. Resta una
scrittura diagnostica distruttiva e non atomica: gli altri byte degli stessi
settori vengono cancellati e un errore successivo può lasciare dati persi.
Non rimappa né modifica le partizioni. La zona retained resta4096B; la vista
testuale del banco usa al massimo250 byte e rifiuta lunghezze incoerenti.
29 casi mirati passano con ASan/UBSan; due casi usano il backend SIM reale e
verificano42/abc/ciao dopo sim_restart e la conservazione dei dati dopo una
richiesta fuori intervallo. Questo non prova un ciclo fisico di alimentazione.
Quattro firmware compilano. Dettagli in tools/STORAGE_DIAGNOSTICS.md; NVS dopo
spegnimento, retained dopo watchdog e rollback ESP restano prove sulla scheda.


### Verifica al cambio di immagine e modello SIM — 16 dicembre 2026

D79 e l'SDK5.5.4 configurato richiedono verifica al primo avvio di ogni immagine
OTA selezionata: anche un altro slot precedentemente confermato viene marcato
NEW. Il target già segue questa politica. Il simulatore ora si allinea quando
cambia slot: il parametro trial=0 non è una conferma implicita. Un test che
richiede uno slot già confermato lo seleziona, riavvia e conferma esplicitamente.
80 casi mirati e il test concorrente del timer/avvio passano con ASan/UBSan;
quattro firmware compilano. Sono prove del modello, non del bootloader fisico,
del journal completo OTA o della validità di una vera immagine ESP. La selezione
dello stesso slot non è provata da questi casi. Dettagli: tools/BOOT_POLICY.md.


### Righe complete nella console di banco — 16 dicembre 2026

La console mantiene127 byte utili e8 parole, ma esegue soltanto una riga
terminata da CR/LF. I frammenti restano in attesa attraverso pause di lettura;
in assenza di dati il task cede un tick. Una riga troppo lunga o con NUL viene
scartata fino al delimitatore; parole eccedenti non vengono troncate. La tabella
reale conserva hello/OK, comando ignoto/ERR unknown e help.35 casi mirati passano
con ASan/UBSan; quattro immagini compilano e bench ready compare solo in bench.
Le prove usano il ciclo e la tabella reali, modellando il trasporto caratteri e
i callback HAL. Non certificano USB fisica, tempi o sessioni dopo disconnessione.
Dettagli e limiti in tools/BENCH_CONSOLE.md della repository.


### Immagine ESP compilata nel percorso Flow/SIM — 16 dicembre 2026

La vera build/board/backbone.bin prodotta dall'SDK (1436432 byte) supera image_info con checksum
e hash interni validi. Un audit host dedicato la trasferisce attraverso i veri
codec/handler Flow, barriera Runtime e writer, usando USB/flash simulate:2806
blocchi, ultimo272 byte,2809 richieste. L'hash della memoria riletta coincide
con quello del file, verificato anche con hashlib Python. Passano tre casi:
trasferimento completo, hardware dichiarato errato senza cancellazione e taglio
a metà con slot originario conservato. Passano anche38 regressioni USB/boot/writer
con ASan/UBSan. La CI è configurata per questa prova dopo la compilazione ESP,
con report separato; non è stata eseguita una CI remota in questa sessione.
Il binario ESP non viene eseguito: nuova versione osservata, flash fisica, CAN
remoto con questo artefatto e rollback reale restano da provare. Dettagli e
comandi ripetibili in tools/FIRMWARE_IMAGE_AUDIT.md della repository.

L'opzione --validate-image richiede esplicitamente checksum e hash interno validi:
una copia corrotta è stata rifiutata prima del runner Flow, senza modificare il
file originale. La CI usa questa opzione e il report ne registra l'esito.


### Tracciabilità delle prove LOG-01 e BUS-01..05 — 16 dicembre 2026

Le19 righe originali di accettazione di questi sei ticket sono ora associate
singolarmente a test e condizioni verificate nella matrice della repository.
32 casi cooperativi passano con ASan/UBSan. Una prova POSIX concorrente verifica
anche pubblicazione rientrante,1000 log unici ordinati prodotti da quattro thread
e FIFO finale8/persi192 per200 eventi. Sono verificate le quote48 iscritti e256
coppie topic-iscritto, senza ridurre capacità o cambiare scadenze. Il commento
obsoleto su CAN/Flow è corretto, senza modifiche al comportamento del bus.
Le prove logiche non attestano100us delle azioni, tempi IRQ, cadenza reale o
margini PSRAM/stack: i flag di completamento complessivo restano aperti.
Dettagli e limiti in tools/ACCEPTANCE_LOG_BUS.md; gli hash delle prove non devono
essere aggiornati automaticamente dopo successive modifiche al codice.


### Verifica delle righe interprete e scheduler — 16 dicembre 2026

I12 ticket VM-00..07/SCH-01..04 contengono37 righe originali:36 sono verificate
al PC, mentre il confronto10s tra PC e scheda resta aperto. Passano7 gruppi
normali e con ASan/UBSan:53 casi C,6 assembler e2 integrazioni del simulatore.
Quattro nuove prove riproducono esattamente contatore10, topic400/attesa50ms e
trap del protothread2 con gli altri ancora attivi. Casi precedenti e limiti
restano invariati. Nessun comportamento di produzione è cambiato; nessun nuovo
risultato fisico o build ESP è dichiarato per questa aggiunta di prove.
La matrice conserva le associazioni e gli hash revisionati; il completamento
complessivo resta aperto. Dettagli: tools/ACCEPTANCE_VM_SCHEDULER.md nella repo.


### Verifica delle righe caricamento programmi — 16 dicembre 2026

I cinque ticket PRG contengono15 righe:13 superano le verifiche software. Una
riga richiede il rifiuto di70KB, mentre la descrizione dello stesso ticket
consente128KB totali: manteniamo la capacità prevista e segnaliamo il conflitto.
L'ordine arresto/isolamento/rimozione/caricamento/avvio è revisionato nel codice,
ma non è ancora una prova diretta di ogni istante dello scambio vecchio/nuovo.
Passano49 casi C con ASan/UBSan e la prova concorrente di caricamento massimo/
conferma dopo5s. La cancellazione verifica tutti i262144 byte dei due slot e
16 righe HiZ; l'avvio corrotto verifica Idle e log PRG_INTEGRITY. Sono modelli
host, non spegnimenti fisici o misure sulla scheda. Nessun limite è ridotto.
Dettagli e limiti: tools/ACCEPTANCE_PROGRAMS.md della repository.


### Prova diretta dello scambio dei programmi — 16 dicembre 2026

La precedente lacuna PRG-03/3 è ora coperta al PC: il vecchio contesto è fermo
in attesa dell'isolamento; prima dell'avvio sono visibili soltanto i due nuovi
contesti azzerati, scheduler fermo e16 righe HiZ. La prova mantiene l'azione
reale di collegamento della topologia. Poi osserva soltanto i nuovi contatori
10/100 e la conferma dello slot1 dopo la prova.50 casi passano con ASan/UBSan.
Sono osservazioni del percorso cooperativo reale, non di ogni interleaving MCU.
Ora14/15 righe PRG superano le verifiche software; resta la contraddizione
70KB/128KB. Nessuna modifica di produzione o nuova prova sulla scheda.


### Verifica delle righe del canale di comunicazione — 16 dicembre 2026

Le12 righe dei sei ticket COM sono associate a condizioni verificate:41 casi
passano con ASan/UBSan, più400 risposte integre prodotte da quattro thread.
Una nuova prova osserva davvero la risposta in uscita a coda piena e la perdita
di una sola notifica. Dopo scollegamento/nuovo Hello, le vecchie iscrizioni non
riprendono. Le risposte duplicate sono identiche anche nei byte codificati.
Il codec verifica ora tutti i56 tipi attuali, inclusi30 esempi aggiunti per
trasferimento topologia e radio. Sono prove di serializzazione, non di richieste
autenticate valide o di collegamenti fisici. Comportamento e capacità invariati;
nessuna nuova build ESP o prova sulla scheda è dichiarata. Dettagli e limiti:
tools/ACCEPTANCE_COMMUNICATION.md della repository.


### Esempi esatti di sicurezza e animazione Idle — 16 dicembre 2026

Una nuova prova usa350mA con limite300: avviso e VPORT acceso a5ms, intervento
e spegnimento entro12ms. Il controllo Idle verifica tutti i16 LED e tutti i
vicini,16 fasi in4s, minimo/massimo di ogni canale RGB e ripetizione del frame.
Passano91 casi in quattro gruppi con ASan/UBSan. Sono prove del campionamento
simulato e dei byte dell'animazione: corrente, gate e tempi fisici restano aperti.
L'audit completo degli11 ticket alimentazione/sicurezza/righe/LED prosegue; questa
aggiunta non ne dichiara il completamento. Nessuna modifica di produzione o
nuova build ESP. Dettagli: tools/SAFETY_ACCEPTANCE_EXAMPLES.md nella repository.


### Righe originali di alimentazione, sicurezza, righe e LED — 16 dicembre 2026

Completata la revisione delle27 righe negli11 ticket:21 verificabili al PC
superano le prove,6 richiedono misure fisiche ancora aperte. Passano92 casi
con ASan/UBSan e la prova con veri contesti host di Sicurezza/Runtime e IRQ
simulato. Una nuova prova scollega il sensore mentre VPORT è acceso e verifica
errore di lettura, intervento, uscita spenta, storico ed evento. Il guasto LED
verifica l'arancio esatto25/12/0 e il lampeggio, non soltanto il rosso positivo.
Restano misure con multimetro/oscilloscopio, corrente LED e vero corto entro~1ms:
nessuna simulazione è dichiarata equivalente a queste prove. Nessuna modifica
di produzione, capacità o scadenze. Dettagli: tools/ACCEPTANCE_SAFETY_ROWS.md
nella repository; i flag di completamento complessivo restano aperti.


### Righe originali di periferiche e driver — 16 dicembre 2026

Revisionate19 righe negli8 ticket IO/DEV/DRV:15 verifiche software superate e
4 prove fisiche ancora aperte. Passano98 casi con ASan/UBSan e due integrazioni
concorrenti del registro/salute dispositivi. Una nuova prova carica davvero un
driver in bytecode che riceve il comando on, configura la riga dichiarata, la
porta alta e risponde con successo; il comando99 è rifiutato e le altre15 righe
restano isolate. È un LED esterno modellato, non una prova luminosa fisica.
Sono espliciti anche pin_read non dichiarato sulla riga5 e stato dopo il quarto
errore. Restano accuratezza analogica,100 letture Qwiic reali, ROM DS18B20 e
temperature reali visibili al PC. Nessuna capacità/scadenza o comportamento di
produzione cambia. Dettagli: tools/ACCEPTANCE_IO_DEVICES.md nella repository.


### Righe originali di misura, cattura e generazione — 16 dicembre 2026

Revisionate10 righe nei5 ticket MEAS/GEN:6 verifiche software superate,4 misure
elettriche ancora aperte. Le prove esistenti già riproducono cattura10ms/pre20%
con fronte al campione2000su10000, seconda richiesta occupata e100 pubblicazioni
in1s a100Hz. Passano40 casi con ASan/UBSan e tre integrazioni concorrenti.
Non servono cambiamenti di produzione o test duplicati. Restano1.2V±30mV,
frequenza1kHz±0.1%, riferimento1V±50mV e oscilloscopio10kHz/30%. I modelli non
certificano accuratezza o acquisizione ESP a1MHz. Dettagli e limiti:
tools/ACCEPTANCE_SIGNALS.md nella repository.


### Correzione dell'uscita dalla modalità Sicura — 16 dicembre 2026

ExitSafeMode passava a Idle: il requisito richiede Attesa. Ora il programma
salvato viene verificato e caricato fermo; nessuna istruzione o inizializzazione
del driver viene eseguita finché non arriva Start. La conferma vuota mantiene
Attesa come richiesto dalla macchina a stati. Un flag persistente protegge la
sequenza: se l'ultima scrittura fallisce, il riavvio resta Sicuro anche con
contatore crash azzerato. Errori di isolamento o memoria non avviano il codice.
Passano entrambe le suite applicative complete144/144,87 controlli mirati dopo
le aggiunte al simulatore e tutte37 prove concorrenti per profilo; il servizio
dimostrativo0xFFF0 verifica il vero blocco del Runtime host. Sono compilate le
quattro immagini ESP; la nuova principale1437072B supera controllo integrità e
trasferimento Flow simulato. Il target manager cresce280->288B; nuovi simboli
privati18B, senza prova dei margini fisici heap/stack. Non è stato eseguito flash.
Le16 righe dei9 ticket impostazioni/sistema/salute/log sono ora mappate, con
13 precedenti revisioni aggiornate solo dopo nuova verifica. Il completamento
fisico complessivo resta aperto. Dettagli: tools/SAFE_EXIT.md e
tools/ACCEPTANCE_SYSTEM.md nella repository.


### Revisione dei requisiti debugger — 16 dicembre 2026

Verificate8 righe originali dei5 ticket DBG:7 passano nei test software.
Aggiunta la prova esatta del terzo protothread:un passo NOP avanza PC di1,
mentre gli altri due continuano.39 controlli normali e con ASan/UBSan, più
integrazione concorrente per entrambi i profili, passano. Il confronto
prestazionale su un milione di istruzioni (<1%) resta da misurare; la separazione
del ciclo senza debug è stata verificata nel codice. Nessuna modifica al codice
applicativo o flash. Restano aperte le verifiche fisiche/comuni. Dettagli nella
repository:tools/ACCEPTANCE_DEBUG.md.


### Revisione CAN/topologia e dispositivi remoti — 16 dicembre2026

Mappate17righe dei10ticket CAN/TOP/DEV04/PWR02 ai test software. Nuova prova
con due istanze complete:il programma A comanda LED13, il vero driver bytecode
di B porta alta la riga2; scollegando B nel modello A riceve DEV_UNREACHABLE.
ReadRows indirizzato a B torna attraverso il tunnel.143casiC e scenari di
collisione/temperatura-LED passano normalmente e con ASan/UBSan, così come la
nuova integrazione e4gruppi concorrenti per profilo. Nessuna modifica applicativa
o flash.77ticket rivisti; prove fisiche CAN/sensore/GPIO/corrente/tempi e
criteri comuni restano aperti. Il budget annunciato non rende atomiche le
richieste simultanee tra schede. Dettagli:tools/ACCEPTANCE_CAN.md.


### Revisione requisiti aggiornamento e radio — 16 dicembre2026

Riviste11righe degli8ticket FW/RAD:7provate nel software,4gatefisici aperti.
Passano42gruppi normali e con ASan/UBSan, più2gruppi concorrenti per profilo:
aggiornamento3istanze viaUSB/TCP/BLE, ordine/cavo interrotto/corruzione/avvio
bloccato/scollegamento, caricamento radio, StatusBLE identico allo snapshotUSB,
abbinamento e anti-replay. Il nuovo slot simulato non prova esecuzione della
nuova immagine ESP. Il binario ESP reale1437072B mantiene controllo integrità
e copia Flow; avvio nuova versione/rollback fisico e misure memoria/CPU/ADC2
dello spike restano aperti. La nota spike conserva i suoi risultati storici:
oggi ancheBLE è coperto tra3istanze software, senza prova RF/SMP/GATT.
85ticket rivisti, nessuna modifica applicativa/flash/eFuse. Dettagli nella
repository:tools/ACCEPTANCE_FW_RADIO.md.


#### Misura software del debug spento

Coperta anche la misura DBG01 prima aperta:21campioni alternati,un milione
di istruzioni per percorso/campione; differenza mediana assoluta sotto1% nel
profilo normale e ASan/UBSan. Test isolato, nessuna modifica applicativa,
nessuna prova dei tempi ESP fisici. Dettagli:tools/DEBUG_COST.md.


### Revisione fondamenta e HAL — 16 dicembre 2026

Riviste 65 righe dei 21 ticket iniziali: 30 provate nel software, nella build
o nelle fasi storiche; 33 richiedono prove fisiche e 2 esiti della CI pubblicata.
Tutti i 106 ticket hanno una revisione puntuale, senza dichiarare il
completamento fisico. Le revisioni Git esistenti provano i conteggi iniziali e
i 22 test verdi della fase FND-04; non certificano il firmware attuale.
Su una copia isolata sono verificati i banner 0.1.0/0.0.0, il blocco degli
include SDK sopra la HAL, la configurazione SDK permessa in platform e la
compilazione automatica di un nuovo file C. Passano 27 gruppi mirati normali e
con ASan/UBSan, più le successive asserzioni sui 10 tick Safety e sul catalogo
completo degli 80 errori. Nuovo confronto delle 16 righe BSP con la mappa.
Restano da misurare il livello di VPORT_SEL e il pinout UART di espansione:
GPIO43/44 sono anche SPI e console. Nessun pin è stato inventato; nessun
flash, intervento eFuse, commit o push. Dettagli: tools/ACCEPTANCE_FOUNDATION_HAL.md.


### Verifica software finale e immagini per il banco — 16 dicembre 2026

Passano tutte le 146 prove software normali e con ASan/UBSan, più tutte le
37 prove concorrenti per profilo. Le quattro compilazioni ESP riescono; i binari
correnti sono identici a quelli già verificati dopo la correzione dell’uscita
da Safe. Controlli d’integrità e collocazione IRAM superati. Anche la copia Flow
dell’immagine ESP reale supera i tre casi normali e con controllo memoria:
questo non prova l’avvio fisico della nuova versione.

Preparate in una copia isolata le immagini sane 0.1.0/0.1.1 e una 0.1.2 che si
blocca in firmware_start per la prova negativa di rollback. Tutte sono immagini
SDK valide e superano copia/lettura simulata; la variante bloccata contiene il
ciclo infinito verificato nel codice macchina. Nessun flash, eFuse o tag/commit
aggiunto alla repository di produzione. Il controllo dei metadati DSDL è stato
chiarito con confronto esatto dei 198 header: variano solo date, commenti di
provenienza e percorsi dei messaggi static_assert, non il codice di serializzazione.

Tutti i 106 ticket e le 256 righe sono rivisti: 201 righe provate nel software,
nella build o nelle fasi storiche; 52 fisiche, 2 di CI pubblicata e una
contraddizione PRG-01 restano aperte. Il piano di banco è pronto con campi esito
vuoti. Restano da chiarire pin UART di espansione, polarità VPORT_SEL, limite
PRG-01 e URL della repository CI. Non si considera concluso ciò che richiede
misure fisiche. Dettagli: tools/FINAL_VERIFICATION.md e tools/PHYSICAL_ACCEPTANCE.md.
