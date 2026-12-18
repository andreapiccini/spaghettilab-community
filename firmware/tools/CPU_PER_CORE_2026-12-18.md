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
