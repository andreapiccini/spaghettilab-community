> **Rettifica23dicembre2026:** `TOPIC_MEMORY_USED` è il massimo fra occupazione heap interno e PSRAM. Nel fallimento simultaneo95,65562% il log3331 riporta `arg1=0`: è **RAM interna**, non PSRAM. La precedente attribuzione e la stima13,43KiB PSRAM sotto sono errate e conservate come cronologia. Con pool interno239911B il deficit nominale per la sola soglia è circa1573B, senza margine di carico. Il recupero recorder resta valido, ma non risolve da solo questo limite. Nessuna qualifica radio simultanea da quei risultati.

# Indagine margine RAM radio e utente — 23 dicembre 2026

Richiesta: indagare controllerBLEinflash e FIFOinPSRAM e ulteriori recuperi senza ridurre capacità. Solo letture e build esplorativa non installata: nessuna modifica al firmware sulla scheda. Prima di eventuale implementazione dei nuovi layout/policy servirà piano con contratti, validazione e conferma secondoAGENTS.

1. Buildesplorativa standardSDK BT_CTRL_RUN_IN_FLASH_ONLY: misurare variazione sezioneIRAM e dimensioneimmagine a parità di R4. Nessuna adozione: SDK avverte prestazioniBLE e problemi durante erase, auto_suspend oggiOFF. Non aggiungere autosuspend né altre modifiche nella prima misura statica; una build non dimostra funzionalitàOTA/temporizzazione.
2. FIFOhal_sampler:8192xuint16=16384B, non è direttamente il bufferDMA; dati vengono copiati dal backend in task. Oggi copia/lettura sotto portMUX, perciò PSRAM richiede gestione cache e sezioni critiche da progettare, non soltanto un attributo. Preservare capacità/rate/continuità/completamenti.
3. Recorder:43690record, layoutvolatile10B con timestamp32+network16+value32. Selezione immutabile<=16 fino a nuovoStart che svuota ring; Start rifiutato duranteDownload, Stop conserva selezione. Proposta indice8bit al posto di network16,9B/record:43690B=42.67KiBrecuperabili teorici, senza cambiare43.690record o formato12Bwire. Necessario verificare anche fallimentoStart,cambioprogramma,wrap,cursori,download spezzato e nessuna mutazione mappa durante traccia.
4. InternalBus:256Subscription da40B =10240BPSRAM. Booleani oggi4byte distinti e5Bpadding; campi flag compatti potrebbero consentire32B/entry e2048Brecupero mantenendo256iscrizioni. Da progettare e verificare accessi/tempi; non dichiarato guadagno già ottenuto.
5. Altri candidati minori: union per payload alternativi comandati da tag, pool/scratch duplicati con proprietà compatibili. Quantificare vita contemporanea prima di condividere; vietato eliminare capacità contemporanee, ridurre stack o quote senza prove.

Dato importante: VM_BIG_BUFFER_BYTES=768KiB già allocati startup per applicativoVM. PSRAM globale occupata include questo spazio riservato all'utente, più512KiBcapture, circa426.66KiBrecorder e64KiBdiagnostica. Queste riserve non sono heap generale libero, ma non sono spreco da sottrarre all'utente.

Budget indicativo senza nuovoFirmware: recorder+42.67KiBPSRAM, FIFO-16KiBPSRAM/+16KiBinterni, saldoPSRAM+26.67KiB, che porterebbe margineBLEalla soglia95% da9.89 a36.55KiB nello stesso profilo. Non è previsione simultaneo/carico, né garanzia di avvio. Guadagno controllerflash da misurare separatamente.

## Risultati dell'indagine, senza installazione

La buildSDKdelcandidato controllerflash completa compilazione/link e image_info, ma il guardconfig ereditato R4 fallisce per un simbolo aggiuntivo ora visibile e disattivato CONFIG_BT_CTRL_LE_LOG_EN None→n (Kconfig dipende daRUN_IN_FLASH_ONLY). Manteniamo il fallimento e non dichiariamo candidato qualificato. Nessunflash effettuato; fonte dei numeri è analisi delle sezioni e delle dimensioni, nonmisura heapfisico.

IRAMrisparmiata16896B=16.5KiB, DRAMstatica+56B; heap_startanticipa16840B. Binario1555680B (+119392B rispettoR4), margineslotapplicazione17184B=16.78KiB. Questo costoFLASH limita espansioni firmware: non presentare controllerflash come guadagno gratuito o oltre20KiBsulnostroS3. Artefatti work/v1-radio-bt-flash-analysis-2026-12-23/static-analysis.json. CacheSDK condivisa contiene ora build esplorativa, NONinstallare da cache. Ultimaimmaginefisica resta7118b94, radioOFF.

Altro recupero layoutPSRAM: SignalState.rates contiene256Rate da32B (8192B). OgniRate contiene datiutili24B +sent1B +padding7B. Spostare256flag sent in bitmap32B e mantenereRate24B potrebbe risparmiare2016B, senza ridurre voci o precisionetemporale. Insiemeai2048BSubscription, circa3.97KiBaggiuntiviPSRAM. Da verificare accessi sempre sotto lock e identiche semantiche di rate/reconfigurazione. Non già applicato.

Bilancio dei soli candidati a capacitàinvariata: recorder+43690BPSRAM, metadatiBus+2048BPSRAM, metadatiCAN+2016BPSRAM, FIFO+16384Binterni/-16384BPSRAM. Totale teorico+31370BPSRAMcirca30.63KiB, +16KiBinterni; nessun costoFLASH elevato delcontroller. Eventualecontrollerflash è ulteriore16.45KiBinterni, ma con controindicazioni flash/OTA eprestazioni. Le somme sono contabilitàstatica di proposte indipendenti, non esito di firmware combinato.

Priorità consigliata: recorder9B, poi metadati privati, quindi progettare FIFOcache-safe e misurare ADC/timer/radio. Valutare controllerflash solo accettando esplicitamente rischi e margineFLASH o trovando prima altro recuperoFLASH. Non toccare768KiBbufferutente,512KiBcapture, numero campioni, stack o percorso timer critico per creare margine apparente.

## Approvazione ed esecuzione per fasi

Andrea conferma «ok procedi» dopo ordine recorder→metadati→FIFO e controllerflash escluso. Autorizzati questi recuperi a capacitàinvariata, con build e confronto fisico prima di adozione. Registrato prima del codice.

Fase1: flag defaultOFF RECORDER_INDEX_STORAGE richiede COMPACT_STORAGE;9Bprivati con indice1B in selezione immutabile, stessa capacità43690 e formato12B. Mappa congelata fino a Start riuscito che azzera ring; fallimentoStart/Stop/cambioprogramma/download nondevono riassegnarla. Criteri fisici: immagine/protezioni/SDKconfirm, guadagnoPSRAM, recorder multi-segnale con rawvalue/timestamp/cursore/riuso e timer; rollback7118b94.

Fase2: flag separati defaultOFF per Subscription32B e Rate24B+bitmap. Lock,precisione/capacità identici. Confrontare dimensioni, dati ed esiti sulle funzionalità interessate; CAN multi resta da qualificare con più schede.

Fase3: FIFO8192campioni inPSRAM con copie fuori portMUX, contatori/stato/flag inRAMinterna. Un produttoreworker e un consumatoreRuntime, protezione delle prenotazioni e stop che attende le copie prima di completamento/riuso. Nessun puntatorePSRAM inISR/criticalcache-off, allocazione prima di ammettere acquisizione e durata persistente fino al reboot come buffer attuale; nessun fallimento tardivo della capacità già promessa. Definire nel dettaglio il protocollo di prenotazione prima della fase3, preservare cancellazione/completamenti e nessun nuovo task/stack/rate. Prove ADC,stop/riuso,radioinsieme,tempi; rollback alla precedente fase qualificata. Nessuna eFuse/erase/sicurezza modificata.

### Protocollo concreto FIFO per la fase3 approvata

Nuovo hookHAL hal_sampler_storage_init sotto flagSAMPLER_FIFO_PSRAM, invocato prima di allocazione ring di meter_capture_init e nel bench. Usa hal_big_static_alloc8192x2, startupidempotente;4degli8slotpersistenticomplessivi, nessun bufferDMA spostato e nessuna nuova allocazione durante acquisizione. Solo FIFO va inPSRAM, metadati/portMUX restanointerni.

Producerworker unico: riserva tail sotto guard, copia fuori guard in zona non pubblicata, poi commitcount sotto guard soltanto se acquisizione non cancellata. Consumermeter unico: riserva head e numero n sotto guard marcando consumerbusy; lascia head/count invariati durante copia fuori guard, così ilproducer non sovrascrive i campioni in lettura; poi commithead/count e clearbusy sotto guard. Tail resta invariato quando ilconsumer aggiorna head/count. Stopworker non resetta FIFO/statoNOTICE mentre consumerbusy; la finelettura notifica worker fuori guard per riprenderlo senza un nuovo timeout. La lettura riservata prima delloStop può completare come nel caso precedente, nessun nuovo prestito di memoria. Producerbusy non necessario essendo lo stesso worker a gestireStop, e ilproducercommitta prima di entrareSTOPPING.

In assenza consumer unico verificare HAL_BUSY anziché accettare prenotazioni sovrapposte; non introdurre una seconda lettura concorrente. Tutte le copiePSRAM e ilbufferdestinazione sono fuori portMUX; scratchstack512campioni già esistente invariato. Errori backend e cancellazione mantengono i controlli originari; dimensioni codice e stack da confrontare nella build; al più8Bmetadati oltre puntatore. Verificare che Stop/errore durante entrambe le copie dia un solo completamento e nessun dato successivo al riuso.
