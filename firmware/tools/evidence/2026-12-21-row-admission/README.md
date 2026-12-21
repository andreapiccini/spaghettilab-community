# Riepilogo isolamento perScheduler — prove21dicembre2026

DEC-ROW-ADMISSION-SNAPSHOT approvata («Approvo il piano per le righe»). Nuovo riepilogo atomico del medesimo risultatoD85, consultato dal soloScheduler; query generica ancora sotto mutex. Publisher unico a ogni unlock delle righe, compresiCommcommit/recovery/errori;BUSY prima di nuove operazioni,OK dopo le verifiche esistenti. Nessuna lettura diretta non sincronizzata dei tre campi, nessuna eliminazione di guardie. Flag sperimentale defaultOFF, definizione privataRowManager/Scheduler senza ricompilareSDK invariato. Nuova parola4B assorbita nell’allineamento: delta netto dati invariato,464Btotali rispetto25d53. Non è adozione nel prodotto.

## Caso singolo e requisito originale superati nel banco

B30962499065124,solaUSB/senza peer/carichi/matrice,240MHz/SDKDebugOg protetto/PerformanceO2. Immaginedff642dd52425afb84f0b73af28fe961951db1d7d7c7b5c3fe412fffeed7f21d,1426112B,boot224. Healthatomic/R1/trace2 costanti rispettoe8294575 salvo nuovo snapshotON.30sOFF+30sON,1000campioni diwait_until1ms+calcolo per fase;warmup2s/startup10s separati,nessun debugger nelle finestre.

| Gate | Mediana | p99 | Massimo | Oltre1ms/1000 | Calcolo utile |
|---|---:|---:|---:|---:|---:|
|OFF|289µs|720µs|981µs|0|38192,57iter/s|
|ON|373,5µs|754µs|859µs|0|38094,35iter/s|

Valori dopo la scadenza, non tempo totale. Nessun anticipo. Rispettoe8294575,lavoroutileOFF+2,85%,ON+2,58%circa; costo dinamicoON/OFF−0,257%. Boot diversi, stesso programma/flag/carico salvo opzione; nessuna percentualeCPU per-core o somma di risparmi storici.1000cicli terminano prima della finestra, poi continua il calcolo: non è carico continuativo di scadenze per un’ora.

VM07originale,programma loop_and_counter invariato: **600/600pubblicazioni100ms entro±1000µs,max968µs**,60s di scadenze con calcolo concorrente, sondaOFF. Fase ricavata indipendentemente da variabiliVM congelate, non dal primo record. Dati/programma in vm07/. Questo supera quel caso fisico, non tutti i criteri del ticket o una garanzia generale1ms.

## Caso concorrente ancora FALLITO

Stesso firmware/boot,programma nuovo con quattroPT:wait_ms1(1000campioni),wait_ms10(200),wait_ms100(50)+calcolo,30s sondaOFF. Tempo tra lettureVM comprende setup/syscall, aggiuntivo oltre la richiesta:

| Richiesta | Mediana extra | p99 | Massimo extra | Oltre1ms |
|---|---:|---:|---:|---:|
|1ms|336,5µs|1162µs|1652µs|29/1000|
|10ms|381µs|1432µs|1574µs|26/200|
|100ms|355µs|1025µs|1025µs|1/50|

Nessun anticipo. Pause delcompute con variabili stabili,Resume con progresso,Stop/Delete passati;livelli ripristinati e boot224stabile. Questi fallimenti restano: **non dichiarare risolto1ms per più attese**, non promuovere o faretag.

Ulteriore sonda30sON, stesso firmware ma programma con pubblicazioni aggiuntive per timestamp: non è confronto diretto di prestazioni col precedente.1000/200/50validi,oltre1ms19/26/3,max1718/1881/1122µs. Nel campionePT0numero327:prima letturaprogramma518423028,scadenza effettiva518424033,Ready+426µs,ingressoVM+1672µs,lettura+1713µs. **Ready→VM1246µs**,lettura41µs dopo ingressoVM;callspanextra1718µs include5µs di setup prima della scadenza effettiva.1000campioniC,invalid0/canceled0.IRQadvisory−68µs,faseIRQregistro2,inizioVMscheduler4; armamento specificoPT0 non osservato (può esserci un altro minimo globale), nessuna prova di un guastoIRQ.

Massimolock782µs ainternal_bus_program_epoch sualtra scadenza: non attribuirgli il caso327. La prova localizza l’attesa dopoReady,non ogni causa esclusiva dei1246µs. [Nuovo piano](../../../docs/architecture/PROPOSED_DEADLINE_BURST_BUDGET_2026-12-21.md) successivamente approvato («Approvo il piano per le scadenze concorrenti»): condividere7crediti prioritari per servire piùPTscaduti prima della manutenzione, stessi448istruzioni massime/giro,nessuna adozione implicita. Non implementato in questo checkpoint.

## Correttezza e risorse

12gruppi normaliON+12ASan/UBSanON+12normaliOFF passati.3nativeASan/UBSan passate:row_threads,i2c_shutdown_threads,entry_watchdog_threads. Nuovi test leggono prima lo snapshot poi la query protetta (per non mascherare aggiornamenti mancanti), confrontano ogni passo delle transizioni,barrieremultiple/idempotenti/erroristicky/recovery, attesaCommcommit e fallimentoVPORT con taglio fisico modellato. Sono regressioni, non prova dei tempi MCU o di tutti i dispositivi.

Budget totale464Bdati,+10872Btesto incl512BIRAM,SDKconfig identica,guardiecompiler/frame/IRAM/checksum/budget passate. Query33B, nessunacall,load32bit allineato verificato nell’oggetto e byteELF;SDK hardwareRMW disabilitati invariati,helperRMW preesistenti dei faultmask conservati. Runtimewatermark13256B dopo screening,13128B dopo prova concorrente,su16377B osservabili (16KiBallocati);heapnetto248B,IRQcore1. Snapshot separati0,1671s/0,1583s,core ripresi,nessun dumpRAM/logdebugger pubblicato.

verify.py rilegge datiMCU/hashes/quantili,successi e FALLIMENTI, non simula la scheda. Firmware al checkpointdff642dd,Stop/Delete/righeisolate;sessione29/USBmantenute per il nuovo piano già approvato. Ripristinointermedio25d53/SDK/boot223/60s+funzionali eseguito prima del candidato;stato finale/chiusura nel rapporto successivo. Nessun default/main/tag o criterio originale modificato/chiuso.
