# Timer: heartbeat interno e corpo di sostituzione separato

## Risultato misurato

Ripresa richiesta sul timer dopo il riordino, senza nuovi obiettivi del backlog.
Una variante di collocazione, due prove fisiche da60s. Il beneficio osservato
riguarda la media e il progresso del programma concorrente; i picchi residui
non sono eliminati e non viene dichiarata una garanzia hard real-time.

| Variante | Campioni | Extra medioµs | Maxµs | >50µs | >80µs | >100µs |
|---|---:|---:|---:|---:|---:|---:|
|Wait/coldsplit prima del riordino,c2a41a82|38276|7,702424|77|45|0|0|
|Stesso codice runtime formattato,1e1a4951|38308|7,679310|84|39|2|0|
|Heartbeat/coldsplit,b6e081da,finestra1|39129|7,498786|85|37|1|0|
|Stessa immagine,finestra2|39073|7,517058|89|36|2|0|
|Nuova variante aggregata|78202|7.507915|89|73|3|0|

Tutti i numeri sono **aggiuntivi** all'attesa1000µs: la nuova media corrisponde
circa a1,007508 ms totali e il massimo osservato a1,089 ms. Zero anticipi,
scadenze già trascorse prima dell'attesa, crash o riavvii nelle due finestre.
Il massimo89 contro84 della singola finestra precedente non dimostra
miglioramento dei picchi. Non scegliere retroattivamente soltanto la finestra85.
Media circa2,2% inferiore alla finestra formattata; due finestre non attestano
un limite assoluto o un miglioramento statistico universale.

Peer di calcolo:2624586 iterazioni nel riferimento formattato,2687285 e
2683671 nella variante. È progresso del carico,
**non** percentuale di CPU libera o qualifica di tutti i carichi.

## Modifica e compatibilità

[Piano registrato prima del codice](../docs/architecture/PROPOSED_PREFIX_HEARTBEAT_COLD_SPLIT_2026-12-27.md).
Flag nuova `SBB_EXPERIMENT_PREFIX_HEARTBEAT_COLD_SPLIT`, defaultOFF. Intera
`health_supervisor_heartbeat` invariata inIRAM, compreso fallback. Il corpo
`if(pending)` del ProgramManager resta identico nel frammento condiviso
`pending_body.inc`: inline nella varianteOFF, helper privato Flash nellaON.
Stesso task, ordine, isolamento, lease, replay, errori e rollback; nessun
formato/API pubblica o clock/capacità/soglia/protezione modificato.
Il confronto misura l'insieme della collocazione, non isola causalmente il
contributo di ciascuna delle due parti.

## Memoria e verifiche

- Codice/letterali/padding selezionati:7871/8192B; prima8159/8192.
- Dati statici invariati; nessuna allocazione heap aggiunta.
- SezioneIRAM immagine ridotta256B: non equivale a una misura di heap libero.
- Frame Runtime224B invariato; helper32B aggiuntivi solo durantepending;
  dimensioni degli stack allocate invariate.
- SDK5.5.4/config invariati; sola nuova macro; auditLED/IRAM PASS.
- BuildSDK e2test host mirati,health_supervisor/program_manager,PASS.
- 8 regressioni fisiche programma/sessione/debug/rollback PASS,guardia10sPASS.
- Controllo stile548fileC/header/frammenti e68Python,zero violazioni.

BIN SHA256 `b6e081da6d32efa27bcab2d945ae09eb92589a05bf135fdd31fca36d58c29f8e`;1442368B.
ConfermaSDK osservata. NessunJTAG su questo avvio; protezioniSDK ordinarie.
Ultimo boot671/crash0,Standby,programma vuoto,
16righeFREE,radioOFF,archivio diagnostico invariato.

## Limiti e ripresa

Fixture identica390B/266Bbytecode,stesso asset,programma di calcolo concorrente,
due radioREADY. Non traffico radio/ADC simultaneo,non proveGPIO,non qualifica
prolungata. Primi5s di trial inclusi,nessuna misura filtrata. Variante
sperimentale conservata per confronto; nessuna adozione automatica nella
preset definitiva,nessunmain/tag/release. Il riferimento1e1a4951 è congelato.

Il prossimo lavoro resta localizzare i residui fra ritorno dalla ricezione e
ripresa VM/interruzioni. La media è già sotto10µs; portare anche ogni picco
vicino a10µs resta un obiettivo aperto,distinto dai picchi durante scrittureFlash.
Non attribuire automaticamente il massimo89 alla sola cache: qui non ci sono
sonde di attribuzione. Prima di altro codice registrare piano e risorse,
confrontare60s; preservare funzioni e8192B.

[Evidenze](evidence/2026-12-27-prefix-heartbeat/aggregate.json).
Owner153 esclusivo inattivo dopo24,prossimo comando25; mantenimento connessione
soltanto,nessun test successivo accodato.
