# Timer1ms — causa misurata e correzione locale,25dicembre2026

Obiettivo aggiuntivo: tutte le ripartenze entro+100µs, senza allargare soglie,
rinunciare a funzioni o cambiare frequenze/capacità. Non riapre la checklist
singola scheda20righe né conclude il collaudo elettrico/cluster.

## Diagnosi

Sonda LIGHT R2:32754attese,1891oltre100µs, corrispondenza esatta fra contatori
sonda e bytecode. Per il gruppo oltre100µs: interrupt→READY120,50µs medi,
READY→resume6,24µs,resume→lettura reale2,12µs. La notifica ISR misurata da una
sonda separata dura2,02µs medi,max7µs. Le sonde alterano il carico: questi dati
localizzano i tratti, non sostituiscono le prestazioni dell'immagine normale.

Le fasi ProgramManager e Meter sono le più rappresentate quando arriva l'IRQ;
ciò non prova che una singola funzione causi tutti gli extra. Non c'è evidenza
per attribuire l'intera coda al dispatcher VM o riscriverlo in assembler.

Il timer usava un timestamp letto PRIMA della cattura del contatore hardware;
la cattura SDK avviene invece dentro la funzione successiva. Questo disallinea
la conversione tra i due orologi. La correzione usa la lettura temporale già
presente DOPO la cattura. Non aggiunge letture o memoria. Restano lead32µs,
settle bounded32µs e verifica che impedisce di riprendere prima della scadenza.

## Confronti normali60s

Stessa scheda,fixture1ms+peer aritmetico, due radio READY, dati viaUSB;
nessun trafficoGATT/TCP o acquisizioneADC nella finestra. CPU240MHz, SDK e
protezioni invariati. Ogni normale dopoJTAG parte daOTA/confermaSDK, non resume.

| Variante | Attese | Extra medioµs | Maxµs | Oltre100µs |
|---|---:|---:|---:|---:|
| Riferimento fresco1bb4 |35325|37,277|353|1813 (5,132%)|
| Checkpoint servizi |36278|35,572|304|1900 (5,237%)|
| Registro vuoto prima del lock |35925|41,547|320|2261 (6,294%)|
| Orologi corretti,prima finestra |35179|27,539|283|806 (2,291%)|
| Orologi corretti,seconda finestra |35097|27,512|173|765 (2,180%)|

Orologi corretti:70276attese,media27,526µs,max283µs,1571oltre100µs(2,235%).
Zero anticipi, casi oltre500µs, crash o variazioni dell'archivio diagnostico.
Non è ancora raggiunto il requisito tutte≤100µs. La media migliora circa26%;
la frequenza degli sforamenti si riduce circa56%. I massimi sono osservati,
non limiti garantiti. Peer:2432830/2423734giri contro2449298 riferimento,
variazione circa0,7–1% nelle brevi finestre; non è una misura CPU libera percore.
Il settle usa il budget32µs già previsto: il beneficio non autorizza a promettere
costoCPU nullo. RAMstatica/IRAMaggiunta0B, clock/stack/buffer invariati.

Checkpoint servizi non adottati; registro vuoto peggiore e scartato.
Il tentativo successivo riduce copie/confronti della telemetria ai PT presenti
e salta la coda completamenti soltanto se non esistono richieste in volo.
Capacità32PT,16elementi di stato pubblico,epoche/ordine/backpressure invariati.
Esito:35045attese,media27,864µs,max304µs,721oltre100µs(2,057%).
Media e massimo peggiorano mentre la coda migliora poco: nessun vantaggio
complessivo convincente, scartato. Zero anticipi/oltre500µs/crash.
Codice dei tre tentativi non adottati rimosso; patch ed esiti conservati.

## Consolidamento del solo intervento utile

Codice dei tentativi scartati ripristinato. Immagine ripulita
`28669d0e01d38b8aeed878eaf897507c0e64e05e30e8d89d5453328061a76322`,
1440016B, unico delta di compilazione funzionale rispetto1bb4:
`SBB_EXPERIMENT_DEADLINE_POST_CAPTURE_TIME=1`. SDKconfig identico, protezioni
attive, sondeOFF, RAMstatica0B/IRAM0B aggiuntive, clusterR2 codice5599B e
budget conservativo codice+letterali+allineamenti6659B entro8192B.
Presetv1-candidate allineata al flag esplicitamente usato nella compilazione.

Terza finestra normale60s sul ripulito:35107attese,media27,565µs,max299µs,
753oltre100µs(2,145%),0anticipi/oltre500µs/crash/variazioni archivio.
Peer2425592giri contro2449298 riferimento(~0,97%inmeno); non è una misura
CPU libera percore, né prova di peggioramento/miglioramento significativo
fuori dalle brevi finestre. Nessuna funzione rimossa o diradata.

Controlli funzionali mirati fisici PASS:8casi debug/watchpoint/cattura,
8casi lifecycle/sessione/rollbackprogramma,3ADC15000campioni10kHz e3digitali150000
campioni1MHz con due radioREADY. Nessuna nuova provaGATT/TCP o ora continua
implicita. Un minuto senza picchi oltre500µs non garantisce assenza futura.
Testhost:3gruppi logici e3concorrenti PASS. Il target concorrente aggiuntivo
runtime_services_threads non compila per device_registry.h mancante nella
configurazione esistente; fallimento conservato, nessun cambio per occultarlo.
Non necessario per adottare prefisso telemetria, che è stato scartato.

[Evidenze normali e diagnostiche anonimizzate](evidence/2026-12-25-clock-cause/).
Piani e autorizzazione registrati in docs/architecture/PROPOSED_DEADLINE_POST_CAPTURE_TIME_2026-12-25.md
e PROPOSED_RUNTIME_STATUS_PREFIX_2026-12-25.md. Nessuna nuova ora,CI,tag o
qualifica completa implicita; CAN in pausa.

## Stato finale

OTA ordinaria/confermaSDK, poi solo prove funzionali e guardia10s; nessun JTAG.
Boot577/crash0, programma rimosso/slotFF,16righe isolate,radioOFF,logINFO.
OwnerUSB140 chiuso dopo26comandi, porta rilasciata, nessun test in background.
Tre tentativi non adottati conservati come patch/esiti, senza codice attivo.
Il requisito tutte≤100µs resta APERTO; prossimo tratto da attribuire è l'attesa
prima diREADY, in particolare ProgramManager/Meter e lock condivisi, prima di
altre modifiche. I numeri non provano hard-real-time o margineCPU sotto ogni carico.
