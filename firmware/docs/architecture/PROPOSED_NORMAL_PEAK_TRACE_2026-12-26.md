# DEC-NORMAL-PEAK-TRACE — misurare prima di correggere

L’utente richiede esplicitamente di localizzare e correggere il picco normale85µs, autorizzando cambi architetturali ragionati e proveMCU60s senza allargare soglie o peggiorare funzioni. Il riferimento del confronto è il fast-tail36441611 già misurato:35439attese/7,824120µs medi/85max/0oltre100;3ca è oggi sul banco conowner150/boot650. Nessun nuovo obiettivo della checklist.

## Sonda limitata sullo stesso profilo

Riutilizzare MINI defaultOFF insieme al solo fast-tail (rimuovere esclusivamente la loro incompatibilità di configurazione; le altre incompatibilità rimangono). SDKidentico e nessuna modifica funzionale. Registra scadenzaoriginale,IRQ,istanteprima di interpreter_resume e clock ORIGINALE letto dalla prima istruzione dopo wait(SYSCALLtime_now nella fixture). Quest’ultimo include il dispatch dell’istruzione: non è un timestamp separato all’ingressoC. Non spostare l’origine del tempo e non sottrarre artificialmente il costo della sonda.

Al marcatoreopcode esistente aggiungere protothread nei bit16..23;type4 nei bit24..31,opcode nei bit8..15,fase4 nei bit0..7. Aiuta a distinguere lavoro del programma timer epeer compute. Struct≤128B+wordfase4B,nessuna coda/task/lock/log,reset soloLoad e dati conservati dopoUnload. Tutti23simboli precedenti,INTERAcallback e2helper aggiuntivi contati conletterali/padding entro8192: seoltrecap noncaricare.

Build/hash/macros: unica MINIaggiuntiva sul BINfast-tail;SDKdelta0,auditLED/IRAM,OTAordinariaSDKconfermata. Stessa fixture390B/266Bcode/SHA d1f620393d46a5298b9dc9dd066fe906204c2648f22553a91d8904f32731bbd0,due radioREADY,60s(normale,nessunuploadconcorrente),primi5strialinclusi. Nonripetere gli8casi programma giàpassati sufast-tail perunasola sonda osservativa; dichiarare preparazione mappingnonprimata. La sonda perturba le distribuzioni: non chiamare il suopicco «gli stessi85µs» o una qualifica.

DopoStop/Delete/radioOFF leggere solo hashapp+struttura conJTAGlimitato50ms,correlare conteggio/massimo confixture e preservare unmatched/alreadydue. Accodare PRIMA normaleOTAfast-tail36441611 perripristinare watchdogSDK; nessuna altra misura dopoJTAGprima della confermaSDK. Poi registrare un piano di correzione diretto dal dato e confrontare60s senza sonda; mantenere solo beneficio, altrimenti3ca pronto. Capacità,frequenze,deadline,stack,buffer,protezioni e8192 invariati. Nessun eFuse/key/bootloader/full-erase/main/tag/release.

## R2 — distinguere ISR da attesa successiva, prima di correggere

Prima prova MINI normale:34013attese,9,176286µs medi/113max/6oltre100,zeroanticipi/crash/unmatched. Conteggio/massimo coincidenti confixture;IRQ−66µs,IRQ→ready173µs,ready→clock6µs;fase11(codaRuntime/ritorno al giro). Non prova che quei173µs siano interamente lavoro del task: includono la callbackISR e il kernelnotify. Prima dicambiare tail/scheduler misurare l’uscita della callback.

Nuovaflag defaultOFF SBB_DIAG_MINI_IRQ_EXIT,richiedeMINI. Stessa struct ebudget:versione2 dichiara peak_phase/ready_phase/irq_phase come timestampuscitaISR,non faseopcode. Aentrata non scriverefase;dopo originale hal_runtime_deadline_signal(),leggere esp_timer_get_time e registrarlo,poi restituire lo stesso woken. Nessuna chiamata duplicata/omessa al kernel,nessun cambiopriorità/yield/pending. Le3istruzioni di loggingfase iniziale rimosse compensano il nuovo clock;contare l’intera callbacknelcap8192,nessun dato/task/locknuovo. Tutti gli altri timestamp/counter/fixture restanoidentici;costosondadichiarato,mai sottratto artificialmente.

Stessa60snormaleradioREADY,nessunprimingaggiuntivo/flashstress. Hash+struct dopoStop/Delete,ritornonormaleFastTailSDKconfermato giàpreparatoPRIMA delprobe. Interpretare esclusivamenteversione2 e verificare monotoni IRQ≤exit≤ready≤clock e somma segmenti;se noncorrispondente dichiararenonattribuibile. Differenziare ISR(kernelnotify/driver) da taskprima diunapropostacorrettiva. Le protezioni/clock/capacità/soglie rimangonoinvariate. Autorizzazioneesplicitadell’utente al timingedarchitettura,piano prima codice.

## R3 — identificare il task, senza dereferenziare memoria ritirata

R2fisica34016attese/9,251235µs medi/130max/7oltre100,zeroanticipi/crash/unmatched. PiccoIRQ−71µs,callback2µs,uscita callback→ready194µs,ready→clock5µs. Non correggere il kernelnotify per questo dato: la callback non è la parte dominante. Prima di spostare checkpoint che potrebbero alterare l’ordine completamentoIO/timeout, identificare il task interrotto e il flagwoken.

FlagdefaultOFF SBB_DIAG_MINI_TASK, richiedeMINI edèincompatibileIRQ_EXIT. Structversion3: campi phase sono TaskHandle corrente all’entrataIRQ;bit31aggiunto dopo l’originale singolo signal indica woken. GetterufficialexTaskGetCurrentTaskHandle giàIRAM,nessunlock/chiamate duplicate. Restituisce lo stesso woken,non cambiapriorità o scheduling. Payloadmemoria invariante≤128B,codice completo nelcap8192;seoltrecap noncaricare.

PostStop/Delete/radioOFF leggere solo hashapp+struct e3handle persistenti noti(runtime_receiver,ipc1,xTimerTaskHandle). Nessuna letturaTCB/nomi/stack se taskignoto,perchéuna radio potrebbe averne giàliberato lamemoria. Confronti di indirizzo soltanto.60snormali,stesse condizioni/guardie del R2 e normaleOTAfast-tailconSDKconfermataobbligatoriasubito dopoJTAG. Distinguere yield/precedenza task da lavoro Runtime;non inferire automaticamente la causa da un indirizzo ignoto. Piano nelperimetro espressamenteautorizzato prima del codice.

## R4 — punti del prefisso Runtime, nessuna modifica funzionale

R3fisica33960attese/9,264105µs medi/133max/5oltre100,zeroanticipi/crash/unmatched. IRQ−69µs,IRQ→ready196µs,ready→clock6µs. Nel picco l’interrotto èproprioRuntime(handle confrontato con runtime_receiver),woken0,nonIPC1 néTimerTask. Questo non esclude una preemption successiva,ma localizza il percorso da esaminare. HeartbeatR2 ègiàatomico: non modificarlo assumendo un mutex.

FlagdefaultOFF SBB_DIAG_MINI_PREFIX, richiedeMINI senzaEXIT/TASK. Structversion4 aggiunge5peak_stageuint32;5wordlatest separate,wordfaseesistente:≤128B complessivi. Timestamp di entrata round(primaHeartbeat),dopoHeartbeat,doporefreshdeadline,doposcheduler_wait_us,dopohal_runtime_receive. All’entrataazzeraregli altri4latest,quindi nessun dato ereditato da un giroprecedente. A nuovo massimo, DOPO ilclockORIGINALE, copiare latest nella struct. Nessun campo influenza esecuzione o scheduling. Disabilitare SOLO il marcatoreopcode della sonda inquesta modalità; i marcatori di modulo restano. Eventuale tempo fra punti include preemption eattese,non èCPUpuro.

Stessa60snormale/stesso profilo/guardie del R3;monotonia e appartenenza dellacattura prima diattribuirecostiaunafunzione. Il cap8192noncambia: provare ilcollettoreIRAM e contarlointegralmente. Se necessario, inquesta SOLAsonda ilcollettore di massimo può stareFlash DOPO che iltempo utente èstato acquisito, dichiarando la perturbazione extra;non spostare mai ilclock per ridurre il valore misurato. Nessunqualificaperilprofilo diagnosticato. DopoJTAGlimitato,OTAordinariaFastTailconSDKconfermataobbligatoriagiàpreparata. Nessun APIproduttivo/task/coda/limite/protezione nuovo, nessuna correzione finché ilgruppodominante nonèmisurato. Piano nelperimetroautorizzato prima del codice.


## R5 — correzione di collocamento, nessun riordino

R4 fisica34998attese,media9,052517µs,max124µs,1oltre100,zeroanticipi/crash/unmatched. Cattura coerente:IRQ=25447019,due=25447084,ready=25447202,clock=25447208. Prefisso5punti=25447041/25447063/25447070/25447104/25447150. QuindiIRQ→entrata22µs,heartbeat22µs,refresh7µs,calcoloattesa34µs,receive46µs,postreceive→ready52µs,ready→clock6µs. Somma−65+22+22+7+34+46+52+6=124. Non chiamare questi intervalli CPU pura né prova di un singolo lock: includono cache e preemption. Non sono l'esatta precedente cattura85µs; la sonda perturba il profilo.

Ipotesi mirata da falsificare: il prefisso oggi inFlash aggiunge latenze distribuendole fra chiamate. Provare soltanto la collocazione IRAM di scheduler_wait_us,health_supervisor_heartbeat e context_task. Rispettivamente~198/102/9B prima del link,più tutti literal/padding nel capR2 totale8192. Non spostare checkpoint o completamenti,non modificare algoritmo,priorità,frequenze,lead64 o scadenza reale;nessun nuovo dato persistente/heap,nessuna rinuncia a heartbeat o code. Nessun requisito cache-off-safe: i rami generali continuano a usare i normali lock/servizi. Non è un bypass del supervisore.

FlagdefaultOFF SBB_EXPERIMENT_RUNTIME_PREFIX_IRAM richiedeSDK,R2,extendedwake e timer;linkerfragment con3simboli esatti. Preset esplicitamenteOFF. Prima prova60s normale SENZA alcuna sonda,stessa fixture e radioREADY,confronto al fast-tail36441611:35439attese,media7,824120µs,max85,0oltre100. Solo se beneficio concreto,seconda finestra60s e regressioni mirate;non dichiarare una garanzia dal solo massimo di una finestra. Non sovrascrivere baseline. Fallimento/nessunbeneficio→ritorno esatto3ca conOTAordinaria+confermaSDK. IRAMcap immutato;se3simboli nonentrano ridurre il gruppo prima del caricamento e documentare. Soglie/capacità/stack/clock/protezioni invariati. Piano prima codice nel perimetro di approvazione esplicita dell'utente anche per cambiarchitetturali.


## R6 — includere il confine del checkpoint, entro il tetto esistente

Primo60sR5normale37519attese,media7,526240µs contro7,824120,max94contro85,zerooltre100/anticipi/crash. Media migliore,nessuna prova di riduzione del massimo;secondafinestraR5 in corso. Nel v4diagnostico rimanevano52µs dopo receive fino a ready. Provare aggiunta del SOLO deadline_checkpoint(in contexts.c,~62B+12Bliteral) alla stessa collocazioneIRAM,senza modificare funzione/controlli/ordine. Il wrapper non è l'intero intervallo52µs:beneficio soloipotesi. Restano93B nelbudgetR5 di8099;noncaricare seilnuovobudget supera8192. Nessun dato/heap/stack/frequenza/lead/protezione nuovo. Allargamento del gruppo specifico nel medesimo perimetro di approvazione architetturaleutente,registrato prima del codice.

Nuovorootartefatti immutabili separato,stesso SDKfast-tail,sondeOFF;60s fisici e confronto aR5ancheprogresso concorrente. Non attribuire un picco basso di una sola finestra a garanzia. Se nonmigliora conservarne ilfallimento e tornare al migliore qualificato;nessunmain/tag o cambio presetON.


## R7 — ricezione completamenti ed eventi, invece del checkpoint

R5secondo60s37473attese/7,549462µs/max96/0oltre100;R6peggiora:36468/8,573791µs/max118/8oltre100. Nessun anticipo o crash,maR6SCARTATO. Non assume che tutto il codice inIRAM migliori: layout/cache e salti contano.

Il v4diagnostico indicava46µs nella ricezione e52µs dopo ricezione,che include dispatch degliIRQ. Provare gruppoalternativo:context_task giàprovato,hal_runtime_receive,hal_irq_take. Le ultime due mantengono esattamentecode,notifiche,lock eFIFO;solo collocamento. RipristinareinFlash heartbeat,scheduler_wait_us,deadline_checkpoint nel gruppoR7;nessunadellefunzioni viene eliminata,posticipata o diradata. Si sceglie un nuovo gruppo limitato perchéilcap8192nonpermettetuttoinsieme. Nessun dato/heap/stack/algoritmo/SDK/protezione nuovo. 23originali+3nuovi=26simboli,verificareletterali/paddingintegrali,noncaricareoltrecap. Piano prima codice nelperimetro autorizzato.

60s fisici normali senza sonde,confrontareprimaR5 e riferimento3644;nessunaqualifica dal solo massimo. Se beneficio ripetere60s e regressioni pertinenti;se fallisce ripristinare il migliore verificato. Il problema del picco85nonèancora risolto daR5anche semedia eprogressoconcorrente migliorano.


## Esito R7 e stato lasciato

R7due60s:37948/7,712185µs/max86 e37962/7,673753µs/max81;75910attese,mediaaggregata7,692965µs,max86,zerooltre100/anticipi/crash. Progresso concorrente2605366/2605973 contro2407697 nel riferimento(+8,2%circa),non CPUliberapercentuale. GruppoR2finale7392Bcodice+696Bliteral+44Bpadding=8132/8192B;IRAMimmagine+512B,DRAMstatica0delta.8casi programma/sessione/debug/rollback eguard10s passati. SchedaBINcaff0e79,SDKconfermato,boot662/crash0,Standby/programma vuoto/16FREE/radioOFF. NessunJTAGdopoOTAfinale,owner152chiuso. R7conservato perproseguimentocampagna;flagOFFdefault/preset,nessunadozioneV1. R6scartato,R5conservatocomeconfrontoconmediapiùbassa ma massimi94/96. Non èrisolto ilpicco85:86equivaleallafinestraprecedente,nessunlimitefisicofisso dimostrato. [Rapporto](../../tools/NORMAL_TIMER_PEAK_2026-12-26.md).
