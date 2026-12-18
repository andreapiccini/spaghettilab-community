# CPU per core: misure e criterio di valutazione

Il core 0 ospita i servizi di sistema; il core 1 ospita Runtime e i programmi utente. È previsto un carico fisso maggiore sul primo. Il task chiamato `system` è soltanto uno dei servizi del core 0: non rappresenta il suo intero consumo.

## Baseline ripristinata attuale:0.0.0/343

La versione di riferimento è nuovamente sulla scheda:immagine riletta conSHA256343f6ff347fc20cc31d76bdb07a21c279a6ba028945c77017451c93ef8d3673c,slot1/seq10/SDKVALID, normali resetSDK e60,222s stabili dopo la diagnosi. Non è la candidata copie vuote0.8.0, che non ha dimostrato beneficio.

| Core | Occupato medio | Libero medio |
| --- | ---: | ---: |
|0 sistema |98,92% |1,08% |
|1 Runtime/utente |46,47% |53,53% |

Quattro finestre diagnostiche di circa10s,Idle1, programmaEMPTY,240MHz,senzaFlow attivo,solaUSB,senzaU77/matrice/radio/peerCAN. Pause osservate fino0,41% circa della finestra; non WCET o garanzia di latenza. [Manifest della baseline](evidence/2026-12-18-empty-slot-copy/restored-baseline-core-ram.json). Non confrontare come differenza causale precisa questi contatori con finestre separate dei candidati.

Sul core0:I²C36,13%,Safety31,89%,CANaggregato15,99%,Comm7,18%,timerSDK4,79%,task`system`1,51%,LED0,93%,USB0,50%. Il carico fisso di sistema è il problema principale:anche rendendo ipoteticamente completamente libero il core1, con questo core0 resterebbe circa49,46% di CPU aggregata. Ottimizzare soltanto Runtime non può quindi raggiungere il criterio originale sotto5%. Questo calcolo non propone una nuova soglia né autorizza a ridurre periodi o protezioni.

SnapshotRAM separato:23607B interni liberi, inclusoRTC7788B;15819B nel sottoinsieme internoDMA/8bit. PSRAM105412B liberi. Blocco massimo secondo la metricaSDK7680B interno,7424B internoDMA/8bit,104448B PSRAM:il totale libero non è un unico blocco. I valori derivano da liste TLSF lette a core fermi, con lock allocator verificati liberi e contatori riconciliati; nessuna allocazione di prova o API target chiamata. Minimi delle regioni non necessariamente simultanei, picchi/leak e tutti i carichi ancora da qualificare. [Metodo e risultati completi](CPU_EMPTY_SLOT_COPY_2026-12-18.md).

## Misure precedenti dei candidati compilatore

| Immagine e configurazione | Core 0 occupato / libero | Core 1 occupato / libero | Stato |
| --- | --- | --- | --- |
| Privata 0.6.0, progetto Size e SDK Debug | 97,21% / 2,79% | 42,07% / 57,93% | Diagnosi; non adottata come default |
| Privata 0.7.0, progetto e SDK Size | 95,59% / 4,41% | 39,24% / 60,76% | Non qualificata: `task not found` nel servizio watchdog all'avvio OTA sano |

Il messaggio della 0.7.0 è `esp_task_wdt_reset: task not found`: non dimostra un timeout watchdog o un riavvio. Nella successiva diagnosi separata è stato osservatoIDLE1/Core1 come chiamante dello stesso errore; [trace e limiti](SDK_WDT_IDLE_CALLER_2026-12-18.md). Il primo evento storico resta distinto e non qualificato. Il successivo riavvio normale non annulla il fallimento della prima OTA.

Le percentuali sono riferite al singolo core. Sono quattro finestre diagnostiche di circa 10 secondi, senza programma utente, in Safe4, a 240 MHz, con sola USB, senza matrice, radio attiva o peer CAN. Non sono valori per core della baseline 0.0.0/immagine343: i suoi nuovi dati sono riportati nella sezione iniziale. Non confondere immagini, configurazioni o diversi assetti.

Fonti: [0.6.0, immagine e metodo](evidence/2026-12-18-core-cpu/size-project-sdk-debug.json), [0.7.0 non qualificata](evidence/2026-12-18-core-cpu/sdk-size-unqualified-diagnostic.json). Le finestre sono ottenute da contatori RTOS/Idle letti con debugger; nessuna API firmware invocata. Le pause diagnostiche della 0.6.0 sono circa 0,34–0,41% per finestra. Non attestano WCET, deadline o funzionamento sotto carico. Dopo la diagnosi sono stati eseguiti normali riavvii SDK; la scheda è stata ripristinata alla baseline343, non alla 0.7.0.

## Dove va il tempo

Sulla 0.6.0 il core 0 comprende: worker I²C circa 30,0%, Safety 26,7%, due task CAN aggregati 23,9%, Comm 9,6%, timer SDK 4,4%, task `system` 1,6%, LED 0,7%, USB 0,5%. Il core 1 è occupato soprattutto da Runtime, che continua a gestire servizi anche senza bytecode utente. Questi contatori attribuiscono tempo ai task: non misurano il costo di ogni funzione né provano un singolo ciclo anomalo.

## Quanto carico è accettabile?

Non esiste una percentuale universale da adottare come requisito. Il carico va giustificato con frequenza, costo CPU, picchi e scadenze dei servizi. Il bilancio originale del [ciclo Safety](../docs/architecture/reference/11_implementazione/contesti_esecuzione.md) prevede circa 250 µs per due letture INA226 ogni millisecondo, meno di 20 µs per le soglie, circa 200 µs per altra richiesta I²C e circa 500 µs di margine. Il tempo del bus **non equivale al tempo CPU**: durante I/O asincrono un task può attendere. I 20 µs equivalgono a meno del 2% di un core per il solo calcolo delle soglie, non per tutta Safety.

Il 98,92% osservato sulla baseline ripristinata lascia mediamente circa 11 µs liberi per millisecondo sul core 0, senza carichi aggiuntivi. È poco margine; non può essere accettato soltanto perché si tratta del core di sistema. Non dimostra da solo una scadenza mancata: questa richiede misure temporali sotto carico. Analogamente, circa 46,47% sul core 1 della baseline senza programma è costo del firmware di base da ridurre, non lavoro utile del programma utente.

La CPU di Status è la **media dei due core**: per esempio 100% sul core 0 e 0% sul core 1 danno 50% aggregato. Il criterio originale CTX-01/2 resta aggregato sotto il 5%; con core 1 vuoto richiederebbe core 0 sotto il 10%. Non sostituirlo con una nuova soglia implicita. Un diverso bilancio accettabile deve essere motivato da misure e confermato dall'utente, secondo le regole architetturali.

## Come proseguire

Registrare per ciascun confronto immagine/hash, configurazione, modalità, programma, frequenza, servizi e sottoscrizioni. Separare:

1. CPU aggregata senza debugger per 600 secondi più 60 secondi senza Flow;
2. diagnosi per core/task, con layout e simboli dell'ELF esatto;
3. deadline reali, Safety/freschezza, memoria/stack e carico massimo.

Non dedurre le percentuali per core dalla sola media. Non ridurre frequenze, protezioni, capacità o servizi per far scendere il numero. La prova delle copie degli slot remoti vuoti è conclusa senza beneficio CPU dimostrato e la candidata non è adottata. Il piano distinto a maschere rimane in attesa di conferma. Vedere il [piano di collaudo operativo](COLLAUDO_FUNZIONI.md). Nessun ticket o criterio fisico viene chiuso da questa nota.


## Confronto successivo della candidata0.8.0

La variante locale delle copie vuote non ha dimostrato beneficio:73,4950% sulla baseline contro74,0399% sulla candidata, stessoIdle1/programma vuoto/600s+60s. Non adottata. Diagnosi separata sulla0.8.0:core0circa99,03%,core1circa45,36%; non sono nuovi valori percore della baseline. Snapshot interno23531B liberi, inclusoRTC7788B; PSRAM105412B. Blocco massimo e qualificazione di tutti i carichi restano aperti. [Risultati completi, limiti e stato del ripristino](CPU_EMPTY_SLOT_COPY_2026-12-18.md). I dati delle0.6.0/0.7.0 rimangono storici e distinti.

## Bilancio verificato nel codice: prossima misura sul core 0

Analisi del 18 dicembre; nessuna modifica al firmware, alle frequenze o alle protezioni.
Il bilancio architetturale di 250 µs per le letture INA226 e 200 µs per altro I²C descrive il ciclo, non una quota CPU autorizzata. I 20 µs per le soglie, se eseguite una sola volta ogni millisecondo, corrispondono al 2% di un core. Il 31,89% del task Safety include altri percorsi e più risvegli: non è una misura del solo confronto delle soglie.

Percorso verificato sui sorgenti:

- `app/entry/contexts.c`, `round_safety`: dopo ogni elemento ricevuto dalla coda invoca i completamenti Safety/Power, `power_round` e l'intero `safety_supervisor_round`. Non filtra qui il giro completo per il solo timer.
- `middleware/power/power.c`: ciclo nominale 1000 µs, due registri INA226 separati, lettura della corrente concatenata alla conclusione della tensione; ogni trasferimento restituisce una completion. Freschezza massima 3000 µs. `power_on_completion` richiama già `power_round`; il successivo richiamo dal contesto trova normalmente la richiesta pending o il ciclo non ancora dovuto. Non è prova di un secondo trasferimento duplicato.
- `middleware/safety_supervisor/safety_supervisor.c`, `safety_round`: legge alimentazione e misura, acquisisce lock, valuta soglie e allarmi, pubblica eventuali cambiamenti e gestisce richieste. Questi passaggi avvengono anche quando una completion non produce ancora una nuova coppia V/I. Le valutazioni ripetute non fanno avanzare artificialmente il filtro di sovracorrente, che usa il timestamp del campione.
- `platform/esp32s3/hal_bus_esp32s3.c`: il chiamante accoda la richiesta; un worker distinto esegue il driver bloccante. Tempo trascorso sul bus e tempo CPU del worker devono essere misurati separatamente.

Non dedurre automaticamente 3000 giri/s dalla somma timer più due letture: accodamenti, errori, durata delle transazioni e pianificazione possono cambiare il numero. La prossima diagnosi deve distinguere numero e costo dei risvegli timer/completion, campioni nuovi/ripetuti e costo dei sottopercorsi Safety, con immagine/ELF esatti e overhead dichiarato. Una conta diagnostica non dimostra da sola il rispetto delle deadline.

Non saltare controlli su campione ripetuto e non raggruppare registri, cambiare driver, core, priorità o periodi senza un piano approvato. Le misure attuali giustificano la priorità di indagine, non ancora una modifica specifica né un nuovo limite CPU accettabile. Restano invariati il requisito aggregato originale sotto il 5% e i criteri fisici aperti.

Il [tentativo recorder ad alta frequenza](RECORDER_RING_FAILURE_2026-12-18.md) ha perso la comunicazione sotto carico ed è fallito; scheda recuperata con Stop/Delete dopo reset USB. Il picco aggregato osservato non fornisce nuove percentuali per core.

## Verifica ordinaria dopo il recupero USB

Stessa immagine343:600,320s+60,023s senza debugger,archivio516stabile e programmaEMPTY/righelibere. MediaCPUStatus aggregata73,9203%,301campioni,min68/max74;nessuna nuova misura percore e nessuna ottimizzazione. GuastoSafety50ms precedente conservato,causa operativa ancora non provata. [Prova e campioni](POST_DEBUG_CONTINUITY_2026-12-18.md).
