# DEC-BUS-EPOCH-SNAPSHOT — screening timer ≤1,1 ms

Piano registrato prima del codice. Coperto dalla delega esplicita sul timing
del21dicembre, tuttora non revocata; non estende CAN, hardware o release.
Ticket: TIM-01/TIM-02, BUS-01/02, PRG-03/04 e DBG-01..05; riferimento bus
manuale7.5/9.1.2 e backlogE2. Nuovo obiettivo richiesto dopo la chiusura20/20:
misurare attese1ms con extra≤100µs, senza riscrivere gli esiti precedenti.

## Prova e ipotesi

Firmware normale06263594:33183misure, mediaextra47,802µs, massimo930µs,
3753oltre100µs,2oltre500µs,1oltre800µs,0anticipi. Due radioREADY, calcolo
concorrente, nuova fixture con istogramma; non identica alla vecchia66253.
Observer separato49ed76: IRQ29025388 contro scadenza29025397 (−9µs),
READY29026873 (+1485µs dopoIRQ), resume29026894 (+21µs dopoREADY).
Nello stesso intervallo hal_lock in internal_bus_program_epoch dura1252µs
(29025372..29026624), caller4201631a, faseIRQ3/debug. Nessuna syscall attiva.
L'osservatore altera i tempi: prova di contesa concreta, non misura del normale
né spiegazione automatica di tutti i3753extra>100µs.

## Cambiamento e contratto

Conservare program_epoch e tutte le tabelle sotto il mutex esistente. Aggiungere
un atomic_uint snapshot (4B, lock-free verificato nel target), inizializzato
a0 nell'init; pubblicare con release al termine della rimozione dei topic,
dopo ricostruzione degli indici e prima dell'unlock. Il getter restituisce
solo acquire(snapshot), senza acquisire il mutex. Non autorizza a leggere
tabelle non protette né correla da solo più campi: le API coerenti valore/epoch
restano sotto lock. Tutti i chiamanti usano il getter come invalidazione di
sessioni/recorder/debug, non come protezione dell'accesso alle tabelle.
Nessuna nuova API, task, coda, formato, capacità, timeout o persistenza.
Alternativa scartata: saltare debug/controlli di epoch; perderebbe invalidazioni.
Alternativa più ampia: mutex bus più corto; richiede prima una prova mirata.

## Rischi e verifica

Pubblicare lo snapshot prima della fine della mutazione sarebbe scorretto:
unico writer finale dopo gli indici; init precede avvio contesti. Il wrap32bit
resta identico. Gli altri accessi e confronti protetti non cambiano.
Build normale con stessi flag/config, nessun observer; confronto60s stessa
fixture, radioREADY e calcolo. Registrare media/massimo/count100/500/800/1000,
anticipi e avanzamento calcolo. Solo se beneficio concreto, regressioni mirate
di swap/epoch/debug/sessioni/recorder prima dell'adozione; nessuna qualifica
integrale dal solo screening. In caso regressione, revert dei due file e OTA
del binario06263594 congelato. Nessuna soglia allargata.

Nota preflash: il macro generale ATOMIC_INT_LOCK_FREE non vale2 in questa
toolchain. Il primo build si ferma sull’assert, prima del caricamento. Si verifica
quindi nel binario il percorso reale load/store32bit allineato: getter senza
chiamate a helper/lock, snapshot inDRAM. Non si presume lock-free dal solo tipo.

## Esito consolidato della sessione25dicembre

Conservato soltanto nel bundle finale1bb4 con i successivi hintProgramManager edepochFlow; isolato48,905µsmedio non scelto. Finale37,254µs/max322,24Btotali. Nessuna attribuzione esclusiva di tutte le latenze alle prime sondeCore1-wide.
