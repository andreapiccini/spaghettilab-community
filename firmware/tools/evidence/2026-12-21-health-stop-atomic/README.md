# Stato di arresto atomico — confronto fisico21dicembre2026

DEC-HEALTH-STOP-ATOMIC-20261221 approvata esplicitamente («Approvo la correzione proposta»). Lo statohealth.state autorevole diventa una parola atomica solo nella varianteSBB_EXPERIMENT_HEALTH_STOP_ATOMIC defaultOFF; is_stopping legge direttamente il booleano, nessun duplicato/cache. Tutti gli scrittori continuano sotto il mutex esistente, stato sticky0→1→2, controllo sempre presente. Heartbeat64bit, altre API, fault/retained/cleanup/watchdog, soglie e scheduling invariati.

## Esito: problema non risolto, nessuna adozione

SchedaB30962499065124, solaUSB/senza carichi opeer/matrice,240MHz/SDKDebugOg protetto/PerformanceO2. Immagine5bff3c79b5fc6ed484b0ece79e503f91001e13dabc7b6c38fd3859a2f9f8dfc4,1424032B,boot221. Stesso programma/flag/carico di525040ec salvo varianteatomicaON, riferimento riusato con boot diverso.30s sondaOFF+30sON,1000campioni ciascuno; warmup2s dopo gate, startup programma10s separati, nessun debugger durante le finestre.

| Variante | MedianaOFF | MassimoOFF | Oltre1msOFF | MedianaON | MassimoON | Oltre1msON |
|---|---:|---:|---:|---:|---:|---:|
|Mutex525040ec|343µs|1387µs|2/1000|322µs|1924µs|1/1000|
|Atomico5bff3c79|320,5µs|1147µs|1/1000|294µs|1374µs|1/1000|

Valori dopo la scadenza, non attesa totale: aggiungere1ms per il tempo richiesto. Nessun anticipo osservato. Mediane/massimi migliorano in queste finestre, ma restano outlier e i pochi casi non stabiliscono un limite garantito. Calcolo utileOFF37976,04contro38458,10(−1,25%);ON38057,06contro38531,76(−1,23%). Non dimostrato un beneficio di consumo/throughput; non accettare o promuovere la modifica come soluzione. Nessuna percentualeCPU per-core derivata.

SondaON:47393ingressi a lock,invalid0; massimo830µs intorno a row_manager_detach_status, su una scadenza diversa dall’outlier1374µs. Non attribuirgli quel campione. La queryhealth atomica non entra più nel mutex, ma questa misura non prova una causa unica né l’eliminazione di tutti i blocchi. Snapshotprima/fine dei mutex include descheduling/interrupt/costo osservatore.

Prossimo passo già autorizzato: fase2 della sondaDEC-DEADLINE-OUTLIER-TRACE, per ingresso effettivo, armamento,Ready e prima istruzione dopo ilwait delPT0. Solo diagnostica, non altre modifiche funzionali. Firmware5bff3c79 ancora selezionato al checkpoint intermedio, programmaStop/Delete e16righe isolate;USB/sessione29 mantenute per la fase2. Ripristino25d53 echiusura al termine nel rapporto seguente. Non lasciare questa annotazione come attestazione dello stato finale di una sessione successiva.

## Risorse e correttezza

Dati statici+384Btotali rispetto25d53, **0Bnetti aggiuntivi** rispetto al riferimento con sonda, per allineamento della struttura privata. Testo+8820Btotali (+84B),IRAM512B invariati;heapnetto248B,ISRcore1. Runtime watermark13256Bsu16377B osservabili (16KiB allocati),snapshot separato0,1772s,core ripresi. Non è il picco di tutte le funzioni.

12gruppi normaliON+12ASan/UBSanON passati;un nativo ASan/UBSan diheartbeat concorrenti/Runtimefermo/cleanup verificato passato dopo le buildSDK.5gruppi normaliOFF passati. Nuova regressionehealth: stop visibileprima delcleanup e sticky dopoheartbeat/restart. Nuova integrazioneadmission, eseguitaASanON e normaleOFF: rifiutoStart, esecuzione, firmware_begin eSetRows dopo fault; handler non raggiunti. Il test esistente diinstallazione/reconfigurazione rifiuta la ripresa durantehealthshutdown. Non sono prove fisiche di precisione o di tutte le funzioni.

ConfigurazioneSDK identica, compiler/IRAM/checksum/frame/budget passati. IlSDK mantiene -mdisable-hardware-atomics: la macro generale dice1 per l’insieme completo delle operazioni, ma qui si usano solo load/store32bit allineati. Oggetto reale e byte collegati verificati: query30B, nessuna call, nessun helperatomico nell’oggettohealth. Audit inatomic-codegen-audit.json; preflight-corrections.json distingue i fallimenti prima delflash senza indebolireSDK/protezioni. Nessuna nuovaCI/suite completa/fourSDK/periferica attestata.

verify.py rilegge offline hash/coppie/quantili e calcolo dai recordMCU, non simula la scheda. Nessun criterio originale modificato/chiuso, nessun main/tag/default modificato.
