# DEC-CORE1-IDLE-WAIT-PROBE-20261219 — esperimento di banco

Richiesta utente: limitare giri inutili oltre a rendere più veloce il lavoro; indagare perché Runtime si risveglia spesso. Delega CPU/RAM corrente valida. Piano antecedente al codice, ticket CTX-01/SCH-01/SCH-02/HAL-03; D83/D85, heartbeat e deadline da preservare nella futura soluzione. Nessuna modifica normativa produttiva selezionata da questo esperimento.

## Osservazione e ipotesi

`scheduler_wait_us` restituisce al massimo1000µs anche stopped/paused; HAL converte in tick, config1000Hz. Il wrapper richiama immediatamente il giro successivo. Non esiste un timer periodico Runtime separato. Nei campioni precedenti quasi tutti i ritorni della coda erano timeout, ma il conteggio era1/16: ora contare tutti. Durate lorde includono preemption/IRQ. Minor costo per giro può aumentare i giri/s, quindi serve confronto CPU reale.

## Perimetro temporaneo

Solo app/entry/contexts.c, flag nuovo defaultOFF `SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE` richiede CPU_PROFILE e RUNTIME_PROFILE; definizioni append-only F08F–F092 e CMake, nessuna API HAL/scheduler nuova. Codice produttivo OFF esattamente invariato. Nel banco vuoto/nessun programma/16righe isolate/nopeer/no carichi: quando attesa originale==1000µs, scheduler stopped, interpreter_count==0 e shutdown non richiesto, il selettore del banco consente2000µs. Ogni altro caso usa attesa originale. Non cambiare scheduler_wait_us/next_wake né frequenze Safety/CAN, tick, core, priorità, code o protezioni. Nessuna ottimizzazione Registry/Flow riapplicata.

Selettore Runtime-owned letto dal livello InternalBus10 una volta ogni64giri, fuori lock applicativi. WARNING=originale, INFO=esperimento. Max64byte statici soloON/0OFF; frame esistenti<=+32B, nuovi helper<=96B ed extra annidato<=128B, stack allocati invariati. Ogni circa2s loggare modalità/giri estesi, timeout/eventi ed eventi timer/wake/owner/altri, errori con sentinel invalidante. ID F08E storico non riutilizzato. Conteggi per tutti i giri, non estrapolazioni1/16. Controllare corrispondenza categorie e copertura24record/50s, boot/nessun overflow,32livelli ripristinati e0altriINFOBus soppressi.

## Prova e limiti

UnaOTA, stesso binario/boot:60s originale e60s attesa2ms. RUNTIME/COMM/CPU/RX sonde ON, CAN_PROFILE OFF;240MHz/configSDK identica. Registrare CPU percore, task, giri/s, attesa richiesta/effettiva, cause risvegli. Filtro beneficio Core1>1punto, media>=0,5 e peggioramentoCore0<=1punto; nessun reset, errore, archivio nuovo, riga non isolata o programma attivo. Ripristinare tabella e prodotto ordinario OFF2716 con conferma avvio al termine; dopo errore niente flash cieco, un controllo read-only nuovo e recupero esplicito se necessario.

Il guard non dimostra l'assenza di tutte le attività di manutenzione: **non selezionare né lasciare in produzione l'attesa2ms** soltanto perché il banco migliora. Se favorevole: completare audit dei servizi e dei produttori delle notifiche, deadline/pending/lost-wake/comandi/Stop/Start, quindi piano operativo e regressioni pertinenti prima dell'integrazione. Non usare il test vuoto come prova con applicativo o rete attiva. Le regressioni host non misurano il risparmio CPU. Clock160/DFS restano rinviati. Nessun criterio originale chiuso.

Precisazione prima del caricamento: il confronto deve essere armato dal banco osservando prima WARNING e poi INFO. Al boot INFO predefinito non abilita2000µs, così inizializzazione e isolamento usano il percorso originale. L’armamento resta privato e diagnostico, dentro il budget64byte.

Revisione del guard dopo la provaR3: scheduler_init inizializza stopped=0 anche con interpreter_count=0; quindi enabled non significa programma presente. Il testR3 non ha esteso attese e il validatore lo ha rifiutato, nessun confronto1/2ms attestato. Per il banco R4 rimuovere soltanto il requisito !scheduler_execution_enabled, conservando count==0, attesa originale1000, shutdown assente e armamento esplicito. Firmware produttivo e scheduler invariati. Conservare il fallimento R3, non reinterpretarlo come beneficio.
