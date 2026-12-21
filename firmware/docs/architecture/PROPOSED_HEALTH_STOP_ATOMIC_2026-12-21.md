# DEC-HEALTH-STOP-ATOMIC-20261221 — correzione proposta

**Approvata il21dicembre2026:** risposta esplicita «Approvo la correzione proposta». Implementazione da eseguire nel perimetro sotto; variante defaultOFF, confronto fisico prima di adozione. La sonda approvataDEC-DEADLINE-OUTLIER-TRACE fase1 ha localizzato un blocco; questa è una proposta funzionale distinta sul contratto concorrente del supervisore. Nessuna autorizzazione implicita alla modifica della sicurezza.

## Requisito e prova fisica

TIM-01/TIM-02, VM-05/SCH-04, HLT-01 e guardiaD85/C1. Fonti:reference/12_backlog/backlog_e8_sistema.md, reference/06_sequenze/sequenze_7_sistema.md, reference/11_implementazione/contesti_esecuzione.md e schede/interfacce/macchine_a_stati, insieme alle noteHLT/riavvio già implementate. Preservare tutti i criteri originali e la proprietàRuntime dellaVM.

Immagine525040ec, stessa schedaB solaUSB/boot219/240MHz, confronto30sOFF+30sON. SondaON:un outlier su1000, ripresa1924µs dopo la scadenza81081240. Nello stesso caso e sulla stessa scadenza, health_supervisor_is_stopping aspetta il mutex da81081284 a81082682: **1398µs**, da+44 a+1442µs dalla scadenza. La prima letturaVM dopo ilwait è81083164, altri482µs dopo il lock. IRQadvisory81081229, prima dell’attesa: non è una misura della latenza puraIRQ né un certificato di generazione, ma il programma resta effettivamente fermo nel blocco dopo la scadenza.

50619attese osservate, nessun overflow, scope soloallarmi classificati brevi alla nuova armatura. Il chiamante è risolto sull’ELF esatto a health_supervisor.c:156; il mutex èhealth.lock. Questo localizza un intervallo dominante del singolo outlier attorno alla presa del mutex, non il suo proprietario concorrente né tutte le possibili cause future. I timestamp racchiudono xSemaphoreTake e includono eventuale descheduling/interruzioni e costo della sonda: non provano che tutti i1398µs siano blocco per contesa. La modifica resta un esperimento da misurare, non una causa esclusiva già dimostrata. OFF2/1000,max1387µs;ON1/1000,max1924µs. Calcolo38458,10→38531,76iter/s,+0,19%, compatibile con variazione fra finestre: non dichiarare vantaggio della sonda.

## Modifica minima proposta

Rendere **lo stato di arresto già esistente**, senza una copia/cache parallela, una parola atomica32bit lock-free. Soltanto health_supervisor_is_stopping legge direttamente quella parola invece di prenderehealth.lock. Gli scrittori continuano a cambiare lo stato sotto il mutex attuale; tutte le altre letture/scritture di dati composti, heartbeat64bit, armamento, fault, retained, cleanup ewatchdog mantengono il lock e l’ordine esistenti. Nessuna eliminazione del controllo di ammissione.

Stati0normale/1arresto/2riavvio invariati. Inizializzazione atomica solo prima dei contesti, nessun reset concorrente. Il passaggio a1 pubblica subito lo stop in modo fail-closed, come decisione sticky esistente: può essere visto prima che la capsula fault sia completata sotto lock, ma la query non espone la capsula e nessun dato composto può essere letto fuori dal suo lock. Non tornare a0 durante il funzionamento. Leggere conacquire, pubblicare conrelease o ordine più forte; verificare che la piattaforma compili load/store senza chiamate bloccanti. Vietati atomici64bit, spinloop o CASnel percorso caldo.

Nessuna variazione di massimi heartbeat, watchdog1s, cleanup500ms, Safety, priorità/core, clock, scansioni, timer, budget1000/64istruzioni, timeout, capacità32contesti, ISA/Flow o persistenza. Una query deve continuare a rifiutare l’avvio quando lo stato è1/2. health_supervisor_started resta sul percorso attuale, come le altre API.

Perimetro:health_supervisor.c/headerdocumentazione, CMake per variante sperimentaleSBB_EXPERIMENT_HEALTH_STOP_ATOMIC defaultOFF, testHLT/entry/admission e documenti. BackendSIM/ESP usano lo stesso C11; nessunSDK sopraHAL. Non adottare automaticamente nel prodotto né cambiaredefault: prima confronto fisico e regressioni. Nessuna migrazione di protocollo o flash; la struttura è privataRAM ricreata alboot.

## Alternative e rischi

Mantenere il mutex evita un cambiamento del contratto ma conserva il blocco osservato. Ridurre frequenza o saltare la query indebolirebbe la guardia e non è accettato. Alzare priorità, sostituire tutti i mutex, cambiareheartbeat o separareRuntime richiede un altro piano; non sono inclusi. Una cache periodica dello stop potrebbe essere obsoleta: non usarla.

Il nuovo accesso non sincronizza le altre informazioni del supervisore, che restano protette. Riesaminare tutti gli scrittori e chiamanti, incluse condizioni di errore/inizializzazione, senza presumere cheatomic equivalga a sicurezza dell’intera struttura. Altri mutex o fasi possono ancora generare outlier: questa prova non promette la soluzione generale o precisioneµs.

## Budget, verifica e ripristino

Massimo16Bstatici aggiuntivi per allineamento/parola, nessuna allocazione/task/coda. Restare nei limiti complessivi512Bdati/4096Bheapiniziale/+256Bframe/+24KiBtesto rispetto25d53; mostrareIRAM a parte. Se non passa, fermarsi prima del caricamento.

Regressioni mirate: stato iniziale/armato, stopsticky, resetfallito, timeout/esattezza dei confini, cleanup/capsula; rifiutoStart/Swap/manuale/firmware durantearresto, confrontoON/OFF e concorrenzaheartbeat/arresto nei test nativi già presenti. Normali eASan/UBSan, buildSDK/config/protezioni/frame/IRAM/checksum; testsoftware non attestano la latenza fisica.

Banco identicoB solaUSB: un nuovo caricamento confermato, confronto60s (30sondaOFF+30sON) stesso programma/costo e1000campioni per fase. Riusare525040ec come riferimento, dichiarando boot distinto. Verificare assenza anticipi, dati integri, conteggi, mutex residui e costo di calcolo. SnapshotGDB dopoStop/Delete, mai durante le misure; conservare anche regressioni/outlier. Se gli outlier continuano, usare la fase2 già approvata della sonda soltanto per misurare, senza ulteriori cambi funzionali impliciti.

Ripristinare immagine esatta25d53, confermaSDK,60s e comandi/programma10s/StopDelete,16righe isolate e livelliINFO,USBchiusa. Nessun erase/eFuse/rawRAM/NVS pubblicato, nessun tag/main. Adottare solo dopo beneficio fisico e verifiche; la qualifica originaleVM07 e tutti gli altri collaudi restano separati.
