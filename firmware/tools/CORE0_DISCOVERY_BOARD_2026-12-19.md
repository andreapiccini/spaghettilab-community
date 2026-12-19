# Core 0: scansione discovery — esperimento del 19 dicembre 2026

**IN CORSO, nessun beneficio ancora attestato.** [Piano approvato](../docs/architecture/PROPOSED_CORE0_DISCOVERY_SCAN_2026-12-19.md), conferma dell’utente «Approvo l’esperimento». Recupero dopo reset/hotplug e prove multi-scheda rinviati esplicitamente; non sono dichiarati risolti.

## Banco e confronto

Scheda singolaB, UID30962499065124/MAC1c:29:04:c2:15:24, solaUSB, CPU240MHz, senza matrice, programmaEMPTY/Idle e16righe isolate. La precedente misura81,43% core0/39,35% core1 proveniva daA; il nuovo confronto deve usare due immagini sulla stessaB.

Riferimento sorgente3508358 e candidato9f2402e. Build con identicoSDKconfig e osservatoreCPU temporaneo già approvatoON, osservatoreCANOFF. L’audit dei sorgenti di progetto realmente compilati trova una sola differenza: middleware/topology_discovery/topology_discovery.c. Non sono stati ridotti periodoCAN, capacità31peer, frequenze Safety, timeout o protezioniSDK. La scansione delle posizioni vuote è sostituita da maschere locali rilette sotto i lock esistenti, con rivalidazione per ogni slot visitato. Restano inclusi gli slotLOST/detached dove necessario.

| Immagine | SHA256 | Byte |
|---|---|---:|
| Riferimento con diagnostica | a7433b48af743d333755100fcb2f341c76e3d4b47e819fcdbd77c182b08f41a3 | 1443056 |
| Candidato con diagnostica | 531524f0b9bd5d63eb85929395fc7d74f2f2b3c0571053e3d47e22403b9661ca | 1443200 |

## Controlli preliminari eseguiti

Entrambe le buildESP32 e i controlli immagine/ISRIRAM sono superati. DifferenzaRAMstatica candidato–riferimento0byte. Frame discovery128→144B e summary80→96B; nuovo helper32B: ogni incremento entro32B approvati. Nessun aumento degli stack allocati. Il percorso annidato può aggiungere fino48B rispetto al chiamante precedente (+16Bframe e32Bhelper), senza misurazione di watermark fisico; non confondere limite perframe con costo totale del cammino. L’osservatore conserva il delta224B già approvato rispetto al normaleOFF79ab.

Questi sono controlli di compilazione e risorse, non prove di funzioni fisiche. Nessuna simulazione è stata eseguita prima di cercare il beneficio sulla scheda. Misure percore600s+60s, ripristinoOFF, regressioni e stato definitivo sono da registrare dopo l’esecuzione; nessun ticket originale chiuso da questa pagina.

## Riferimento normaleOFF — completato

Prima di installare l’osservatore:600,051s di misura/301Status e60,015s senzaFlow. CPUcomplessiva media61,694%, mediana62%, minimo61%, massimo63%. Bootcount54 invariato; archivioHAL_EMPTY invariato,16righe isolate senza errori. Nessun dato percore da questa immagineOFF: non attribuire61,694% alcore0. Preambolo con messaggioSDKtasknotfound già noto, nessun nuovo reset osservato nel segmento. [Dati](evidence/2026-12-19-core0-discovery/off-reference-summary.json), [CSV](evidence/2026-12-19-core0-discovery/off-reference-cpu.csv).

Backup privato4MiB acquisito dopo il benchmark: selezioneBslot0/seq3/SDKVALID, immagine79ab riletta esatta. ResetSDK per lettura avvenuto fuori dalla misura; non chiamarlo guasto del banco. I dump restano locali e non vengono pubblicati.

## Interruzioni della raccolta e nuova sequenza

La prima raccolta del profilo si è fermata prima di aprireUSB per un riferimento obsoleto del toolhost al nome dell’audit; corretto per usare l’audit effettivo, nessuna prova fisica iniziata. Il secondo tentativo, dopo riletturaSDK e riaperturaUSB, non riceveHello. Non è stato caricato il candidato in questi tentativi: era installato il riferimentoONa743, riletto esatto/slot1seq4SDKVALID. Nessuna causa elettrica o firmware dimostrata; consoleappUART0 non acquisita. L’utente conferma distaccoUSB5s/riconnessione: terzo tentativo accessibile, boot_count60, profilo in acquisizione. Il problema di riaccesso dopo resetSDK si presenta dunque anche con scheda singola; non attribuirlo soltanto all’unioneCAN.

Per evitare altri reset del caricatore fra le misure: stessa connessione nativa conservata per acquisizione del riferimento, OTAcandidato e sua acquisizione, poi passaggioOFF. RiletturaSDK finale dei due slot dopo i segmenti: immagineOFFattiva e candidatoONrimasto intatto nello slot precedente, con entrambi i recordSDKVALID. Prima di tale rilettura finale l’associazione immagine del candidato è provvisoria, basata su trasferimento/controllo immagine nel firmware e conferma di avvio, non su un readbackSDK già avvenuto. Non dichiarare anticipatamente prova esatta della flash né avvioOFF finale. Limiti e tempi dei segmentiCPU restano invariati.
