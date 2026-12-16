# Proposta DEC-MEM-RMT-20261216 — recupero RAM interna

**Stato: variante da 16 KiB APPROVATA il 16 dicembre 2026; implementata; recupero statico verificato e Runtime creato. Avvio stabile ancora non accettato per watchdog System.**
Dopo la spiegazione, l’utente ha confermato: «si procedi con la proposta della memoria e continua quello che stavi facendo».
La conferma riguarda la variante raccomandata da 16 KiB e le verifiche descritte; non il pool da 24 KiB.
Questa revisione propone come prima scelta una modifica più circoscritta della
prima ipotesi di pool condiviso: buffer TX/RX alternativi nella stessa riga.

## Problema misurato e requisito

Il firmware riconosce correttamente la scheda senza matrice, ma l'avvio completo
fallisce creando Runtime. Una sola fermata al primo errore e sole letture dei
metadati SDK dell'immagine invariata mostrano:

| Risorsa | Osservazione |
|---|---:|
| Stack Runtime richiesto | 16384 byte |
| Maggiore blocco libero interno/8 bit | 11860 byte |
| Totale libero interno/8 bit, su heap distinti | 19671 byte |
| Heap RTC, blocco massimo | 7780 byte |
| PSRAM libera | 105412 byte su pool 2097132 |

Gli altri quattro contesti risultano creati, Runtime assente. I byte di heap
distinti non formano un singolo stack. PSRAM occupata al 94.974%: spostarvi
semplicemente 9504 byte di frame Flow supererebbe il 95% D59. Non alzare soglie
o ridurre capacità per far scomparire il sintomo.
[Misura completa](../../tools/evidence/2026-12-16-matrix/heap-metadata.json).

Ticket: HAL-03, HAL-06/IO-04, CTX-01, HLT-01/02. Invarianti D13, D59,
D82/D83, durata buffer asincroni e ISR; riferimenti nel manuale originale sotto
reference/11_implementazione/ e reference/12_backlog/.

## Variante raccomandata: memoria alternativa TX/RX per riga — 16 KiB

Solo platform/esp32s3/hal_pulse_esp32s3.c. Oggi ciascuno dei 16 PulseJob
contiene sia items[256] (1024 byte TX), sia words[512] (2048 byte RX).
Sono 3072 byte per riga, 49152 byte complessivi, oltre ai metadati.

Il percorso esistente consente una sola operazione per riga: prepare rifiuta
un job non IDLE; il flag rx resta fisso fino alla cleanup e al completamento.
TX usa items, RX usa words. Non sono usati contemporaneamente nello stesso job.

Rappresentare quei due array come membri alternativi di una union privata:
2048 byte per riga, 32768 byte totali. Risparmio atteso **16384 byte**,
senza introdurre un pool fra righe. Verificare sizeof, mappa ELF e heap reale.
Ogni riga mantiene il proprio spazio indipendente dalle altre quindici.

Preservare stati, prepare, worker, callback, cleanup e NOTICE/IDLE. Il cambio
TX/RX deve essere possibile solo dopo rilascio confermato del canale/encoder
e dopo il completamento già previsto. Una coda piena o cleanup BUSY mantiene
il job occupato; nessun riuso anticipato. Il rischio da verificare è proprio
una sovrapposizione indebita delle due direzioni durante cancellazione/teardown.

Restano invariati 16 descrittori/righe, 256 elementi TX, 512 word RX, limiti
hardware, dimensioni delle acquisizioni, comportamento di ammissione/errore e
completamenti correlati. Nessun dato IRQ/DMA in PSRAM, nessuna allocazione nuova
nelle callback. Nessuna nuova API HAL/Flow, ISA, task, ordine/priorità/core,
stack 8192/16384, partizione, NVS, pin o eFuse.

## Prima ipotesi, conservata come alternativa NON APPROVATA — 24 KiB

La prima proposta riuniva i soli buffer RX in quattro buffer da 2048 byte,
legati ai quattro canali RX hardware ESP32-S3 (SOC_RMT_GROUPS=1,
SOC_RMT_RX_CANDIDATES_PER_GROUP=4). Avrebbe recuperato circa 24576 byte,
preservando i 16 descrittori e tutti i buffer TX. Non ridurrebbe il limite
hardware già esistente, ma introdurrebbe proprietà e rilascio di un pool tra
righe, con più casi da verificare su saturazione, cancellazione e callback.

Non è più la prima scelta: prima verificare la variante da 16 KiB, che conserva
la proprietà per riga. L'approvazione della variante da 16 KiB NON autorizza
il pool da 24 KiB. Se il risparmio non basta, fermarsi e presentare un altro piano.

## Verifiche e ripristino

1. Test del vero backend con SDK modellato: TX/RX alternativi sulla stessa riga,
   operazioni su righe diverse, rifiuto del riuso mentre occupata, dati distinti,
   timeout/cancel, coda piena e cleanup incompleta. Nessun criterio ridotto.
2. Pulse/encoder/I/O/Safety e SIM; suite complete normali e sanitizzate e
   concorrenti, con fattori temporali e asserzioni invariati.
3. Quattro build SDK; confronto RAM statica/heap, capacità e IRAM, immagini.
4. Avvio sulla stessa scheda, Info senza matrice, righe isolate, margini heap/
   stack e assenza di riavvii. Usare l'uscita Safe esistente solo dopo stabilità;
   nessuna cancellazione indiscriminata dei contatori o della calibrazione.
5. Se l'avvio o i margini restano insufficienti, registrare il fatto e fermare
   ogni ulteriore cambiamento di risorse in attesa di un nuovo piano confermato.

Rollback: revert della modifica isolata alla struttura privata e ai test;
nessuna migrazione di dati/protocolli. Backup flash originale e diagnostica
usb_echo verificata restano disponibili. Non dichiarare chiuse le prove RMT
fisiche o tutte le 51 righe di banco sulla sola base del risparmio di RAM.

## Esito della variante approvata

[Report e prove](../../tools/RMT_MEMORY_2026-12-16.md):16384 byte recuperati; suite149/149 normali e ASan/UBSan,38/38 nativi normali e sanitizzati; quattro build e controlli immagine/IRAM superati. Runtime ora creato sulla scheda, ma resta watchdog System. Nessuna estensione del piano memoria è stata applicata.
