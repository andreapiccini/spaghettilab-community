# DEC-TIMER-INSTRUCTION-POLL — secondo screening

Delega timing21dicembre ancora valida, stesso obiettivo≤100µsextra richiesto
dall'utente. Registrato prima di cambiare opzioni o caricare. TIM-01/TIM-02,
VM-01 e SCH-01..04; D10 e safe boundary della VM restano validi.

Il candidato epoch-snapshot c05beb:32186misure60s, media48,905µs,
max631µs,3104oltre100µs (9,64%),1oltre500µs,0oltre800/1000,0anticipi.
Baseline0626:47,802µsmedio,930µsmax,11,31%oltre100. Segnale sulla coda,
non beneficio medio dimostrato e nessuna adozione definitiva.

Il codice normale controlla IRQ-pending ogni16istruzioni nel frammento ordinario.
Provare l'opzione esistente SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY=ON:
controllo dopo ogni istruzione completa quando esiste una scadenza attiva.
Non esegue bytecode inISR, non interrompe una syscall a metà e non cambia PC,
budget logicoD10, stack, ordine comandi, admission, timerarm, lead32µs o servizi.
Nessun nuovo stato/API/heap; mantenere snapshot precedente per separare i due
effetti. Contesti e priorità invariati. L'opzione resta defaultOFF, nessuna
modifica della preset qualificata finché il confronto non dimostra beneficio.

Ipotesi specifica: ridurre l'attesa fino al prossimo confine ordinario.
Non pretende di risolvere lock o preemptionSDK. Rischio: overhead per istruzione
e minore avanzamento del programma concorrente. Build stessa config/protezioni,
solo macro aggiuntivo; prova fisica60s stessa fixture, media/count/max e progresso
calcolo. Confrontare prima con c05beb, poi riferimento0626. Se non utile,
spegnere l'opzione e ripristinare il riferimento; nessuna soglia allargata.
Eventuale candidato utile richiede controlli mirati debug/sessioni/VM e non è
automaticamente la nuova immagine qualificata20/20.

Esito preflash: SDK build completato, comparatore interrompe sul budget stimato
IRAM128B: il delta effettivo è256B, non una soglia funzionale del timer.
L’estensione prevista è code-placement già autorizzato≤8KiB; aggiornato il
budget di questa prova a256B, senza ridurre stack/heap o cambiare protezioni.
RAM statica dati+8B come prima; verificare totale cluster≤8192B prima del flash.

Esito fisico: SCARTATO. 31477misure,mediaextra47,998µs,max1432µs,
3188oltre100µs,2oltre500,1oltre800/1000,0anticipi. Nessun beneficio medio
e un picco superiore al criterio precedente. Preset/default invariatiOFF;
non trasferire queste misure al normale qualificato0626. Dati conservati.
