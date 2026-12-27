# Timer: heartbeat interno e corpo di sostituzione separato

Piano registrato prima del codice. Perimetro SB-20, PRG-03/04, supervisore
Runtime; autorizzato dalla delega timing esplicita, senza nuova approvazione.

## Stato e ipotesi

Candidato formattato 1e1a4951: 38308 attese, media extra7,679310µs,
max84µs,39oltre50,2oltre80,zero oltre100/anticipi/crash; otto regressioni
programma/sessione e guardia10s passate. Prima finestra dello stesso codice
c2a41a82:38276,7,702424µs,max77. Il nuovo esperimento non eredita questi PASS.
La diagnosi precedente localizza attesa anche nel prefisso di risveglio;
non dimostra che l'heartbeat sia l'unica causa del massimo.

## Modifica da confrontare

Una sola variante di collocazione, default OFF: spostare l'intera funzione
esistente health_supervisor_heartbeat in IRAM, senza alterarne istruzioni C,
atomiche, fallback con mutex o chiamanti. Per rispettare8192B complessivi di
codice/letterali/padding, estrarre l'identico corpo if(pending) di
program_manager_runtime_round in un helper privato Flash non inline.
Il frammento condiviso conserva esattamente corpo e ordine; nella variante OFF
rimane nel punto originale. Nella variante ON cambia soltanto la chiamata.

pending=1/2 viene impostato dopo scheduler_stop_all nei comandi o restore;
il lavoro mantiene lo stesso contesto Runtime. Nessuna delega a Core0, nessun
nuovo task/coda/stato/buffer. Isolamento, quiescenza periferiche, lease dei
worker, replay, errori, conferme e rollback rimangono invariati. Nessun formato
wire/persistente, API pubblica o migrazione cambia. Non si dichiara cache-off
safe: sono funzioni ordinarie di task, non ISR.

## Risorse e rischi

Zero nuovi dati statici/heap. Possibile frame di chiamata aggiuntivo solo nel
ramo pending: misurare da assembly, limite64B aggiuntivi, stack allocati
invariati. IRAM selezionata totale deve restare<=8192B includendo heartbeat.
Non usare il solo totale dei simboli: verificare letterali e padding esatti.
Rischi: collocazione/literal pool, ordine del ramo estratto, stack nel cambio
programma; confronto del frammento e prove rollback/sessione mitigano.

## Confronto e ripristino

Compilazione SDK5.5.4 e profilo identico a1e1a4951 salvo nuova flag; audit LED,
protezioni, IRAM, frame e integrità del corpo prima di caricare. Un minuto
fisico stesso asset e due radio READY, senza traffico/ADC, timer1000µs.
Riportare media,max,oltre50/80/100,anticipi/crash e progresso del peer. Nessun
warmup filtrato. Se utile: otto regressioni e guardia10s; altrimenti ripristinare
il riferimento congelato con normale OTA e conferma SDK. Nessuna soglia,
frequenza, capacità o protezione si riduce; niente main/tag/release/eFuse.
