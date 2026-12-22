# DEC-R2-HOT-CODE-IRAM-20261222

Piano registrato prima del codice. Coperto dalla delega esplicita sul timing,
ribadita il 22 dicembre. Esperimento default OFF; nessuna promozione prodotto.

## Problema e ipotesi

Il riferimento senza osservatori cc2f ha 4500 campioni entro +1 ms, ma ritardi
tipici circa 200 µs e picchi fino a 670 µs; obiettivo sotto 100 µs ancora aperto.
Il solo indice bus ha aumentato compute del 6,1% ma introdotto un campione a
+1563 µs: scartato, ripristino cc2f in corso. Non usare l'indice nel candidato.
I precedenti witness mostrano lavoro VM nel percorso che rinvia altre scadenze.
Non attribuiamo alla cache quei ritardi: l'ipotesi da verificare è ridurre il
costo di esecuzione e la dipendenza dalla cache di due funzioni frequenti.

## Modifica e confini

Solo collocazione del codice tramite il linker della piattaforma ESP32-S3:
`interpreter_run_fragment` (1278 B nel riferimento) e
`scheduler_executor_checkpoint` (676 B). Usare il meccanismo ufficiale ldgen
con mapping di simboli, già presente nel SDK locale 5.5.4; nessun attributo SDK
in Application, nessuna modifica al SDK. Literal pool e allineamenti vanno
contati sul nuovo ELF, non stimati dalla sola dimensione delle funzioni.
Schema che muove solo text/literal in IRAM, senza spostare dati o tabelle.

Opzione CMake sperimentale OFF, richiede R2/first-resume e viene applicata solo
dal componente piattaforma. Non modifica C, funzioni, instruction budget, ordine
scheduling, frequenze, task/core/priorità, ISR, code, lock, stack, stato VM,
permessi, debug, watchdog, protocolli o formati persistenti. Le chiamate restano
in contesto Runtime: **non** sono funzioni sicure con flash/cache disabilitata;
i loro chiamati e dati possono restare in flash/PSRAM. Nessuna nuova API.
SIM resta funzionalmente identico. Nessuna modifica elettrica, eFuse o partizioni.

## Costi, rischi e alternative

Circa 2 KiB aggiuntivi di IRAM sottraggono capacità interna alla memoria dati:
verificare IRAM totale R2 contro 25d53 <=4 KiB, statici <=4 KiB, testo <=64 KiB,
heap iniziale task+code+timer <=12 KiB, stessi limiti stack. Richiedere margini
Runtime>=512 B e worker>=2048 B su nuova immagine se le misure sono utili.
Non presentare contatori startup come heap live o qualifica sotto ogni carico.
Se il linker muove più del previsto o supera budget, niente caricamento.
Cache/layout possono peggiorare altre funzioni: confronto fisico obbligatorio.
Alternative: mantenere cc2f; profilare più dettagliatamente; ulteriori migrazioni
al core0 cambierebbero proprietà e richiederebbero un piano distinto. Non ridurre
lavoro richiesto, capacità o precisione per far passare il confronto.

## Verifiche e ripristino

Prima completare il ripristino cc2f e il consolidamento funzionale già avviato;
nessuna prova temporale durante build host/SDK pesanti. Nuovo SDK/ELF/map e audit
compiler, IRQ, memoria, configurazione; solo i due simboli e literal pertinenti
in IRAM, oggetti Application invariati. Build opzione OFF riproduce mapping
standard. Nessuna nuova semantica da simulare come prova di prestazione.

Stessa scheda, sola USB, INFO e pacchetti; un caricamento e 60 s:
30 s assoluto 1 ms +30 s concorrenti 1/10/100 ms con compute. Considerare
mediane, p99, picchi, anticipi, oltre +1 ms e throughput, non un massimo isolato.
Solo se utile e senza regressioni: VM07 originale 600/60 s, 32 contesti, risorse,
reset normale dopo debugger e ripetizione mirata per l'evento raro. Nessuna
adozione con incremento degli sforamenti. Se fallisce o non migliora, ripristino
ordinario esatto cc2f con SDK confirmation e verifica dello stato. Conservare
anche risultati negativi. Nessun main/tag/release o criterio originale chiuso.


## Revisione del costo prima di ogni OTA

ELF4aadb5: +2304BIRAM/aliasDRAM controcc2f, totaleR2 +3584Bcontro25d53,
entro4KiB; zero nuovi statici, testo totaleR2+13732B entro64KiB. Il testo cresce
1288B controcc2f, da rendicontare: spostare funzioni lontano cambia il rilassamento
delle chiamate/literal al link. Non è costo zero o guadagno già misurato.
La prima guardia privata text<=1024B era più stretta del piano: non cambiarne
il limite globale; permettere la verifica di identità degli oggetti/placement
prima di decidere l'OTA, con massimo2KiB locale e budget totale invariato.
Un altro primo controllo indicizzava i simboli locali solo per nome: due copie
SDK di spimem_flash_ll_get_source_freq_mhz (una flash e unaIRAM, entrambe presenti
prima/dopo) sembravano falsamente spostate. Confrontare molteplicità e regioni
per ogni funzione, non una scelta arbitraria fra nomi duplicati. Conservare
entrambi i rilievi; nessun upload prima di audit corretti e positivi.

## Esito

9e42e6/SDKboot334,60s:mediane165µs singolo/172,5concorrente,ma un1ms a+1255µs. Scartato,nessuna adozione;VM07/32/nuova sonda non ripetuti. Ripristino cc2f richiesto,da verificare. Dati in tools/evidence/2026-12-22-r2-hot-code-iram/.
