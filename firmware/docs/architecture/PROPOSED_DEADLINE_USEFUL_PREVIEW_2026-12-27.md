# DEC-DEADLINE-USEFUL-PREVIEW-C1 — screening reversibile

Autorizzazione: delega esplicita dell’utente per modifiche temporali anche
architetturali documentate, senza rimuovere funzioni o allargare soglie.
Checkpointd846bc7, BIN63a ordinario protetto, boot681/crash0/Standby/righeFREE;
B192 e sonde congelati separatamente. Nessuna adozione anticipata.

## Problema e prova

B192 riduce media/max a6,90/35µs ma perde23% di progressi compute. La sonda
successiva raggiunge6,90/15µs, con fase coerente con tickCore1: non una garanzia.
C1 usa l’anticipo per fare lavoro puro READY, invece di aumentare solo lo spin.

All’arm:192µs soltanto se esiste un PT eleggibile,attesa residua almeno200µs,
e budget disponibile. Riserva128µs extra per finestra mobile di almeno1ms,
limite200µs: quindi al massimo un’anteprima per finestra; altrimenti64comeora.
Prenotazione conservativa, non rimborsata in cancellazione. Nessuna frequenza
ridotta. Il target vero resta identico e i timer non ripartono prima.

Nel checkpoint: comandi e ammissione comeoggi; per massimo256passi,un’istruzione
pura alla volta tramite r2_run e ledgerD10 esistenti, solo con margine>20µs.
A ogni passo controllare comandi/Stop/epoch/ammissione; ricontrollare il tempo
prima di eseguire dopo la selezione. Round-robin esistente per i READY.
Debug attivo disabilita l’eleggibilità; niente syscall,I/O,copie buffer,divisioni
variabili,callback/allocazioni nel lavoro anticipato. Sono eleggibili stack,
interi a costo breve,variabili locali/globali e salti condizionali/incondizionati.
Le altre istruzioni restano implementate e seguono il percorso normale.

Dopo il preview, controllo ack e wake_waits originali; nessun bypass di pending
nel normale interprete,nessuna ISA/bytecode wire cambiata. Se epoch o permessi
cambiano,interrompere e rivalutare il timer,non riconoscere una vecchia scadenza.

## Contratti e limiti

Nuove tre funzioni interne, solo flagOFF: Interpreter→Scheduler eleggibilità;
Scheduler→HAL hint d’ammissione e margine dell’anticipo. StatoHAL soloRuntime:
finestra64bit,budget16bit,armed8bit,admitted8bit,max16B incluso allineamento.
Zeroheap/task/code; non toccare ISR,priorità,watchdog,clock,capacità o soglie.
Helper di budget e preview possono restare inFlash prima della scadenza;
getter caldo IRAM e ogni incremento selezionato devono rientrare negli8192B.
Checkpoint richiede al massimo64B aggiuntivi sulla catena stack,da verificare.

Rischi: un’istruzione pur breve può subire stall/IRQ; il margine20 non è garanzia.
Spostare istruzioni fra PT può cambiare interleaving di globals; completamenti
in coda durante l’anteprima vengono osservati al giro successivo. Questo era
già possibile nello spinB,ma non prova compatibilità di produzione. Non introdurre
svuotamenti inventati di code senza contratto; nessuna adozione finché restano
aperti ordine eventi/timeout,Stop/debug/epoch,8PT,100µs,ADC/digitale e servizi.

## Prima misura e ripristino

SDK/profilo/config uguali a63a tranne flagC1; sonde eB192 OFF. ContareRAM,
IRAM e frame prima OTA. Screening fisico60s stessa fixtureA,radiosREADY,peer;
confrontare media,code e progressi compute. Nessuna suite lunga prima di beneficio.
Se fallisce o non migliora,ripristinare BIN63a con confermaSDK e guardia10s,
conservare patch/evidenze. Se migliora,checkpoint e regressioni pertinenti prima
adozione. Nessun bootloader/QE/eFuse/erase in questa prova.
