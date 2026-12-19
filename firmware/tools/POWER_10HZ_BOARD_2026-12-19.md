# Prova fisica: alimentazione e Safety a10Hz —19 dicembre2026

## Risultato

La CPU complessiva media scende da **73.90% a 61.25%**: **12.65 punti percentuali**, circa **17.1% del carico precedente**. Sono medie dei due core, non il carico del solo core0. Non esiste ancora una ripartizione aggiornata per core o task. Il consumo resta alto; il requisito originale sotto5% e la qualificazione completa rimangono aperti.

Entrambe le immagini: programmaEMPTY/fermo,16righe libere/isolate, solaUSB, U77/CH446 assente, nessun carico/peer/sensore esterno o debugger.301Status ogni2s; un soloHello per segmento, nessuna riconnessione automatica. Baseline 600.308075s+60.027841s senzaFlow; candidato 600.082740s+60.021018s senzaFlow. Nessun reset/nuovo archivio: generazione516 e contenuto invariati. Nuovo firmware min60/max69%, baseline min73/max74%. Conservati i valori iniziali e tutti i301campioni, senza tagliare picchi.

Dati: [baseline](evidence/2026-12-19-power-10hz/baseline.json), [candidato](evidence/2026-12-19-power-10hz/candidate.json), [riepilogo](evidence/2026-12-19-power-10hz/summary.json), [CSV prima](evidence/2026-12-19-power-10hz/baseline-cpu.csv), [CSV dopo](evidence/2026-12-19-power-10hz/candidate-cpu.csv). Le catture USB, archivi completi e flash4MiB restano privati.

## Decisioni e costo

[DEC-POWER-10HZ](../docs/architecture/PROPOSED_POWER_10HZ.md) e [eccezione VPORT](../docs/architecture/PROPOSED_POWER_10HZ_REFRESH.md) approvate esplicitamente. Misure100ms, snapshot150ms, soglie su due campioni nuovi consecutivi, manutenzione10ms/attesa20ms. Persi risoluzione e rapidità software1ms/10ms: un sovraccarico persistente può richiedere100–200ms più jitter e impulsi tra campioni possono sfuggire. Soglie elettriche, configurazione continua INA226 e taglioISR invariati; protezioni elettriche sotto carico non verificate da questo assetto. Cambio tensione con una coppia aggiuntiva acquisita dopo abilitazione, verifica5+5+10ms e95–105% conservata. Nessun nuovo task/heap/coda o formatoFlow/storage. Avvisi sulla coda Safety esistente mantengono reattive richieste, limiti e rollback.

Refresh+24B statici (budget32B); Safety−8B: totale interno+16B rispetto alla precedente buildOFF. Stessa toolchain/argomenti compilando i sorgenti storici per il confronto dei layout privati. Telemetria del peggiore pool94,973564% per entrambe: non è una misura dei byte interni/DMA liberi né dei margini stack. Stack richiesti, core, priorità, watchdog, clock240MHz e SDK5.5.4 invariati. Nessun sorgenteSDK modificato.

## Immagini e aggiornamento

Baseline0.0.0/SHA343f6ff347fc20cc31d76bdb07a21c279a6ba028945c77017451c93ef8d3673c,1439744B, slot1/seq14/SDKVALID. Prima del caricamento nuova copia4MiB e hash app verificato; backupSHA132ba0cb656f4a7c3ee60662c487387c3ad5f8f091078bf4c7cf9428cd5dfb6c, non pubblicato.

CandidatoFlow1.0.0, sorgenteC96d62e46834d7557a38caa3da4c81cb071fe4c46, SDKdescrittore `v1.0.0-225-g96d62e4-dirty`,1440048B, SHA79ab8ac811048440c39da35c50db65d46bf649635d581f98702a01c3769afb5c. Tag non cambiati. File di documentazione/cache locale spiegano dirty; manifest privato verifica i corpiC congelati. FlagSBB_DIAG_CPU_PROFILE=OFF. Riletto esattamente dalla flash: slot0/seq15/SDKVALID. SDKchecksum/hash e controlliIRAM superati. Il firmware lasciato sulla scheda è questo candidato, programma fermo e righe isolate.

OTA2813ACK: Begin18.550s/60, End27.598s/30, trasferimento totale652.211s. Notifica di boot positiva e60.026s iniziali stabili, CPU media61,61% sui31Status della prima minuta. Questo risultato preliminare è distinto dal confronto completo sopra. Nessun allargamento di protezioni o limitiOTA. Durante il trasferimento era ancora attiva la baseline: quei valori CPU non rappresentavano il candidato.

## Stato delle verifiche

Suite normale156/156 e12test decoder passati; mirati su11gruppi passati, inclusi VPORT entro i tempi originali, refresh coalescente e coppia iniziata prima del cambio. I fallimenti preliminari sono conservati: il solo rallentamento del timer ritardava le richieste; il solo polling100ms non verificava il cambio VPORT. Corretti tramite avvisi e refresh approvato, senza allargare le scadenze delle prove d'integrazione.

Su richiesta esplicita dell'utente le simulazioni prolungate sono state fermate per misurare prima sulla scheda: suite sanitizzata interrotta, native non iniziate, board costruito, bench/demo/usb_echo e qualifica finale rinviati. Non dichiarare tutte le suite passate o tutti i ticket chiusi. Prima del consolidamento definitivo completare i controlli necessari; nessuna attestazione nuova delle vecchie righe originali1ms/10ms. Nessuna nuovaCI/main è attestata da questa prova.

## Prossimo passo

[Analisi del core0](CORE0_ACTIVITY_REVIEW_2026-12-19.md): CAN/ricerca peer è un candidato motivato dalle scansioni, non una percentuale misurata. Prima di scegliere altri tagli servono contatori per attività. [Procedura e contratti](POWER_10HZ_VALIDATION.md). Nessuna ulteriore modifica di cadenze, proprietà o protezioni è approvata da questo rapporto.
