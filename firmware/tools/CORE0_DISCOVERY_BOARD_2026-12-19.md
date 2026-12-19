# Core 0: ottimizzazione discovery — 19 dicembre 2026

**Beneficio misurato sulla scheda singola: Core 0 da82,06% a65,42%, −16,63 punti (−20,27% del carico).** La modifica è mantenuta come candidato sperimentale; la qualifica multi-scheda e il consolidamento completo restano aperti. [Piano e approvazione](../docs/architecture/PROPOSED_CORE0_DISCOVERY_SCAN_2026-12-19.md).

## Risultati fisici prima e dopo

Stessa schedaB, UID 30962499065124/MAC 1c:29:04:c2:15:24, solaUSB, ESP32-S3 a240 MHz, senza matrice. ProgrammaEMPTY/Idle e16righe isolate. IdenticoSDKconfig e osservatoreCPU temporaneo già approvatoON; osservatoreCANOFF. Nessun task spostato e nessuna frequenza, capacità o protezione ridotta.

| Misura | Riferimento | Ottimizzato | Variazione |
|---|---:|---:|---:|
| Core 0 occupato |82,0563%|65,4238%|−16,6325 punti|
| Core 1 occupato |40,2179%|41,7700%|+1,5521 punti|
| Task CAN applicativo, capacità di un core |57,5114%|41,0562%|−16,4552 punti|
| Task Comm, capacità di un core |13,9638%|14,2226%|+0,2588 punti|
| CPU complessiva nelloStatus |61,5714%|53,8904%|−7,6811 punti|
| Peggiore heap: memoria occupata |94,973564%|94,973564%|invariata nel campione|

**Il Core 1 è aumentato leggermente:** non dichiararlo invariato solo perché il suo codice è identico. Nessuna migrazione di task; causa dell’aumento non misurata. La misura resta senza applicativo utente. I tempi per task possono includere ISR addebitate dal kernel; non sono tempo puro della singola funzione. LoStatus aggregato è arrotondato e campionato in finestre diverse dai contatori percore.

Riferimento:600,058 s continui più60,030 s senzaFlow,301Status e285 finestre percore/599,313 s. Candidato:600,087 s più60,022 s senzaFlow,301Status e283 finestre/596,919 s. Boot_count60 invariato nel riferimento e61 invariato nel candidato; archivioHAL_EMPTY invariato, righe isolate, nessun errorePower o issue diagnostica attiva. RAM rilevata tramite il segnale di utilizzo del peggiore heap (571/569 campioni): non sono byte liberi misurati né watermarkstack.

La prova iniziale del normaleOFF79ab aveva dato CPU complessiva61,6944% in600,051 s+60,015 s, boot_count54 invariato. OsservatoreON nel riferimento:−0,1229 punti rispetto all’OFF, quindi nessun incremento oltre1punto osservato; non è un guadagno causato dalla diagnostica. [Confronto completo](evidence/2026-12-19-core0-discovery/comparison-summary.json).

## Modifica e costo

Sorgente riferimento3508358, candidato9f2402e. L’audit dei sorgenti di progetto realmente compilati trova una sola differenza: `middleware/topology_discovery/topology_discovery.c`. Tre scansioni facevano fino a93coppie lock/unlock per giro anche con31slot vuoti. Le maschere locali della membership evitano i corpi vuoti; i membri visitati conservano controlli e lock originari, ordine e budgetRPC. Restano inclusi gli slotLOST/detached dove necessari. La membership èCAN-owned; lo snapshot viene rinnovato fra le fasi. Nessuna nuova API, heap, coda o stato persistente.

RAM statica candidato–riferimento:0 byte. Frame discovery128→144 B e summary80→96 B; nuovo helper32 B: ogni incremento entro32 B approvati. Il cammino annidato può aggiungere fino48 B (+16Bframe e32Bhelper), senza aumento degli stack allocati né nuova attestazione di watermark fisico. L’osservatore conserva il delta224 B già approvato; la versione operativa del candidato ha entrambi gli osservatoriOFF.

## Immagini e verifica della flash

| Immagine | SHA256 | Byte |
|---|---|---:|
| Riferimento diagnosticoON |a7433b48af743d333755100fcb2f341c76e3d4b47e819fcdbd77c182b08f41a3|1443056|
| Candidato diagnosticoON |531524f0b9bd5d63eb85929395fc7d74f2f2b3c0571053e3d47e22403b9661ca|1443200|
| Candidato normaleOFF |164bb2096451cb17be190fb298f47668206d3c1cca67473fb6cbcc0ab02a9728|1440176|

Tre buildESP32 e controlli immagine/ISRIRAM superati, SDK 5.5.4 e configurazione invariati. [Audit](evidence/2026-12-19-core0-discovery/build-pair-audit.json).

RiferimentoON riletto esatto prima della misura: slot1/seq4/SDK VALID. Per evitare altri reset del caricatore fra i segmenti è stata conservata la stessa connessione nativa attraverso misura/OTAcandidato/misura/OTAOFF. RiletturaSDK finale dei due slot: **OFFattivo slot1/seq6/SDK VALID**, candidatoON rimasto intatto in slot0/seq5/SDK VALID, entrambi esatti. Il readback del candidatoON è successivo alla misura: fino ad allora l’associazione era provvisoria, basata su trasferimento/controllo immagine nel firmware e conferma di avvio. Nessun resetSDK incluso nei segmentiCPU. [Verifica finale della flash](evidence/2026-12-19-core0-discovery/final-readback.json).

## Controlli mirati dopo il beneficio

71 casi unitari su can_bridge32, topology_apply17, topology_discovery22: tutti superati. Due prove native concorrenti conASan/UBSan, can_threads e discovery_threads: entrambe superate. Totale circa32,70 s, compilazione inclusa; esecuzione dei gruppi1,64 s e24,03 s. Sono regressioni del codice, non simulazioni del risparmioCPU né prove di CAN fisico. Suite complete, altri gruppi/profili e CI dei nuovi commit rimangono al consolidamento. L’ultima CI trovata del ramo appartiene al vecchio b48c5d9: non attribuirla al candidato9f2402e.

## Interruzioni conservate e recupero aperto

Prima raccolta profilo: riferimento obsoleto del toolhost al nome dell’audit, stop prima di aprireUSB. Secondo tentativo: Hello senza risposta dopo rilettura/resetSDK e riaperturaUSB; il candidato non era ancora caricato, era il riferimentoONa743. DistaccoUSB5 s confermato dall’utente: terzo tentativo accessibile e completato. Il problema di riaccesso si presenta dunque anche con scheda singola; causa aperta, nessuna attribuzione dimostrata a brownout o CAN. ConsoleappUART0 e transitori di alimentazione non acquisiti.

Backup privati4MiB conservati localmente, mai pubblicati. Il precedente79ab è recuperabile dal backup e dall’artefatto locale; non è l’immagine attiva finale. Il messaggioSDKtasknotfound resta un problema separato: era presente nel preambolo del normaleOFF iniziale, non osservato nei preamboli dei tre caricamenti di questa campagna. Questo non prova un fixSDK o l’assenza di log sulla consoleUART non acquisita.

## Prossime iterazioni rapide e limiti

Durante questa prima campagna già quasi conclusa l’utente chiede di accelerare: **da ora60 s per versione**, riscaldamento dichiarato separatamente; niente nuova campagna600 s a ogni tentativo. Conservare queste misure lunghe senza ripeterle. Dati mancanti, reset, errori o perdita log invalidano lo screening; niente interpolazione o task assenti trasformati in0%. Non cambiare timeout del firmware per accorciare la prova. Prove lunghe e suite complete al consolidamento dopo un miglioramento concreto.

I dati supportano una riduzione sul banco descritto. Non qualificano CPU con 31 peer o applicativo utente, soak, latenza peggiore o tutte le funzioni del firmware. RecuperoUSB/CAN, hotplug e qualifica multi-scheda sono rinviati e aperti. Nessun criterio originale o ticket completo è chiuso; CPU originale sotto5% resta non soddisfatta.

## Verifica funzionale finale OFF — completata

Immagine attiva164bb209, slot1/seq6/SDK VALID già riletta esatta. Successivo controllo fisico60,030s:31Status, EMPTY/Idle,16righe isolate senza errori, boot_count64 prima/dopo eHAL_EMPTY invariato. CPUaggregata nel breve controllo53,355% (52–63%, include avvio): non è un secondo benchmark600s e non fornisce nuove percentuali percore. Preambolo con il noto messaggio `esp_task_wdt_reset(707): task not found`, nessun timeout/panic osservato; il problemaSDK non è risolto o soppresso. [Prova finale](evidence/2026-12-19-core0-discovery/final-functional.json). Nessun processoUSB di prova rimasto attivo.

## Ciclo snello per i tentativi successivi

Su ulteriore richiesta dell’utente: riusare il riferimento quando scheda, configurazione, diagnostica e carico sono invariati; un solo caricamento del candidato e60s di misura. Tenere l’osservatoreON soltanto durante la sessione di banco, disattivandolo alla fine, senza un doppio flash per ogni tentativo. Non ripetere backup4MiB, readbackSDK o suite complete senza un cambiamento rilevante o un problema da chiarire; restano i controlli di integrità e conferma dell’OTA esistente. Rilettura e consolidamento al checkpoint finale. Il caricamentoFlow attuale richiede circa2minuti, separati dal minuto di misura: non promettere un minuto totale. Il firmware operativo/default restaOFF; questa procedura non cambia protezioni, limiti o protocolli.
