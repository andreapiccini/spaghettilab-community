# DEC-DEADLINE-TIMER-PRIORITY-R1-20261221

Stato: obiettivo di cambiamento architetturale richiesto dall’utente («facciamo questo cambio di architettura e proviamolo»). **R1 APPROVATA** il21dicembre2026 («ok proedi e proviamolo»). Implementazione e prova richieste, con particolare attenzione a1µs e1ms; aggiungere100µs senza cambiare i criteri. Nessun risultato o precisione ancora attestati.

## Obiettivo e vincolo emerso

Un unico gestore delle scadenze esistenti dei protothread per wait_us, wait_ms, wait_until e risvegli/timeout già previsti. Timer hardware sulla prossima scadenza; alla scadenza rendere pronti i programmi e dar loro precedenza senza aspettare tutti i servizi del giro. Non aggiungere qui API per eseguire funzioni C arbitrarie, nuovi task utente o nuovi formati Flow/ISA.

Oggi svc_time.c registra wake_us nel contestoVM; scheduler.c controlla i tempi all’inizio del giro. hal_queue_receive arrotonda le attese positive al tickRTOS. Scheduler e manutenzione condividono Runtime, e C1 assegna loro dati a un solo proprietario. Un timer può interrompere l’attesa RTOS, ma non può rendere sicuro eseguireVM dentro un servizio sospeso che possiede lock o sta modificando gli stessi dati.

Separare VM e manutenzione in task concorrenti richiederebbe ulteriori contratti su syscall, debug, cambio programma e durata dei puntatori. **R1 mantiene invece Runtime come unico proprietario**, con precedenza nei punti sicuri. Non equivale a preemption arbitraria del servizio in corso. La conferma serve perché questa variante differisce dalla separazione dei task discussa.

## Prima variante da realizzare

1. Un GPTimer dedicato con risoluzione1MHz, senza modificare il clock globale hal_time_us né i timer periodici Safety/System. Allarme one-shot, nessun tick hardware ogniµs. La tabella autorevole resta nei32contestiVM (MAX_PROTOTHREADS attuale): scansione limitata per scegliere la prossima scadenza, non una seconda copia di tutte le macchine a stati.
2. ISR e gestione del timer sul core1, per non aggiungere interrupt controllabili dal programma sul coreSafety. Inizializzazione prima dei programmi, usando il servizioIPC già fornito dall’SDK per registrare il driver sul core1; non creare nuovi taskIPC. Se questo non è ottenibile con l’SDK/configurazione attuali, fermare il tentativo prima delflash e rivedere il piano.
3. ISR minima: flag atomico persistente e notifica alla codaRuntime già esistente. NessunaVM, scansione dei contesti, callback utente, mutex applicativo, allocazione o log nell’ISR. Coda piena non deve perdere la scadenza: la coda è già pronta e il flag resta impostato. Il driver restituisce correttamente la richiesta di rischedulazione prevista dall’SDK; non aggiungere yield duplicati.
4. Runtime riprende dalla coda e controlla le scadenze prima del normale lavoro. Aggiungere controlli fra servizi e fra istruzioniVM sicure, mai durante una syscall, lock o aggiornamento parziale di dati. Quando l’allarme è armato, percorsoVM temporizzato che consulta il flag al massimo ogni64istruzioni; senza scadenze, conservare il percorso ordinario senza controlli aggiuntivi per istruzione. Niente lettura dell’orologio a ogni istruzione.
5. A un punto sicuro, eseguire prima un protothread temporizzato effettivamente scaduto, verificato con hal_time_us. Breve turno prioritario massimo64istruzioni e massimo un turno prioritario per checkpoint; proseguire poi con il servizio seguente. Massimo7checkpoint prioritari per passaggio di manutenzione: ingresso e fra/alla fine dei6servizi successivi allo scheduler. D10 resta1000istruzioni per turno ordinario: non ridurlo globalmente. Questo cambia l’arbitraggio e può introdurre turni aggiuntivi, da misurare per throughput e fairness; non è una promessa di tempo massimo di una syscall.
6. Se scadono più programmi, selezionare la scadenza effettiva più vecchia, con rotazione fra pari; conservare il giro ordinario round-robin per gli altri pronti. Impedire che scadenze ripetute o wait_us(0) saltino indefinitamente la manutenzione. Le istruzioni già eseguite non vengono ripetute e la ripresa conserva PC, stack ed errori.
7. Riarmare dopo modifiche pertinenti delle attese e quando cambia la prossima scadenza; cancellare/invalidare suStop/Delete/swap/rollback/pausa globale/configuration hold e ripristinare coerentemente suResume/Start. Nessun puntatoreVM nell’ISR. Una notifica vecchia può causare un controllo innocuo, mai riattivare un programma ritirato.

Gli allarmi sono avvisi, non autorizzazioni ad anticipare: riconciliare il contatoreGPTimer con il tempo monotonoHAL a ogni armamento senza cambiare l’origine degli orologi. Una scadenza già passata viene trattata subito daRuntime, senza programmare un confronto hardware nel passato. Qualsiasi anticipo dell’interrupt dovuto al campionamento dei due contatori deve essere ricontrollato e riarmato; nessun programma riparte prima della sua scadenza.

## Compatibilità e sicurezza

Ticket: VM-05, VM-07, SCH-01..04, CTX-01, HAL-03/HAL-12 e regressioni DBG/PRG/IO/MEAS. Revisione esplicita di D11/arbitraggio e integrazione delle attese con C1/C2; D10,D12,D66,D83,D84,D85,D86 conservati nei loro limiti e finalità. Documentare nei capitoli correnti, senza riscrivere la baseline reference/.

I comandiStop/Pause/Swap e gli altri comandiD85 vengono controllati prima del dispatch prioritario e ai confini dei turni. Conservare guardie di shutdown, configurazione, isolamento righe, debug e proprietà dei risultati; niente esecuzione utente dall’ISR. Timeout delle operazioni mantengono cancellazione e completamenti correlati esistenti, con particolare attenzione all’ordine risposta/scadenza. Nessun anticipo o rinvio delle soglie di sicurezza, dei refreshPower10Hz o della verifica del cambio tensione entro10ms.

Nessuna nuova attesa attiva/busy-wait, migrazione di servizi sucore0, cambi a priorità/task/clock240MHz/SDK/asserzioni/watchdog/protezioni/partizioni/pin/ISA/servizi pubbliciFlow inR1. Una chiamata di1µs resta ammessa ma non garantisce ripartenza entro±1µs: la latenza residua include ISR/rischedulazione, servizio o syscall corrente e punto sicuroVM. Segnali elettrici precisi rimangono compito delle periferiche dedicate. Le azioni già in corso e gli eventi simultanei devono essere misurati, non nascosti nella tolleranza.

## Risorse e file

Budget complessivo aggiuntivo contro riferimento25d53: RAMstatica≤512B, heap interno di inizializzazione≤4096B inclusi driver/interrupt/gruppo/overheadSDK, nessuna nuova allocazione nel funzionamento a regime; nessun task, stack allocato o coda aggiuntivi. Incremento frame≤256B per funzione interessata e nuove funzioni≤256B salvo driverSDK già verificati separatamente; testo aggiuntivo≤24KiB e immagine nello slot1536KiB. Contare le risorse reali dell’SDK, non soltanto il nostro handle. Stime da verificare prima delflash e sul dispositivo, non consumi già attestati. Se un limite non passa, fermarsi senza allargarlo tacitamente.

File previsti: hal/platform_services/include/hal_platform_services.h (contratto one-shot/flag), nuovo platform/esp32s3/hal_deadline_esp32s3.c e corrispondente backendSIM, CMake della piattaforma; app/scheduler scheduler.c/header per scelta e dispatch scaduti; app/interpreter interpreter.c/turn_loop.inc/header per interruzione sicura e turno prioritario limitato, svc_time.c solo se necessario all’invalidazione; app/entry/contexts.c per punti sicuri/armamento. Rivedere chiamanti debug, IRQ e lifecycleprogrammi per integrare l’invalidazione senza introdurre scrittori concorrenti. Nessuna modificaSDK.

Prova iniziale tramite opzione di build sperimentale defaultOFF, ramo di lavoro attuale e baseline ripristinabile. Attivazione non costituisce promozione inmain o autorizzazione al tagv1. Non includere la precedente maschera registro o timed-R2 non adottate: isolare l’effetto del nuovo meccanismo.

Errori di inizializzazione devono lasciare uscite sicure e passare dal percorso di errore esistente prima dell’ammissione dei programmi. Errori di armamento durante la prova sono errori del tentativo: segnalarli, arrestare il collaudo e ripristinare il riferimento. Non dichiarare precisione ottenuta da un fallback al polling; non disabilitare protezioni per fare funzionare il timer.

## Verifiche e ripristino

Prima del banco: regressioni mirate su confini delle scadenze, nessuna ripresa anticipata,0µs/tempi passati, wrap32bit e tempo64bit, allarmi obsoleti, più scadenze, saturazione coda, errore driver, continuità delPC e dei risultati, debug/Stop/Pause/Resume/Swap/rollback e timeout; buildSDK/profilo/config/IRAM/immagine/budget, callgraphISR senza operazioni non sicure. Questi controlli proteggono la scheda; non sono prova di precisione reale.

Banco iniziale: solaB/USB, identificazione e sessione persistente, unaOTA candidata con confermaSDK. Confronti rapidi60s, stessi carichi e sonde: timer-only, timer+calcolo concorrente, più protothread in scadenza e transizioniStop/Resume. OriginaleVM07 breve100eventi prima di estendere a60s. Provare richieste1/10/100µs e1/10/100ms: raccogliere tempo richiesto, latenza scadenza→prima istruzione, minimo/mediana/p95/p99/massimo, eventi persi/anticipati,throughputCPU/RAM/giri ed eventuali errori. Non inventare stime±1µs. Orologio/softwareMCU misura risoluzione e costo del percorso; precisione fisica aiµs da confermare separatamente con acquisizione esterna quando disponibile.

Misurare anche avanzamento dei servizi e verificaPower/righe, fairness degli altri programmi, stack e heap senza debugger durante i tempi. Nessuna nuova qualifica CAN/periferiche o worstcase implicita dal banco vuoto. Se il meccanismo non migliora i ritardi o degrada funzioni/protezioni, ritirarlo; quantificare qualsiasi perdita di throughput, non accettarla tacitamente come compromesso.

A fine tentativo: ripristino esatto25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91, confermaSDK,60s finali e prova funzionale/StopDelete, righe isolate e livelli ripristinati; chiudere la portaUSB. Conservare tentativi falliti, hash, log e stato dei ticket originali. SeUSB non risponde, fermare il trasferimento e identificare lo stato prima di ritentare.

Precisazione pre-implementazione: interpreter.h definisce MAX_PROTOTHREADS32, non16come inizialmente descritto. Preservare32contesti, inclusi quelli driver; stesso budget512B e nessuna riduzione della capacità esistente.

## Esito e priorità aggiornata

R1 implementata/provata suB. PrimaA e secondaB (solo cancellazione inattiva
senza chiamataSDK ripetuta) hanno completato60sattivi a immagine,30solo+30
con calcolo,1000campioni per richiesta/condizione. B:mediane sotto carico
261µs perwait_us1,306,5µs per100,1336,5µs per1000,1329µs perwait_ms1.
Massimo2283µs sulwait_us1000,quindi ritardo aggiuntivo1283µs: non soddisfa
una garanzia universale1ms. VM07breve100/100entro±1ms,max750µs,non600.
Costo calcolo−21,77%,non accettato tacitamente. Budget misurato:312Bdata/BSS,
7312Btesto di cui316IRAM; delta nettoheap248B,IRQcore1,watermarkRuntime13256B.
Riferimento25d53 confermato/ripristinato boot210,60s+funzionali passati,USB
chiusa. Esperimento defaultOFF,non promosso. [Rapporto](../../tools/evidence/2026-12-21-deadline-r1/README.md).

L’utente sceglie di concentrarsi ora sul millisecondo e mantenere aperta
l’evoluzioneµs. [Contratti da preservare](DEADLINE_SCHEDULING.md),
[seguito](../backlog/TIMING_CONSOLIDATION.md). Nessuna nuova tolleranza approvata.
