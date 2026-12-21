# Scadenza effettiva,Ready e prima istruzione — fase2 del21dicembre2026

Seconda fase già approvata diDEC-DEADLINE-OUTLIER-TRACE, eseguita dopo che il solo healthatomic non risolve gli outlier. Solo diagnostica, nessuna nuova politica di scheduling o modifica funzionale in questa fase. SBB_DIAG_DEADLINE_TRACE/R1/healthatomic ONnel banco, tutti defaultOFF; nessuna adozione del prototipohealthatomic, che non aveva dimostrato vantaggio di calcolo.

## Misura fisica

SchedaB30962499065124, solaUSB/senza peer/carichi/matrice,240MHz/SDKDebugOg protetto/PerformanceO2. Immaginee8294575f7d61a16c05bbea5fceca2a7e4013a4c3f6e725c41d8ea771fe29d94,1425120B,boot222. Stessa immagine/boot/programmaper30s sondaOFF+30sON,1000campioni ciascuno, calcolo concorrente. Warmup2s dopo gate, iniziale10s del programma separati; nessun debugger durante le finestre. Il programma termina i1000wait prima della fine della finestra, poi continua solo il calcolo: non è un’ora di carico o una prova continua di scadenze per60s.

| Gate | Mediana dopo scadenza | p99 | Massimo | Oltre1ms/1000 | Calcolo utile |
|---|---:|---:|---:|---:|---:|
|OFF|328,5µs|708µs|1189µs|2|37134,28iter/s|
|ON|385µs|745µs|1206µs|1|37137,36iter/s|

Costo dinamicoON/OFF+0,0083% lavoro utile, compatibile con variazione fra finestre, non un vantaggio. Costo fisso compilato e perturbazione delle latenze restano distinti; OFF è−2,22%circa rispetto alla precedente immaginehealthatomic, fra boot diversi. Non derivare percentualiCPU per-core o qualifiche generali. Nessun anticipo osservato. Outlier persistono,1ms non risolto.

## Caso peggiore correlato

La sondaRuntime ha completato1000campioni, invalid0/canceled0. Tiene un campione corrente e il solo peggiore delPT0,senza modificare i32contesti. Allarme iniziale lungo escluso. Dati diStop/Unload/cambio programma/hold vengono invalidati, non riassociati alla nuova epoch. Ready è misurato nel percorso diresume, ingressoVM prima della prima istruzione dopo validazione del turno: sono puntiC osservabili, non frontiGPIO o un’azione utenteISR.

Scadenza65935175, esattamente quella del campione592pubblicato:

| Punto | Rispetto alla scadenza |
|---|---:|
|Ingresso effettivo nelsleep conwake autorevole|−932µs|
|ArmamentoSDK completato|−647µs|
|UltimoIRQ fresco/coerente nella finestra|−8µs|
|Inizio intervallo della presa del mutexrighe|+98µs|
|Fine intervallo della presa|+648µs|
|PreparazioneReady|+1050µs|
|IngressoVM|+1113µs|
|Letturatime_now dopo ilwait|+1206µs|

IRQ durantefaseScheduler4, ingressoVM incheckpoint13. Flag15, timestampIRQfresco/coerente, ma generazione dell’allarme non formalmente certificata: non spacciare il dato per latenza puraIRQ. Non c’è evidenza di un timer in ritardo in questo campione.

Stessa scadenza: intervallo550µs attorno a xSemaphoreTake in row_manager_detach_status (row_manager.c:184), massimo su47130ingressi a lock,invalid0. Comprende descheduling,interrupt e costo sonda: non550µs esclusivi di contesa e non prova di chi possiede il mutex. Restano402µs da fineintervallo aReady,63µsReady→VM,93µsVM→lettura. Il solo mutex non spiega tutto. analysis.json conserva correlazione/mappefase e intervalli, senza dumpRAM.

La [proposta successiva](../../../docs/architecture/PROPOSED_ROW_ADMISSION_SNAPSHOT_2026-12-21.md) introduce un riepilogo atomicoRuntime-only dello stesso esito di isolamento, senza saltareD85; l’utente la approva separatamente («Approvo il piano per le righe»). Non è implementata in questo checkpoint. Comm cambia anchevport.stage duranteilcommit: vietato leggere direttamente senza sincronizzazione i tre campi ordinari del risultato.

## Risorse e regressioni

Totale dati+464B rispetto25d53 =312BR1+152Bsonde (fase1+fase2), entro512B; fase2aggiunge80Balla fase1,entro160Bcomplessivi approvati per le sonde. Testo+9888B incl512BIRAM,configSDK identica,guardiecompiler/IRAM/checksum/frame/budget passate. Soloatomici32bit nell’ISR, nessuna coda/task/allocazione nuovi. Queryhealth verificata anche suquestoELF/oggetto: load/store32bit allineati senzahelper,SDK -mdisable-hardware-atomics mantenuto.

Snapshot separato dopoStop/Delete:Runtime watermark13256Bsu16377B osservabili (16KiB allocati),heapnetto248B,IRQcore1;halt0,1818s,core ripresi. Non è picco di tutte le funzioni. Dump e logdebugger privati esclusi.

12gruppi normaliON+12ASan/UBSanON+12normaliOFF passati. Quattro nuove regressioni: correlazione/una sola ripresa, incompleti/anticipi/cancellazioni e resetgate,wrap/saturazione,Stop/cambio programma/Unload non conservano un campione vecchio. Native concorrentihealth già verificati nel checkpoint precedente, non rieseguiti qui. Nessuna nuovaCI/suite integrale/fourSDK/periferica attestata. VM07da600eventi preparata ma NON eseguita: gli outlier persistenti richiedono prima un intervento mirato.

## Riproduzione e seguito

verify.py ricontrolla offline recordMCU,hash,coppie/quantili e calcolo: non è simulazione né nuova prova fisica. Programma/SBP/mappa inclusi. Nessun criterio originale modificato/chiuso,nessun main/tag/default modificato. Al checkpoint e8294575 è stato provato eStop/Delete verificato; ripristino intermedio25d53 avviato nella sessione29 prima della nuova approvazione righe. Vedere lo stato aggiornato di ripresa e il rapporto finale successivo per immagine selezionata/chiusura; non inferire una chiusuraUSB da questo checkpoint intermedio.
