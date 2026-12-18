# CPU per core e costo di sistema —18 dicembre2026

## Risposta breve

Il core0 è quello di sistema, il core1 ospita Runtime e i programmi utente. È coerente con l’architettura che il primo abbia più lavoro fisso. **Nell’assetto attuale, però, il sistema è quasi saturo e Runtime occupa una parte consistente del core1 anche senza programma utente.** Il task chiamato `system` non è tutto il core di sistema: da solo vale circa1,6% del core0.

| Core | Occupato medio | Libero medio | Intervallo osservato |
| --- | ---: | ---: | --- |
|0 — sistema |97,21% |2,79% |97,17–97,27% |
|1 — utente/Runtime |42,07% |57,93% |41,78–42,77% |

Misure sulla scheda fisica, completo0.6.0/SHA75c57f1f, progetto-Os e SDK-Og,240MHz, programma fermo, Safe4, senza matrice, radio spenta e nessun peer CAN. Sono quattro finestre diagnostiche di circa10s, separate dal collaudo funzionale; non vanno chiamate misure di WCET o latenze senza debugger. [Valori e metodo](evidence/2026-12-18-core-cpu/size-project-sdk-debug.json).

## Dove viene speso il tempo

Percentuali riferite **al singolo core della colonna**, non alla media dei due:

| Core | Servizio/task | Occupazione indicativa |
| --- | --- | ---: |
|0 |worker I²C interno |30,0% |
|0 |Safety |26,7% |
|0 |CAN, due task aggregati |23,9% |
|0 |Comm |9,6% |
|0 |timer SDK |4,4% |
|0 |task `system` |1,6% |
|0 |LED |0,7% |
|0 |USB |0,5% |
|1 |Runtime |42,1% |

IPC e righe sono trascurabili in queste finestre; il timer software senza affinità è circa0,007% di un core e non viene assegnato arbitrariamente a uno dei due. I contatori includono lavoro SDK e costi attribuiti dal sistema operativo: non sono un profilo per singola funzione. I due task CAN hanno lo stesso nome e sono dichiarati aggregati.

Sul core1 `round_runtime` esegue anche dispatcher IRQ, scheduler, dispositivi, debug, IO, misure, generatori, righe e comandi di programma. A programma fermo `scheduler_wait_us()` limita l’attesa a1000µs; rimane quindi un giro periodico dei servizi, non esecuzione di bytecode utente. Spostare questi servizi su un altro core non fa parte dell’ottimizzazione approvata: preservare gruppi, priorità e responsabilità.

## Quanto è normale occupare il core di sistema?

Non c’è una percentuale standard che renda automaticamente corretto questo firmware. Il costo va giustificato con frequenza, tempo CPU delle operazioni, carico massimo e rispetto delle scadenze. Il riferimento locale è il [bilancio originale del ciclo Safety](../docs/architecture/reference/11_implementazione/contesti_esecuzione.md):

| Passo pianificato | Budget originale | Significato |
| --- | ---: | --- |
| INA226, due registri a400kHz |circa250µs ogni1ms |circa25% del tempo del bus; **non automaticamente25% CPU**, perché il backend è asincrono e il task può bloccarsi durante l’IO |
| valutazione soglie |meno di20µs per ciclo |meno del2% di un core, se eseguita una volta ogni1ms; non è il costo dell’intero task Safety |
| altra richiesta I²C |circa200µs per ciclo |lavoro aggiuntivo previsto sul bus, da validare sotto carico |
| margine del ciclo |circa500µs |budget temporale pianificato, non percentuale Idle già misurata o garantita |

Il97% attuale, senza carichi aggiuntivi, lascia circa28µs liberi per millisecondo in media. È un punto di partenza con poco margine per espansioni/traffico; non basta dire «il core di sistema deve essere occupato» per accettarlo. D’altra parte, il solo utilizzo alto non dimostra che Safety abbia mancato una scadenza: servono anche misure temporali e prove sotto carico. Il42% sul core1 senza programma è costo del framework/SDK, non lavoro utile del programma utente, e va ridotto.

Il criterio originale CTX-01/2 rimane **CPU aggregata<5%**, attualmente non soddisfatto. La telemetria calcola la media dei due core:100% sul core0 e0% sul core1 corrispondono a50% aggregato. Per ottenere5% aggregato con core1 quasi vuoto, il core0 deve stare circa entro10%; se il sistema venisse invece accettato al30% con utente0%, il totale sarebbe15%, cioè un requisito diverso. Nessuna soglia viene cambiata da questo rapporto.

## Risultato del confronto R2 e prossimo passo

Nel collaudo senza debugger, stesso assetto e301campioni per600s: baseline73,9037% medio, Size-progetto71,0199%, miglioramento2,8837punti.600s+60senzaFlow, archivio515 stabile e sensori interni con qualitàGOOD/timestamp avanzanti superati; il requisito5% resta aperto. Le finestre per-core sono distinte e senza una sessione Flow attiva, perciò la loro media non deve coincidere esattamente con il71,0199% del collaudo.

DEC-SDK-SIZE-20261218 è stato approvato dall’utente con «Approvo il piano SDK Size». Il passo successivo è compilare anche i componenti SDK con-Os mantenendo configurazione Debug, wrapper, assertion, watchdog, clock, stack, buffer e tempi invariati, senza patch SDK. Prima ripristinare il completo qualificato343/SDKVALID/hash/60s come previsto dal [piano](../docs/architecture/PROPOSED_SDK_SIZE_OPTIMIZATION.md); poi nuove build/gate e confronto per-core sul nuovo candidato. Non promettere il5% e non chiudere altri criteri per deduzione.

## Metodo e limiti

Letti cinque snapshot dei contatori RTOS e dei due task Idle, senza chiamare API del firmware né cambiarne sorgenti o configurazione. Indirizzi globali e layout TCB/List verificati sul vero ELF0.6.0; contatori32bit con sottrazione modulare e timestamp dello stesso clock ESP_TIMER. Le pause osservate sono34,5–41,1ms, circa0,34–0,41% delle finestre10s; possono essere attribuite ai task correnti. Non si applica una correzione arbitraria per sottrarle. Task senza affinità non vengono attribuiti per intuizione.

Debugger chiuso e normale riavvio SDK eseguito dopo la diagnosi per ripristinare le protezioni; slot0/seq5/VALID verificato. La misura funzionale600s precedente resta indipendente. Backup, RAM e log grezzi privati non sono pubblicati.

Riferimenti primari per il metodo: [ESP-IDF5.5.4, task e affinità SMP](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/system/freertos_idf.html), [ESP-IDF5.5.4, misure e ottimizzazione](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-guides/performance/speed.html). Le percentuali sopra sono misure di questa scheda, non benchmark dichiarati da Espressif.

## Candidato SDK Size: diagnosi, non qualificazione

Il candidato privato0.7.0 (SHA256`dd383107f935d5890fd6d38918663e9e83bc5c49595f09c421f818a546705856`,1302048byte) ha superato build e guardie dei quattro profili, configurazioni complete e protezioni, IRAM, wrapper ELF e trasferimento del payload su host normale/sanitizzato. La memoria statica board è diminuita di11308byte: questo non dimostra lo stesso guadagno di heap disponibile sul dispositivo.

La prima OTA fisica ha completato2544ACK,Begin37,540s eEnd25,119s e avviato0.7.0, ma il controllo di avvio sano si è fermato sul messaggio `task_wdt: esp_task_wdt_reset(707): task not found` a1271ms. **Tentativo fallito conservato; candidato non qualificato e default invariato.** Non è stato osservato in quel messaggio un timeout watchdog o provato un riavvio: «task non trovato» segnala una richiesta di servizio da un task non registrato e richiede diagnosi del chiamante. Il successivo normale riavvio USB ha risposto0.7.0/Safe4/righe libere/archivio515 invariato, senza riprodurre quel messaggio nel preambolo catturato; ciò non annulla il fallimento.

Una diagnosi RTOS separata con cinque snapshot/quattro finestre10s, usando indirizzi e layout verificati dall’esatto ELF0.7.0, ha misurato:

| Core | Solo progetto Size, SDK Debug | Progetto e SDK Size | Riduzione |
| --- | ---: | ---: | ---: |
|0 sistema |97,21% |95,59% |1,62punti |
|1 Runtime |42,07% |39,24% |2,83punti |

[Aggregati diagnostici](evidence/2026-12-18-core-cpu/sdk-size-unqualified-diagnostic.json). Stesso banco senza programma, matrice, peer CAN o radio; finestre diagnostiche separate, non WCET né confronto funzionale600s. Il beneficio osservato non risolve il consumo a riposo e non autorizza l’adozione del candidato. Dopo debugger eseguito normale riavvio SDK e verificato slot0/seq7/VALID; immagine attiva letta dalla flash con SHA esatto. SDKVALID dimostra la conferma boot, non la qualificazione delle funzioni.

La misura diagnostica continua è terminata:600,156s con301campioni, poi60,023s senzaFlow, nessun errore nel segmento e archivio515 invariato. CPU aggregata media68,9701%, minimo66%, massimo72%, mediana/p9569%; baseline73,9037% e Size-progetto71,0199%. Riduzione4,9336punti dalla baseline e2,0498punti dal solo progetto, ancora lontana dal5%. Il blocco di qualifica dovuto all’errore iniziale resta: questa continuità non sostituisce l’OTA sana fallita. Sensori interni osservati con qualitàGOOD e timestamp avanzanti su entrambi i topic, senza attestare precisione elettrica. Ripristino della baseline343 completato viaOTA:End11.126s,notifica di avvio e60s superati; immagine riletta dalla flash con SHA343f6ff347fc20cc31d76bdb07a21c279a6ba028945c77017451c93ef8d3673c,slot1/seq8/SDKVALID e ulteriori60s di stabilità verificati. Nuovi test risorse/OTA sana/rollback e programmi non risultano eseguiti. Nessun criterio originale viene chiuso. L’origine ipotizzata nel percorso SDK di rimozione dell’Idle dal watchdog rimane soltanto un’ipotesi finché non viene identificato il chiamante reale.

## Campionamento delle funzioni sulla baseline ripristinata

Dopo il ripristino verificato del completo343, eseguiti300campionamenti per core con intervalli casuali0,3–0,7s, durata171,399s, pause diagnostiche complessive1,735% della finestra. Letti PC, stato processore e nome del TCB corrente, senza chiamate API o modifiche al firmware; simboli risolti dall’esatto ELF della baseline. [Aggregati](evidence/2026-12-18-core-cpu/baseline-function-samples.json). Le quote dei campioni **non sono una nuova misura CPU né WCET**; in interrupt il TCB indica il contesto interrotto. Con300campioni, differenze di pochi campioni fra funzioni non consentono una graduatoria precisa.

Core0:113campioni nel contesto bus_i2c0,86Safety,57CAN,19Comm; nel driver SDK I²C ricorrono trasmissione/ricezione e preparazione comandi. Core1:159campioni Idle e141Runtime; fra i PC Runtime ricorrono row_manager, device_registry, scheduler, debug_control, io_access e generatori/misure, oltre a primitive SDK di sincronizzazione. Nessun programma utente è in esecuzione. Il costo appare distribuito fra servizi periodici e driver: non è dimostrato un unico ciclo anomalo da eliminare.

Lettura del codice coerente con queste osservazioni:Runtime continua a eseguire i round dei servizi e mantiene un’attesa massima1000µs anche a programma fermo; device_registry percorre richieste/servizi remoti, row_manager controlla16stati, CAN worker controlla gli slot ogni tick. Sono piste per ottimizzazioni mirate: non costituiscono autorizzazione a cambiare frequenze, stati, ownership o protezioni. Non omettere comandi, completamenti, timeout o controlli Safety per abbassare il numero CPU. Dopo la diagnosi eseguito normale riavvio SDK:baseline343 riletta e verificata,slot1/seq8/SDKVALID,60s di stabilità,programma fermo,righe libere e archivio515 invariato.
