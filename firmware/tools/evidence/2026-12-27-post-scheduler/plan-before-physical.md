# Picchi timer: fatti, verifiche e piano

## Metodo richiesto da Andrea

Prima accertare, poi pianificare, applicare una modifica mirata e confrontarla sulla scheda. Nessuna ipotesi diventa un fatto per il solo fatto che il codice sembra inefficiente. La delega timing include questo esperimento; soglie e funzioni restano invariate. Base sorgente9373d23, riferimento fisicoC20fe2cc4.

## Registro delle affermazioni

| Affermazione | Stato | Evidenza e limite |
|---|---|---|
| Il riferimento normale ha media7,490191µs e massimo59µs su75591attese | Misurata | Due finestre60s, report TIMER_ROW_READERS. Non garanzia su ogni carico |
| Gli otto eventi maggiori della nuova sonda attraversano Meter | Misurata | Traccia appaiata742ccff3:35686attese, massimo62. Sono gli otto maggiori, non tutti i2593oltre10 |
| Runtime controlla la scadenza prima e dopo meter_round, non fra i suoi quattro passaggi | Accertata nel codice e coerente con traccia | contexts.c e continuous.c. I passaggi sono capture,recorder,frequenza,stream |
| Negli otto eventi il callback anticipato arriva durante Meter e il programma diventa pronto dopo il giro | Misurata | Callback circa63–67µs prima della scadenza; pronto→clock5,35–5,58µs. Spiega l'attesa di fine giro osservata |
| Il recorder inattivo esamina comunque la coda tramite HAL | Accertata nel codice | recorder_round arriva a queue_receive quando non ha registrazione, risposta o download. Non dimostra da sola quantiµs costi |
| Quei16µs appartengono esclusivamente al controllo frequenza | NON dimostrata | La funzione inattiva ritorna subito; intervalli includono marcatoriFlash, cache, interrupt e chiamate. Non attribuire durata esclusiva |
| Il massimo normale59µs è lo stesso evento della sonda59µs | NON dimostrata | Immagini e finestre differenti. La sonda localizza una classe riprodotta, non ricostruisce il passato |
| Evitare il giro recorder inattivo riduce i picchi normali | Da verificare | EsperimentoR1 descritto sotto. Un risultato negativo resta tale |
| Tutti i picchi sono sotto10µs | Falsa nei dati attuali |2781oltre10 nel riferimento normale. Target aperto |

## Cause certe e causa ancora da isolare

Il percorso attuale è cooperativo all'interno di Meter: una scadenza non interrompe automaticamente il lavoro del giro per riprendere la VM. Nelle catture peggiori si supera la scadenza prima del controllo successivo. Questo è accertato. Il tempo dei singoli pezzi non è ancora attribuito esclusivamente a lock, cache o interrupt; la sonda stessa ha un costo. Non è provato che recorder da solo spieghi tutto il massimo.

## TODO ordinati

- [x] Conservare traccia originale, configurazione, sorgente e limiti della sonda.
- [x] Verificare che i checkpoint circondano Meter e non i suoi sottopassi.
- [x] Tracciare proprietà e ingresso dei comandi recorder: claim atomico prima della coda, wake dopo accodamento, claim mantenuto fino alla risposta; campi reply/download/subscribed di Runtime.
- [x] Ripristinare normaleC dopo sonda, confermare SDK e stato sicuro (boot717,guard10sPASS).
- [x] R1: prova causale del percorso recorder completamente inattivo, senza nuove cache o risorse.
- [x] Misurare60s senza sonda: media, massimo, quoteoltre10/40/80/100, anticipi, CPU aggregata e progressi compute con stessa fixture e radioREADY.
- [x] Beneficio ripetuto:17casi recorderUBSan e prova fisica16segnali/start/durata/download/suffisso/cursore/riuso passati. Due60s normali completati.
- [x] Nuova localizzazioneR2:8/8massimi nella fase Registry dopo turno VM; checkpoint assente prima di essa. Il massimo64 normale resta non ricostruito retroattivamente.
- [ ] Valutare capture inattivo, scansione stream e checkpoint fra sottopassi solo se le nuove evidenze li indicano; ciascuno è una variante distinta con piano aggiornato.

## Piano R1 — recorder senza lavoro

Moduli: middleware/meter/recorder.c, opzioneCMake e preset sperimentale. Nessuna nuova API, stato, task, lock, coda, frequenza, memoria allocata o formato. FlagSBB_EXPERIMENT_RECORDER_IDLE_GUARD defaultOFF, preset derivata da timer-row-readers-candidate.

Prima del lavoro esistente usare il predicato già disponibile meter_recorder_runtime_idle(). Esso è vero soltanto con lock inizializzato, active=0, commandClaimed=0, subscribed=0, reply.active=0 e downloadNONE. In tale stato i rami di servizio originari non hanno lavoro e la coda non ha richieste già ammesse. Se arriva un comando dopo il controllo, il produttore pubblica claim e sveglia Runtime: resta da servire nel giro successivo, come nel caso originario di arrivo dopo queue_receive vuoto. Un claim visibile prima dell'accodamento fa seguire il percorso originario; nessuna richiesta persa. Non introdurre letture non atomiche di campi condivisi.

Il predicato conserva pulizia di iscrizioni residue, risposte in backpressure e downloadDRAIN/SEND: in questi casi è falso. Il percorso attivo resta identico, preceduto dal solo controllo. Memoria statica aggiuntiva0B prevista, stack e immagine da verificare suELF; limiteIRAM8192B e protezioniSDK invariati. Nessun beneficio attestato prima della misura. Non promuovere a default né chiamare completa la qualifica generale.

## Criterio di decisione e ripristino

Confronto con C su medesimo carico. Un minuto è screening: un massimo più basso non prova da solo il limite worst-case. Conservare distribuzione, media, lavoro compute, CPU e integrità; se emerge perdita di lavoro, peggioramento sistematico o errore funzionale, non adottare. Ripristino esatto20fe2cc4 con confermaSDK e guard; mantenere patch del tentativo per riproducibilità. Eventuali ambiguità richiedono un'altra prova, non una conclusione certa.

## R1: primo esito, conclusione provvisoria

BINa6c54747, solo nuova opzione rispettoC, SDK identica, staticdelta0B, IRAM8007B invariata, frame recorder256B invariato e helperidle32B già esistente. Screening60s:38695attese/media7,146453/max64;794oltre10,140oltre20,8oltre40,1oltre60,zerooltre80/100/anticipi/crash. Compute38425,55/s,CPUaggregata89,849%.

ControC aggregata:media−0,344µs,eventioltre10 dal3,68%al2,05%,oltre40 circa10volte meno,compute+3,03%. Il massimo64 non dimostra un miglioramento del caso peggiore e non è localizzato. Non chiamare risolto il picco né attribuire64aMeter. Ripetizione necessaria prima della scelta e prove recorder attivo se il beneficio si conferma.

## R1: conferma e stato della decisione

Seconda60s:38719attese/media7,153103/max56/851oltre10. Insieme77414attese/media7,149779/max64;1645oltre10(2,12494%),12oltre40,1oltre60. C aveva154oltre40 in75591attese e nessunoltre60. CPU89,8868%aggregata contro90,0283% (differenza piccola, nessuna riduzione certa percore);compute38413,95/s contro37296,72/s(+2,9955%). Nessunanticipo/crash/oltre80 o100.

Il beneficio medio e di lavoro utile è ripetuto nel banco; il massimo resta non migliorato. R1 è conservata come candidata sperimentale, flagOFF nei default: NON promuovere come soluzione del massimo, né dichiarare tutte le funzioni qualificate.17casi recorderUBSan passati. Prova fisica61,1s su16reti:5241record contigui, valori/cursori coerenti, download completo e suffisso, cursore futuro rifiutato, riuso positivo. La frequenza nominale della fixture non è una frequenza misurata qualificata.

## Piano R2 — localizzare il residuo senza assegnargli una causa

Prima di un'altra correzione usare solo marcatori delle fasi Runtime,callback/pronto/clock già esistenti della sonda nativa, senza marcatori dentro Meter o I/O. Questo riduce l'intrusione rispetto alla prima traccia, non la annulla. RiferimentoR1a6c54747; diagnosticaOFF perdefault, collocazioni native invariate, dati≤4096B e IRAMselezionata≤8192B. Nessuna funzione tolta o frequenza modificata. Un minuto stessafixturefd32/radioREADY. Non confrontare la media diagnostica con quella normale come beneficio.

Congelare dopoStop/Delete,radioOFF; lettura debug limitata al report/identitàELF dopo la finestra, poi ripristino obbligatorioa6c54747 con confermaSDK e guard prima di altre prove. SeUSB non recupera, fermare le prove dipendenti documentando l'ultima immagine effettiva. Archivio patch e ritorno al checkpointR1. Classificare gli otto eventi maggiori, dichiarare timeline invalide e costo della sonda; decidere la prossima modifica solo dalla nuova localizzazione. Nessuna nuova API di produzione, noheap/task/chiavi/eFuse/bootloader/tag/main.

## R2: risultato e nuova causa accertata

La sonda solo-fasi b88e36d0 misura36908attese/media8,122196/max77;8massimi77,76,71,69,69,64,62,59 tutti con flagvalidi.123timeline invalide contate/conservate, nessununmatched. In tutti8 il callback arriva nel turno ordinarioVM (fase4), circa63–67µs prima della scadenza. Il turno termina dopo20–40µs, poi viene eseguito device_registry_round (fase2) senza checkpointintermedio: questa fase occupa73–101µs complessivi e46–63µs oltre la scadenza. Il pronto→clock resta5,35–5,64µs. Durate inclusiveIRQ/cache/marcatori, non costiCPUesclusivi.

Il codice conferma il controllo dopo Registry ma non fra scheduler_round e Registry. Questa specifica attesa evitabile è accertata nei nuovi eventi; non si afferma che spieghi ognioltre10 o ricostruisca il64normale. Le flagRegistryWorker eVMPublishWorker sonoOFF nella candidata: è il percorso diretto device_registry_round. Non attribuire i73–101µs al solo mutex o a un particolare controllo senzaulteriore traccia.

Il wrapper copiato conserva un'etichetta erronea observerOFF nel provenance grezzo; la sonda èON come attestano macro/BIN/report. Scope-clarification conservata, valori grezzi immutati, nessun confronto della media diagnostica come beneficio.

## Piano R3 — checkpoint dopo il turno ordinario

Inserire solo dopo scheduler_round,nel ramo !stopping,un runtime_deadline_checkpoint già esistente, prima di entrare nella seconda faseRegistry. Nessun servizio saltato, riordinamento fra servizi o numero di chiamateRegistry modificato. La VM temporizzata può ottenere precedenza nello stesso modo già previsto prima/dopo gli altri servizi; controlli stop,ammissione,epoch e budget del dispatcher restano quelli esistenti. Questa è una revisione dello scheduling autorizzata dalla delega temporale dell'utente, non una nuova logicaVM o un nuovo timer.

Filecontexts.c,CMakeLists.txt,presetderivataR1. FlagSBB_EXPERIMENT_POST_SCHEDULER_CHECKPOINT defaultOFF,richiede deadline timer eRuntimeR2. Nessun nuovo stato/API/task/heap/lock, RAMstatica0B prevista, frameinvariato atteso, nessuna nuova attesa oltre handoff64 già esistente. Rischi: costo delcheckpoint per giro, più riprese urgenti e più attesa perRegistry; misurareCPU/lavoro utile e non assumere un beneficio. Il dispatcher conserva il controllo dei comandi e della generazione prima di riprendere codice utente.

Confrontare60s senza sonda cona6R1,stessafixture/radioREADY eSDK;prima beneficiare timer/media/CPU/compute,poi regressioni schedulerRegistry/debug pertinenti e conferma fisica. Se non migliora o altera le funzioni,rollbacka6esatto. Nessuna promozione generale. Soglie e capacità invariate.

## Blocco fisico dopo R2

Ritornoa6: tutti2819chunk inviati,FirmwareEnd ha selezionato il trial,maHello dopo riavvio è scaduto; confermaSDK eidentitàavviata NON osservate. Owner155chiuso,guard12mai eseguito. Un solo resetdebug mirato è fallitoLIBUSB_ERROR_IO. Ultimaimmagine confermata prima delritorno:b88diagnostica;normalea6trasferita,selezionata,non verificata avviata. Non dichiarare watchdogripristinati. Serve ricollegamentoUSB5s,nuovoowner,identitàimmagine e ripristino normale confermato prima della provaR3. Localmente la sonda è archiviata e rimossa. R3 può essere preparata/compilata ma non attestata fisicamente finché il banco non recupera.
