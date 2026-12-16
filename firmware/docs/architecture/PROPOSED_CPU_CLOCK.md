# Proposta DEC-CPU-240-20261216 — margine di esecuzione sul core0

**Stato: APPROVATA il16 dicembre2026; implementata con il successivo filtro USB30ms approvato. Prove funzionali USB-only superate; qualifica sotto carico aperta.**
Conferma esplicita dell’utente: «si procedi con i 240MHz e i test scheda».
Il perimetro è il solo budget CPU nominale a240MHz con i controlli e il rollback
sotto; nessun’altra modifica a scheduling, risorse o protezioni è autorizzata.

## Problema e prove

Dopo DEC-MEM-RMT-20261216 Runtime viene creato e la RAM statica recuperata è16384 byte. Il firmware completo resta soggetto al watchdog: i log SDK identificano System/CPU0. Due arresti reali sul primo ingresso in `task_wdt_isr`, con immagine invariata, mostrano System a priorità2 nella lista READY: non è fermo in una HAL bloccante. Al primo arresto il suo battito è vecchio di circa1s; al secondo ha iniziato il controllo salute ma viene preemptato prima del feed. Un battito recente non dimostra che il watchdog sia già stato alimentato.

Nello snapshot a circa28.4s, il core0 ha circa0.022% di idle e System circa0.165% del tempo contabilizzato. Safety e bus_i2c0 insieme circa76.3%; gli altri task e interrupt consumano quasi tutto il resto. I contatori RTOS includono tempo ISR attribuito al task interrotto: non sono un profilo esclusivo delle singole funzioni. L’evidenza dimostra saturazione e starvation di System, non assegna tutto il costo a una specifica funzione. [Dati e limiti](../../tools/evidence/2026-12-16-system-wdt/system-starvation.json).

La configurazione SDK effettiva e il log di avvio indicano160MHz. Il manuale non stabilisce un budget CPU a160 o240MHz. L’ESP32-S3 supporta nominalmente240MHz: [Espressif](https://www.espressif.com/en/products/socs/esp32-s3), [datasheet](https://documentation.espressif.com/esp32_s3_datasheet_en.pdf). È una proposta esplicita di budget hardware, non una correzione già provata.

Ticket coinvolti: HAL-03, CTX-01, PWR-01, HLT-01/02 e criteri comuni di prestazioni; decisioni D13 watchdog, D59 risorse, D83 contesti/priorità. Fonte originale: contesti_esecuzione, scelte_implementazione e relativi ticket sotto reference/. Non riscrivere lo snapshot storico.

## Modifica proposta

1. In `sdkconfig.defaults` selezionare `CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=y` tramite l’opzione ESP-IDF5.5.4 prevista per ESP32-S3.
2. Costruire in directory nuove board/bench/demo/usb_echo e confrontare le configurazioni risolte con la baseline160MHz: ammesse soltanto le scelte CPU160/240 e il valore derivato, oltre ai percorsi di build. Nessuna sovrascrittura dei sdkconfig personali. Differenze ulteriori richiedono analisi prima del flash.
3. Se i collaudi passano, conservare240MHz come requisito di questa revisione e registrarlo nella guida, nella CI e nel bilancio risorse. Aggiungere una verifica della configurazione risolta per evitare di consegnare involontariamente una vecchia build160MHz.

Nessuna nuova API, messaggio, istruzione, formato persistente o migrazione. Stessa immagine per scheda con e senza matrice. Restano cinque contesti, gruppi/core e priorità attuali, stack8192/16384, code/capacità, buffer RMT per-riga, timeout, campionamento1ms, watchdog1s, soglie Safety e protezione Alert ISR. Non approva aumento di code, timeout o priorità, spostamento di System su core1, pool RX condiviso, cambi di frequenza dei bus o alimentazione delle righe.

La capacità di calcolo nominale aumenta del50%; il margine reale va misurato e non cresce necessariamente nella stessa proporzione perché esistono I/O, cache e contesa. Può cambiare assorbimento e temperatura: senza strumenti esterni non dichiarare collaudati consumo e margini termici.

## Verifiche prima della consegna

- Suite complete normali e ASan/UBSan, native normali/sanitizzate, quattro profili SDK; IRAM Alert/sampler, controllo immagine e trasferimento effettivo in SIM. Conservare limiti e asserzioni.
- Confrontare ELF/bilancio statico e configurazioni: RMT34304 byte/16 job, nessuna riduzione di buffer o stack. Confermare la CPU240MHz nel log della nuova immagine, con commit e hash propri.
- Sulla scheda USB-only: leggere e conservare i byte iniziali prima di Hello; verificare Info senza matrice. Dieci minuti di letture stato/righe/scatola nera e ping1s, un solo handshake, nessun recupero automatico: nessun watchdog o riavvio, nessun cambio dei contatori/generazione durante la prova. Non confondere nuovi Hello riusciti con sessione continua.
- Quantificare margine per core e intervalli dei battiti/feed rispetto alle scadenze esistenti, e stack high-water. Un arresto GDB altera i tempi: usarlo per snapshot/metadati, non per attestare dieci minuti stabili. Verificare anche la condizione senza client Flow.
- Uscire da Safe soltanto con il comando esistente dopo la stabilità, mantenendo programma fermo e righe isolate. Non cancellare contatori o calibrazione per ottenere il pass.
- I collaudi elettrici, CAN fra schede, RF, carichi/sensori e matrice non presenti restano aperti; controllare i divisori/clock SDK senza attribuire una prova elettrica alla sola build.

Se240MHz non dà margine e continuità sufficienti, registrare l’esito e fermare ogni altra modifica di risorse/scheduling in attesa di un nuovo piano. Non compensare con watchdog più lungo o heartbeat eseguito da un altro contesto.

## Alternative e ripristino

Ottimizzare il carico ridondante di Safety/I2C/Runtime potrebbe liberare CPU, ma richiede individuare e provare il singolo costo, preservando freschezza3ms e filtro10ms. Ridistribuire priorità/core o cambiare il lavoro per ciclo avrebbe impatto maggiore sui contratti; non è autorizzato da questo piano. Il passaggio nominale a240MHz è la prima prova circoscritta proposta, non una garanzia che ogni carico futuro rientri.

Rollback: rimuovere soltanto la selezione CPU e il relativo controllo, ricostruire la baseline160MHz in directory separata; nessuna migrazione di dati. Per il recupero resta l’immagine usb_echo160MHz già verificata, SHA256 `87f1a7b033f39f76474bf739f918743fd57d9fed98bbcd24b2d5f76b6de8710e`. Flash di soli bootloader/applicazione, preservando NVS/calibrazione/partizioni/OTA data; nessuna scrittura eFuse.

## Esito e arresto del16 dicembre2026

La prova600s si ferma dopo256s per rifiuto Flow0x0b01. Diagnosi successiva: evento USB_DISCONNECTED transitorio; non una prova riuscita e non un’autorizzazione a cambiarne il filtro. [Report completo](../../tools/CPU240_2026-12-16.md). Scheda ripristinata a usb_echo160MHz, eco10KiB superata. ExitSafe/fase senza Flow non eseguiti. CPU0 resta con circa0.54% idle; CTX-01/2 aperto. [Piano USB distinto, non approvato](PROPOSED_USB_CONNECTION.md).

## Follow-up con DEC-USB-LINK approvata

Il successivo candidato768cd97 combina CPU240 e filtro USB30ms, entrambi esplicitamente approvati. [Prove](../../tools/USB_LINK_2026-12-16.md): CI150/38/1 e verifiche locali complete verdi,600s continui/un solo Hello, ExitSafe e fase senza Flow,10KiB e ciclo fisico superati. Firmware completo restituito inIdle, non usb_echo. La prima prova fallita e la CI37/38 restano storiche e conservate. Non risolve il requisito CTX-01/2 sotto5%: carico70–76%, margine core0 circa0.69% idle nel campione; ogni nuova ottimizzazione di tempi/priorità/risorse richiede altro piano.
