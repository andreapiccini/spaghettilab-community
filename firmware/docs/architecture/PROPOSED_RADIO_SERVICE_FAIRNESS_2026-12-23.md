# DEC-RADIO-SERVICE-FAIRNESS-20261223 — esperimento approvato

## Problema e requisito

RAD-02/03/04, CTX-01 e HLT-01: una sola scheda deve consentire Wi-Fi e Bluetooth attivi insieme senza perdere vitalità dei servizi o protezioni. Sul binario0cbf2494, connessione BLE con Wi-FiSTA attivo provoca due riavvii watchdog ordinari, più una riproduzione diagnostica. BLE da solo e dati TCP con BLE acceso passano60s. Nessuna modifica firmware eseguita per questi test. Il comando utente «cerca di capire il motivo del fallimento così risolviamo» autorizza l'indagine; questo documento richiede la conferma specifica del cambio di priorità secondo AGENTS.md.

## Dati e ipotesi verificabile

La variante congelata ha `SBB_RUNTIME_SERVICE_CORE=0`, `SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT=OFF`: Service sulCore0 a priorità2; Runtime sulCore1 a priorità1. Comm/CAN/System e worker Wi-Fi/BLE/hostBLE applicativi sono a3; Safety5 e I2C4. Non confondere il nome PART_RUNTIME del record con un blocco del programma utente: il sottoservizio è mappato allo stesso identificativo persistente.

Watchpoint hardware sul campo della causa Health, senza patch al binario: al punto di intervento ServiceTCB è nella ready-list di priorità2, senza evento/coda in attesa; età rispetto all'ultimo heartbeatSystem **501912us**. RuntimeCore1 risulta aggiornato **691us** prima di System. Prima della prova Service era normalmente in attesa di coda, età3945us. Questi dati indicano starvation del servizio sotto i task di radio, da confermare causalmente con il confronto2→3; non dimostrano che ogni microsecondo dei501912sia stato trascorso in ready-list.

Le pause debugger sono43ms all'armamento e47ms sul fault; la cattura non è un benchmark e non qualifica timing. Due fallimenti identici sono avvenuti prima senza debugger. Il watchpoint può fermare prima dello store (campo letto0): dopo la ripresa, l'archivio registra0x0d04/detail1 e isolamento confermato, coerente con i due fallimenti precedenti. Watchpoint rimosso e core ripresi, niente scritture a memoria applicativa, chiamate SDK, chiavi o protezioni.

## Modifica proposta

Solo priorità del taskService **2→3**, stessoCore0, stesso corpo,4096B di stack, code e budget invariati. Nuovo flag sperimentale defaultOFF `SBB_EXPERIMENT_RADIO_SERVICE_FAIRNESS`, ammesso soltanto con RuntimeR2, ServiceCore0 e CORE1_SERVICE_PREEMPT OFF. Nell'altro profilo resta il comportamento originale. Il cambio rende Service pari a Comm/CAN/System/radio applicative; Safety5/I2C4 conservano precedenza. Non cambiare affinità, Runtime, rate, frequenze, stack, buffer, SDK, BLE security/pairing, autorità/trasporti, watchdog500ms o soglie95%/Power.

File: `CMakeLists.txt`, solo argomento della creazione Service in `app/entry/contexts.c`, piano e verifiche. Nessun formato persistente o ID wire, API o funzione nuova. Nessuna migrazione; flagOFF ripristina la pianificazione originale. Nessuna nuova riserva RAM prevista; controllare linker e memoria fisica, non promettere zero sulla sola ipotesi.

## Alternative

Spostare Service alCore1 può interferire con i timer/VM e non è il primo tentativo. Cambiare priorità di SDK/radio amplia lo scope. Allungare watchdog o fabbricare heartbeat da altri task nasconderebbe il difetto ed è escluso. Ridurre funzioni/rate, usare una sola radio come soluzione definitiva o cancellare associazioni non fa parte di questo piano. Sono ammessi solo confronti di controllo già registrati.

## Verifiche e decisione

1. Congelare0cbf di riferimento, controlli immagine/flag/SDK e priorità reale del candidato; un solo caricamento, nessuna eFuse/erase di impostazioni. Stesso banco: USB nativa, nessun dispositivo esterno.
2. Prima una finestra di normale esecuzioneVM senza GPIO di almeno60s, con radioOFF: la politica esistente può recuperare naturalmente il contatore crash; registrare prima/dopo, senza azzeramento manuale. Unire a questa fase la prova timer del punto4. Poi BLE da solo, quindi entrambe radio e connessione GATT autenticata60s con PIN comunicato **prima** della richiesta; TCP con entrambe60s, più riconnessioni. Stessi limiti e singolo controllore Flow. Conservare fallimenti e archivi, non confrontare i dati come throughput garantito.
3. Ripetere ADC1+TCP60s e dieci misureADC2 con entrambe accese. Il vecchio fault0x0301 del sensore INA226 è un problema distinto da rivedere: il cambio di priorità non lo dichiara risolto a priori. ADC2DMA continua a essere rifiutato, nessun forceSDK.
4. Timer1ms60s con stessa fixture: riferimento0cbf33785campioni/media41,157us/max354us,0anticipi/oltre+1ms. Memoria/CPU misurate e funzionalità sensibili; solo dopo beneficio, regressioni RuntimeServices/health e integrazione pertinente.
5. Mantenere l'esperimento soltanto con beneficio fisico e nessuna regressione su protezioni, capacità e timer. Se fallisce, ripristinare0cbf (immagine congelata, stesso protocollo) o flagOFF, conservando archivi; serve nuovo piano per ulteriori cambi architetturali.

Stabilità prolungata, carichi combinati, OTA e criteri radio restano aperti fino alle prove. Non tag/release da un minuto. Board finale della diagnosi: boot428, contatore2, VMIdle,16righe isolate, radioOFF. Non eseguire altri tentativi ciechi che portino al terzo crash/Safe; non azzerare contatori o archivi per promuovere un test. OwnerUSB93 resta aperto per ripresa, senza altri test accodati.

## Approvazione

Andrea conferma «ok procedi» il23dicembre2026 dopo la proposta concreta2→3 sullo stessoCore0 con limiti invariati. Approvati implementazione isolata sottoflagOFF per default, caricamento e confronto fisico descritti sopra. Nessun consenso implicito ad altri cambi di priorità, core, protezioni o al problemaPower.
