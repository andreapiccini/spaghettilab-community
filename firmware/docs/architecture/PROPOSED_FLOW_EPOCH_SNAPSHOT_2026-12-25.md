# DEC-FLOW-EPOCH-SNAPSHOT — piano prima del codice

TIM-01/TIM-02, COM-03/04/05, DBG-01..05, invalidazioni di sessione.
Delega esplicita sul timing21dicembre ancora valida. Nessuna modifica delle
protezioni, autenticazione, chiavi o formati; CAN fisico resta in pausa.

## Prova correlata

Sonda7941119 sul candidato quiet57b4: worst deadline26971598,
IRQ26971585 (−13µs),READY26973404,resume26973437. Il lock del medesimo
evento è26971608..26973139,1531µs,caller4201b04c=flow_channel_epoch.
FaseIRQ2; stessa critical window valida id8241/epoch1:1726µs etichettatiRegistry,
113µsScheduler,totale1839µs. La sonda lock è filtrata perCore1, NON per task Runtime: può includere
callbackSDK/NimBLE suCore1. La coincidenza non prova un blocco del taskVM.
Questo resta un esperimento mirato sul getter realmente bloccante;
solo il confronto normale stabilisce il beneficio. Nessuna syscall o frammento di altroPT nella
finestra. L’etichetta di fase è l’ultima pubblicata, non uno stack: non
attribuire il caller a Registry senza una traccia dello stack. Il caller
concreto del lock è comunque flow_channel_epoch nello stesso intervallo.
Questi tempi sono strumentati, non prestazioni normali. Altri SDK/IRQ possono
restare cause diverse: nessuna promessa di worst-case100µs dalla sola lettura.

## Contratto proposto

Conservare generation e ogni coda/cache/pending sotto il mutex TX esistente.
Aggiungere atomic_uint4B allineato inDRAM. Getter acquire del solo token;
non protegge dati multipli né concede accesso alle code. Init pubblica1 soltanto
dopo la creazione riuscita del mutex (altrimenti0). flow_tx_clear è Comm-only:
dopo l'incremento anti-zero di generation pubblica release il nuovo token
ALL'INIZIO del ritiro, prima di svuotare le vecchie code sotto il mutex.
Così una lettura concorrente può invalidare prima i vecchi comandi, mai
prolungarne l'accettazione durante la pulizia. Non è un segnale che la pulizia
sia già terminata: gli accessi coerenti mantengono lo stesso lock.

I nuovi comandi di sessione vengono ammessi dal solo Comm dopo il clear;
le API di invio/retention/pending/sessione continuano a confrontare generation
sotto il lock. Esaminati i chiamanti app/middleware: token per correlazione/
invalidazione, non sostituti del mutex; nessuno accede alle tabelle TX mediante
il valore. Autenticazione radio e dispatch rimangono nei percorsi esistenti.
I soli writer sono init e clear, entrambi nello stesso file. Wrap e0 invariati.
Default prima dell'init0; cold init non è ammesso con contesti già attivi.

## Alternative, risorse, verifiche

Non saltare controlli di sessione o debug e non convertire le code in accessi
senza lock. Non rendere atomici tutti gli accessi a generation, che restano
correttamente sotto mutex. Nuovi dati≤8B con allineamenti, oltre ai16B delle
due modifiche precedenti; nessun heap,stack,task,coda o modifica capacità.
Statico/IRAM dal linker, getter load+barriere senza helper bloccanti verificato
prima di caricare. Stessi clock/SDK/protezioni/opzioni (instruction pollingOFF).

60s fisici stessa fixture: media/max/count100/500/800/1000,anticipi e calcolo
concorrente. Beneficio prima del consolidamento; poi debug, riconnessione,
watchpoint/capture, upload parziale/rollback, decoder/sessione e aggiornamento
fisico in uscita. Test host firmware_usb:7fallimenti identici già sul riferimento
18926dd con lo stesso profilo; non attribuirli alla patch né dichiararliPASS.
Se non utile/regressivo, ripristinare file e binario0626; conservare evidenze.
Nessuna nuova soglia né promozione20/20 implicita sul candidato.

## Esito consolidato della sessione25dicembre

Conservato nel bundle finale1bb4. Timer37,254µsmedio/max322 nella conferma. Controlli di sessione/debug/manual/capture/programma eOTA fisici completati; vedere report per limiti e provehost preesistenti. Il lock delle vecchie sondeCore1-wide non viene reinterpretato come Runtime-only.
