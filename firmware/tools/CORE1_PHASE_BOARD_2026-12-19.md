# Core1: misura delle singole fasi

Sonda source2c16443/ONf504f18f,1447392B. B/USB/nopeer/EMPTY/240MHz, SDKconfig identica; CPU/RX_COMPARE/COMM/RUNTIME_PROFILE ON eCAN_PROFILE OFF. UnaOTA75,82s, conferma avvio osservata;60s gatefermo e60s attivo nello stesso boot. Tabella32 livelli ripristinata esatta. Static+80B soloRUNTIME ON/0B OFF, frameesistenti invariati, helper massimo48B. Decoder14casi passati.

Costo intrinseco ON−OFF: **+0,0844puntiCore0/+0,1982Core1**, entro1punto percore;0altriINFORegistry soppressi. Sonda qualificata per la sessione. Riferimento attivo **47,1490%/39,1360%**: differenza comune+3,0204/+3,1268 rispetto all’ultimaONfffc, che non è il costo intrinseco misurato della sonda e non va presentata come regressione funzionale del prodottoOFF2716. Nuove varianti confrontate con questo nuovo riferimento, stessi flag.

| Fase | Media osservata µs per giro campionato |
|---|---:|
| Politica attesa scheduler |25,61|
| Attesa effettiva coda |1210,79|
| Completamento/shutdown/IRQ |23,23|
| Registro prima |146,62|
| Debug |94,71|
| Scheduler |44,91|
| Registro dopo |101,70|
| I/O |34,08|
| Meter |48,33|
| Generator |15,61|
| Righe |117,99|
| Program-manager |100,44|

**Tempi trascorsi, includono preemption/IRQ; non CPU esclusiva.** Attesa della coda è riposo del task, non va attribuita al suo consumoCPU. Attesa richiesta1000µs;7campioni ricevono un completamento invece del solo timeout.1856campioni,29finestre/58,415s utili; circa500,916giri/s. Misure percore provengono dai contatoriRTOS distinti; nessuna conversione della tabella in percentuali pure. Nessun reset/errorePower/lostlog/nuovo archivio o errore sulle16righe isolate nei segmenti.

[Misure e costo](evidence/2026-12-19-core1-phase-profile/comparison.json) · [Audit](evidence/2026-12-19-core1-phase-profile/comm-audit.json) · [Controllo stesso boot](evidence/2026-12-19-core1-phase-profile/same-image-control.json). Nessun nuovo readbackSDK o qualifica integrale. Prossimo intervento: riconoscere sotto lock le tabelle remote completamente vuote, con maschere private e percorso attivo originale; pianoAUTO_CORE1_REMOTE_EMPTY. Le sonde restanoON solo per il banco, defaultOFF nel firmware ordinario.

Controlli successivi sulla strumentazione: decoderRuntime14casi, decoderComm11casi e controllo include passati; Entry/entry_health/scheduler3gruppi normali+3ASanUBSan eentry_watchdog_threads sanitizzato passati conflag ordinariOFF. Sono regressioni di correttezza, non misure CPU simulate. Contatore indipendenteF081:500,90875giri/s su29finestre/59,284s, coerente con500,916 dai recordfasi. [Output dei test](evidence/2026-12-19-core1-phase-profile/test-output.json). Il tentativo successivo mascherevuoto è scartato e il suo ripristinoUSB non è confermato: leggere lo stato corrente inRESUME prima di accedere alla scheda.
