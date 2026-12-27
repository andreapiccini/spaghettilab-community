# Timer: collocazione del controllo eventi IRQ

Piano registrato prima del codice. SB-20, BUS-04, contesto Runtime. Delega timing
esplicita dell'utente ancora valida; una sola modifica di collocazione per prova.

## Stato e ipotesi

Riferimento b6e081da:78202 attese in due finestre60s,extra medio7,507915µs,
max89µs,73oltre50 e3oltre80,zero oltre100/anticipi/crash. Questi contatori
non consentono di ricostruire quanti campioni superassero10µs.
Nuovo asset di sola misura: soglia informativa50→10,stesse istruzioni e mappa;
controllo fresco da60s sullo stesso BIN prima del candidato.

La precedente attribuzione suR7 mostrava stall istruzioni e tempo IRQ/critical,
ma non prova la causa dell'attuale89µs. Nel prefisso fra ritorno ricezione e
primo checkpoint VM, internal_bus_dispatch_irq è ancora Flash(87B codice).
Anche a coda vuota deve entrare nella funzione prima di riprendere la VM.
Prova causale: collocare l'identica funzione completa inIRAM,senza modificare
corpo,anelloIRQ,ordine pubblicazioni o posizione del checkpoint.

## Contratti e risorse

Nuova flag SBB_EXPERIMENT_PREFIX_IRQ_DISPATCH_IRAM defaultOFF,richiede il
profilo heartbeat/wait corrente. Nessun nuovo task,dato,heap,API o formato.
Corpo C e chiamanti identici: eventi FIFO con timestamp originali; a coda vuota
stesso controllo e medesimo ritorno. Non ridurre frequenze,capacità o protezioni,
non rimandare eventi,non anticipare VM rispetto ai completamenti. BUS-04 e
contratto runtime/completamenti restano invariati. Nessun claim cache-off safe:
sono funzioni ordinarie di task e publish può richiamare Flash.

Spazio disponibile321B nel budget8192 di codice/letterali/padding. Prima di
caricare verificare collocazione completa,zero dati statici aggiunti,stesso
frame,SDK/clock/config identici,tranne nuova macro. Rischio: il collo di
bottiglia è altrove; scartare se non migliora media/coda,conservando fallimenti.

## Prova e ripristino

60s fisici con nuovo identico asset sul riferimento e sul candidato,radioREADY,
peer compute invariato,nessuna misura filtrata. Confrontare media,max,oltre10,
80,100µs,anticipi/crash e progresso del peer. Se utile: conferma60s e prove
pertinenti BUS-04/programma/rollback. Altrimenti normaleOTA del b6e081da
con confermaSDK. NessunJTAG necessario,nessuna soglia allargata o nuova release.
