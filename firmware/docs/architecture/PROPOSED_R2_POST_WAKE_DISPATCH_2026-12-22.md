# DEC-R2-POST-WAKE-DISPATCH-20261222

22dicembre, piano scritto prima del codice. Coperto dalla delega timing ribadita
esplicitamente nella sessione corrente. Esperimento defaultOFF, nessuna adozione.

## Problema misurato e contratto

SCH-01/02/04,VM-03/07,D10/D11/D12/D85,RuntimeR2 e TIMING_CONSOLIDATION.
Reentry72f007: screening60s,1ms concorrente0/1000oltre+1ms,max927µs contro1059;
10ms ancora1/200oltre+1ms,max1071µs. VM07originale600/600entro±1ms,max972µs;
32contesti avanzano. Nessun requisito hard real-time o precisione nuova attestati.

Diagnostica separata18s,gli stessi osservatori:wait630/epoch9,935µs extra,
155finoReady e780dopoReady; tutto in fase4/scheduler_round. AltroVM PT1 inizia
52µs DOPO Ready e occupa647µs (482syscall annidate). Row witness734 è diverso,
30µs,non causa attribuita della stessa finestra. Si osserva lo spazio tra
wake_waits e la selezione normale: checkpointR2 oggi viene chiamato PRIMA di
wake_waits. Una nuova urgenza rilevata dopo può entrare nel percorso normale
D10 fino1000istruzioni anziché nel gruppo urgenteQ16. È un’ipotesi verificabile
nel codice e nel fixture; non attribuisce da sola tutti i ritardi a questo caso.

## Intervento e invarianti

SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH richiedeR2/Q16 e non si combina con
first-step/continuation/safepoints. Reentry restaON come controllo72f007.
Spostare solo la chiamata iniziale scheduler_executor_checkpoint in scheduler_round
subito DOPO wake_waits,prima di count/selezione/VMordinaria. Non aggiungere un
checkpoint: stesso limitecount<=32turni urgenti da16più un frammento ordinario.
Dopo la chiamata ricontrollare epoch e ammissione: Stop/pausa/configurazione/debug
non autorizzano istruzioni successive. Refresh iniziale,coda comandi iniziale,
EDF/rotazione,D10logico1000 e tutti i checkpoint post-frammento restano.

Tutti i moduli mantengono core/proprietà/task/stack/priorità e giri di servizio.
Nessuna nuova API,ISA,syscall,persistenza,ISR o struttura. Nessuna attesa attiva,
nuova tolleranza o soppressione di controlli. Zero nuova RAMstatica/heap/IRAM,
text<=1KiB/frame<=16B contro72f007,stessa catena di chiamate,da misurare.
Rischio: il checkpoint può elaborare Stop/Swap tra wake e il dispatch normale:
per questo la recinzione epoch/ammissione è obbligatoria. Una syscall già in
corso rimane cooperativa e può ancora aggiungere latenza.

## Verifiche e ripristino

Host solo regressioni: tempo attraversato dopo il controllo iniziale,scadenze
senza alarm pending (ammesso dalla gestione assoluta),callback lungo DOPO il
quantum16 di un altro PT: prima deve ripartire il PT già scaduto. Comandi,debug,
R2/reentry,32contesti,servizi e entry. SDKON e oggettoOFF,risorse/config/IRAM/frame.
Poi un upload e60s stessi asset/controlli contro72f007 (non il vecchio1faafe).
Se beneficio: VM07originale600/60s e32contesti; altrimenti flagOFF e prove conservate.
Dopo lettura aggregata15,9ms,reset normaleconUSB mantenuta e10s salutari prima
OTA. Alla fine ripristinare25d53esatto/confermaSDK. Nessun main/tag o criteriooriginale chiuso.

## Verifica host del fixture Health

La prima suite9gruppi ha rilevato due fallimenti entry_health anche con post-wakeOFF: il driver avanzava solo i5contesti originali e ometteva CONTEXT_SERVICE diR2. Il fixture ora esegue il vero worker condizionalmente aR2; nessuna soglia/heartbeat artificiale o modifica funzionale. Nove gruppi passati dopo la correzione; fallimenti originali conservati.

## Esito60s

Intervento isolato scartato:1msconcorrente0→2/1000oltre+1ms,max927→1291µs;10ms1→2/200 e100ms0→1/50. Nessuna adozione o precisione nuova. [Prove](../../tools/evidence/2026-12-22-r2-post-wake/README.md).
