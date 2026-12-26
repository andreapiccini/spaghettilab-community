# DEC-RUNTIME-PRIORITY-TWO-20261225 — prova priorità localeCore1

Autorizzazione utente: risolvere picco299us prima di media10us;delega timing
21dicembre inAGENTS comprende priorità/architettura ragionate e confronti60s.

## Dati e ipotesi

Riferimento sperimentalePostServicePoll27,795usmedio/max197/661oltre100us.
Bitmap sola/combinata non dà vantaggio netto;TCPIPCore0 non conferma causa
principale(731oltre100us). AtomicSafetyRecheck riduce456sforamenti ma conserva
308usmax e media30,123us: non adottato per ora. Tutte le prove0anticipi/crash.

SDKconfig:Runtime suCore1priorità1,FreeRTOSTmrSvcpriorità1,noaffinity. Anche
se iltimerhardware arriva quandoRuntime gira,un tick o riattivazione dopo
unmutex può lasciare eseguire iltaskTimer con ugualepriorità prima diRuntime.
Non è ancora misurata la durata di quella preemption:questa prova verifica
l'ipotesi,non la dichiara causa certa del308us.

## Unico cambiamento rispettoPostServicePoll

Runtime1→2,stessoCore1/stack/gruppoUSER; workerServicesCore0priorità3 invariato.
Non usareCORE1_SERVICE_PREEMPT perché cambierebbe anche affinità/registry.
Nessun cambioSDK:TCPIPnoaffinity eTmrSvcnoaffinity restano originali,priorità18/1.
Safety5/I2C6 e tutti gli altri task,IRQ,watchdog,clock,buffers e capacità intatti.
FlagdefaultOFF,richiedeR2. Dati/heap/IRAM/PSRAM/stack0B aggiunti. BitmapOFF e
SafetyRecheckAtomicOFF;PostServicePollON come riferimento più utile sulla coda.

Rischio: minore possibilità deldaemonTmrSvc di usareCore1 mentre laVM è pronta.
TmrSvc può usareCore0,ma ciò non è una garanzia perCore0saturato. Non adottare
senza dati suprogressoSDK/VM e radio+ADC/TCP,digitale/debug,nessun aumento
disoglie o sottrazione di CPU minima garantita ai servizi. Le attese Runtime
e meccanismi esistenti di cooperazione rimangono;nessunbusywaitaggiunto.

## Prova e ripristino

NormaleOTA/confermaSDK,60s stessafixture1ms+peer/radioREADY,sondeOFF. Media/max/
oltre100/anticipi/peer. Se utile ripetere60s,poi regressionimirate,altrimenti
ripristinoRuntime1 ePostServicePoll/28669congelati. Nessuna nuovaora o garanzia
hard-real-time. Il requisito tutte≤100us rimane aperto finché non soddisfatto.
