# Core 0: scansione orologio CAN — 19 dicembre 2026

**Screening fisico da60 secondi favorevole:** Core0 65,48→62,19% (−3,29punti rispetto all’ultimo minuto del riferimento). La modifica è mantenuta come candidato provvisorio della sessione di banco. Nessun periodo o servizioCAN ridotto. [Piano approvato](../docs/architecture/PROPOSED_CORE0_CLOCK_SCAN_2026-12-19.md).

## Prova rapida e confronto

Stessa schedaB, UID30962499065124/MAC1c:29:04:c2:15:24, solaUSB, senza matrice, programmaEMPTY/Idle e16righe isolate. CPU240MHz, SDKconfig identico, osservatoreCPUON eCANOFF. Riferimento riusato dall’immagine531524f0/source9f2402e; ultimo minuto selezionato dai dati precedenti senza finestre parziali o interpolazione:59,071s effettivi nei contatori percore.

| Misura | Ultimo minuto riferimento | Nuovo candidato60s |
|---|---:|---:|
| Core0 occupato |65,4837%|62,1897%|
| Core1 occupato |41,8273%|38,0724%|

Contro l’intera campagna precedente (Core0 65,4238%), guadagno3,2341punti. TaskCANapp41,0562→37,7379% della capacità di un core. Core1 passa da41,7700% della campagna precedente a38,0724%; non è stato modificato né spostato il Runtime e non è stata isolata la causa di questa variazione. I contatori del kernel possono attribuire ISR al task interrotto: non assegnare i delta al solo tempo puro della funzione.

Misura60,035s,31Status,28finestre percore/58,770s, nessuna issue diagnostica attiva. Boot_count66 prima/dopo, archivioHAL_EMPTY invariato, righe isolate senza errori, nessun errorePower nel segmento. CPUcomplessivaStatus media50,4194%, intervallo49–51%; non attribuire questa percentuale al soloCore0. Segnale RAM del peggiore heap94,973564%, invariato; non è una misura dei byte liberi. Non è stato eseguito un ulteriore minuto senzaFlow. [Risultati e criterio](evidence/2026-12-19-core0-clock/comparison.json), [manifest](evidence/2026-12-19-core0-clock/profile-manifest.json).

## Modifica e risorse

Solo `middleware/can_bridge/clock_network.c`, sorgente f7a2bab. Sotto lo stesso bridge.lock, dopo le mutazioni rilevanti, il confronto dei16byte known/verified salta il loop125indirizzi soltanto se i registri coincidono. In quel caso nessun bit può risultare noto e non verificato; all/query_node restano i valori del percorso originale. Per qualsiasi differenza si conserva il loop circolare integro. Nessuna cache, struttura, API o nuovo stato. Conservati aggiornamento peer, censimento, lower_owner, guardie, epoch/fencing, timestamp, challenge, scadenze,31peer/125indirizzi, giroCAN1ms e pubblicazioni.

RAMstatica aggiuntiva0byte; frame can_clock_network_round96→112B (+16B entro32B approvati), nessun aumento degli stack allocati. Buildboard, controllo formato immagine eISRIRAM superati. [Audit](evidence/2026-12-19-core0-clock/build-audit.json).

## Immagine e stato del banco

Candidato diagnosticoON SHA256 **9db31c9ad39848cc16f07ffb104d99e709cb32bb60a396f0f3cdfe45a00c73cd**,1443248B. Un solo caricamento:125,542s totali inclusa finalizzazione; protezioni e timeoutOTA esistenti invariati. Identità e conferma di avvio osservate. ConnessioneUSB conservata fra caricamento e misura; riscaldamento/handshake separati dal minuto. Nessun backup o readback completo ripetuto e nessuna qualifica60s separata prima della misura.

**RiletturaSDK esatta rinviata al checkpoint finale**, per istruzione sul ciclo snello. Non chiamare questa prova readback esatto o nuova lettura del journalSDK. Il file531524f0 e il precedenteOFF164bb209 restano disponibili per recupero, con backup privato della campagna precedente. Non pubblicare dump4MiB. L’osservatore restaON soltanto nella sessione di banco, defaultdelprogettoOFF; rimuoverlo alla fine della sessione, senza doppio flash per ogni tentativo. Nessun processoUSB di prova rimasto attivo. [Stato](evidence/2026-12-19-core0-clock/bench-state.json).

## Controlli mirati dopo il beneficio

can_clock_core17casi ecan_clock_network40casi, tutti superati normalmente e conASan/UBSan:57perconfigurazione. Circa4,42s inclusa compilazione/configurazione. Verificano anche peer non rispondenti, censimento/nuove prove, lowerauthority, riavvio disallineato e isolamento delle vecchie epoche. Sono regressioni del codice, non una simulazione del risparmioCPU né nuova provaCAN fisica multi-scheda. [Comandi/esiti](evidence/2026-12-19-core0-clock/checks.json).

## Limiti e ripresa

È uno screening con riferimento storico dello stesso banco; il confronto60s e quello con la media600s superano entrambi il filtro di guadagno1punto. Non prova stabilità prolungata, carico utente, precisione clock o rete completa. Il requisito originaleCPU<5% resta aperto. L’obiettivo operativo proposto diCore0 sotto50% non è ancora raggiunto. Nessun altro cambio architetturale approvato implicitamente.

Proseguire con confronti60s, mantenendo configurazione e carico e riusando il riferimento pertinente. I problemi di riaccessoUSB/resetSDK e hotplugCAN restano separati e aperti; nessuna modificaSDK o diagnosi elettrica introdotta da questa prova. Questa nuova ottimizzazione si aggiunge alla scansione discovery precedentemente approvata, senza riscrivere il protocollo.
