# DEC-DEADLINE-OUTLIER-TRACE-20261221 — sonda proposta

**Approvata il21dicembre2026:** dopo la richiesta esplicita di conferma al piano e il chiarimento dei risultati, l’utente conferma «ok puoi prosegure per risolverlo?». Implementare prima la fase1; fase2 solo se inconclusiva. L’utente richiede di continuare suR1 e risolvere gli outlier, valutando anche piccoli cambi architetturali. La specializzazione localeVM è indipendente e già confrontata; questa proposta aggiunge contratti diagnostici condivisi, non modifica ancora lo scheduling.

## Dati e obiettivo

Specializzazione dei cicli con politica costante:37050,70iter/s contro33950,21diR1B,+9,13%, ma ancora−14,63%contro il riferimento. Limiti1000/64istruzioni, API, stati, timer, proprietà e protezioni invariati. Nuovo caso1ms fino2517µs nel tempo fra lettureVM.

Prova aggiuntiva stessa immagine/boot216 con argomento assoluto diwait_until noto:1000campioni relativi daora e1000periodici1ms, entrambi con calcolo. Relativo:ultima lettura prima del syscall−997…−980µs dalla scadenza;4/1000riprese oltre1ms,max1411µs dopo la scadenza. La lettura precede ancora alcune istruzioni: non prova che l’interno del syscall sia iniziato in tempo e non attribuisce da sola il ritardo a un servizio. Periodico:109/1000chiamate già in ritardo all’ultima lettura prima del syscall,6riprese oltre1ms,max1373µs. Nessuna ripresa anticipata. Risolvere senza scartare casi o aumentare tolleranze.

## Prima fase: attese sui blocchi condivisi e interrupt

Nuovo flag sperimentale defaultOFF, richiedeR1ON e tutti gli altri profilatoriOFF. Nessun nuovo task, coda, timer o protocollo. Misurare solo le chiamatehal_lock eseguite sucore1 durante un allarme breve imminente/pending, senza cambiare la funzione del mutex:

- Timestamp subito prima e dopo l’attuale xSemaphoreTake. Contatori limitati e singolo evento peggiore con durata, inizio/fine, handle del mutex e indirizzo di ritorno del chiamante. Il simbolo si risolve offline dall’ELF esatto; nessuna chiamata a funzioni del firmware dal debugger.
- Nel callbackGPTimer esistente, solo timestamp low32bit atomico. Nel peggior evento salvare ultimoIRQ osservato prima/dopo l’attesa. Non assumere che sia la stessa generazione dell’allarme senza evidenza: marcare la correlazione non certa.
- Profili solo sucore1; nessuna mutazione di contestiVM o completamenti. Raccogliere anche un eventuale tempo di attesa nullo: non attribuire all’IRQ ciò che non è misurato.
- Escludere attese di startup/lifecycle senza allarme breve: classificare l’allarme alla prima armatura, non soltanto guardando quando manca poco alla scadenza di un timer lungo. Dichiarare la copertura; se il massimo cade fuori dai campioni di prova, l’associazione resta inconclusiva.

Usare massimo96B nuovi in questa fase. Nessun anello, istogramma o logging dentroISR/lock; dopo la presa aggiornamento scalare breve, costo da quantificare. Se l’attesa massima è lunga e temporalmente sovrapposta al ritardo misurato, si può localizzare il punto di blocco; la causa di un mutex lento richiede ulteriore revisione del suo proprietario, non rimozione del lock.

## Seconda fase, solo se la prima non spiega gli outlier

Lo stesso piano autorizzerebbe una sonda mirata sul protothread0 di banco per scadenza effettiva, armamento, passaggioReady e prima istruzione dopo ilwait; annotare faseRuntime attiva e datoIRQ disponibile. Timestamp della scadenza da sleep_until/wake_us autorevole, non dalla prima pubblicazione. Supportare wait_us/ms ewait_until del programma di misura, senza cambiare la capacità32contesti. Invalidare campioni interrotti suStop/Unload/cambio programma, non collegarli a un nuovo programma. Solo un campione corrente, contatori e singolo evento peggiore, **totale aggiuntivo massimo160B**, sostituendo/compattando dati della prima fase, non aggiungendo160a96.

Runtime resta unico scrittore degli statiVM e della parte principale della sonda; ISR solo scalaratomici32bit. Dati non coerenti,IRQvecchi,wrap o campioni incompleti vanno marcati invalidi, mai interpolati. La faseRuntime include lock,IRQ e preemption: non è CPU esclusiva e non prova da sola una colpa del servizio etichettato.

## Gate e misurazione del costo

Stessa immagine/boot e programma sotto calcolo:30sOFF+30sON, totale60s attivi per fase. Riutilizzare WARN/INFO della sorgenteGenerator7 tramite i controlli diagnostici esistenti: nel banco generatore inattivo e revisione del codice vede solo logERROR per quel modulo, che restano abilitati. Non usare una sorgente radio inesistente né il livello condiviso31; non sopprimere log funzionali per ottenere un vantaggio.

Il controllo del livello può inoltrare solo una richiesta atomica alHAL; dati e reset dei contatori si applicano dal contestoRuntime, non dalComm mentre è in corso un campione. Nessuna dipendenzaHALversomiddleware. L’abilitazione richiede la sequenzaOFF→ON esplicita, niente cattura automatica alboot. Riesaminare i percorsi singoli/bulk dei livelli prima del codice. Se si usa invece lettura del gate daRuntime, misurare anche il costo del relativo lock e identificarlo come sonda, non causa di produzione.

Il programma di prova pubblica anche il timestamp effettivo della prima lettura dopo ilwait, oltre al delta rispetto al valore assoluto richiesto: permette di ricostruire la scadenza e confrontarla con gli intervalli del profilo. Nessuna nuovaISA o APIFlow; solo programma di banco con pubblicazioni esistenti. Conservare tutti i1000campioni e contatori/record della sonda. SnapshotGDB soltanto DOPOStop/Delete e fuori dalle finestre, core sempre ripresi. Non dichiarare1ms superato da una sondaON; costo fisso compilato e costo dinamico sono distinti.

## Contratti, file, budget e invarianti

Questa proposta richiede conferma perché aggiunge stato diagnostico condiviso e punti di osservazione fraHAL,diagnostics ed eventualmenteVM/entry. Non autorizza a separareVM/manutenzione, alzare priorità, introdurre busywait, cambiareD10/D12/C1/D85 o modificare la tolleranza±1ms. Nessuna nuova architettura operativa o azione utente nell’ISR.

Prima fase:hal_platform_services_esp32s3.c ehal_deadline_esp32s3.c,backendSIM, guardieCMake e hook del controllo dei livelli indiagnostics. Eventuale seconda fase:svc_time.c/interpreter/scheduler/contexts per soli hook;hal_platform_services.h per i relativi contratti scalari. Nessuna modificaSDK, nuovi recordlog, schemaFlow,ISA, partizioni o pinout.

Tetto totale rispetto25d53: dati statici≤512B (R1attuale312+sonda≤160), heapiniziale≤4096B comeR1 senza nuovi oggetti, frame≤+256B e testo aggiuntivo≤24KiB. Mostrare codiceIRAM separatamente. Se un limite non passa, fermarsi prima delflash senza ampliarlo. Clock240MHz, SDK/protezioni, watchdog/assertion, Safety/Power/timeout, capacità, timer e priorità invariati. Nessuna promessa durante flash/cache temporaneamente sospesi, nessuna protezione disabilitata per evitare ritardi.

Regressioni mirate su gateOFF, campioni unici/coerenti,StatsOverflow,wrap32, cancellazioni,IRQnon correlati, PC/risultati/stato invariati; buildSDK/config/compiler/IRAM/frame/budget prima dell’OTA. Sono controlli di correttezza, non prova fisica. BancoB solaUSB: immagine confermata,60sOFF/ON senza debugger, snapshot separato, confronto costo e localizzazione dei casi oltre1ms. Se osservatori alterano il fenomeno o il dato non si correla, dichiarare limite e rivedere il metodo.

## Ripristino e decisione successiva

Ripristino25d53 esatta, confermaSDK,60s+funzionali/StopDelete, righe isolate e livelli ripristinati; USB chiusa. Nessun dumpRAM/NVS/flash pubblicato. Conservare fallimenti e hash. Nessun tag/main o criterio originale chiuso. L’eventuale intervento funzionale sostenuto dai dati avrà il proprio piano se cambia architettura; non è approvato da questa sola misura.

Dettaglio fase1: «allarme breve» classificato alla nuova armatura con scadenza positiva entro2000µs; la classificazione resta fino al ritiro, anche dopoIRQ. Conteggi limitati e invalidazione su overflow/intervalli ambigui≥2^31µs. Il gate atomico conserva la sequenzaOFF→ON anche fra due giriRuntime; gli snapshot dei contatori si prendono a core fermi fuori dalle finestre.

Esito fase1: [rapporto fisico](../../tools/evidence/2026-12-21-deadline-outlier-trace/README.md), intervallo1398µs attorno al lock del supervisore sulla scadenza del campione tardivo. Non esclude descheduling. Fase2 non implementata; nuovo piano funzionaleDEC-HEALTH-STOP-ATOMIC approvato separatamente dall’utente. Ripristino intermedio25d53/SDK/boot220/60s+funzionali,USB mantenuta per la prova successiva autorizzata.
