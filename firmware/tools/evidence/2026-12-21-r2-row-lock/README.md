# Proprietario del lock righe — diagnostica pronta, prova fisica bloccata

## Ultimo checkpoint22dicembre — ritorno temporaneo USB, recupero fallito

Dopo il primo salvataggio a8092ab è ricomparsa /dev/cu.usbmodem101. Sessione56
respinta dal limite di accesso del processo prima dell'apertura; sessione57 con
accesso autorizzato:HelloUID B30962499065124,boot296,Idle/nessun programma attivo,
16righe isolate e senza errore,USB stabile10s. Nessun upload né Start VM.
Non letta l'appdescriptor:identità binaria corrente non nuovamente attestata.

Preflight richiesto dall'utente prima di OTA:aperto handle di controllo sul solo
ESP303a:1001/seriale1C:29:04:C2:15:24,senza claim/detach. Chiusa pulitamente la
sessione57,eseguito **un solo reset USB mirato** sull'handle già aperto.
libusb_reset_device ritorna **−7,TIMEOUT**;porta scomparsa,nessun recupero dimostrato.
Handle chiuso,nessun reset globale né modifica del firmware/eFuse/NVS.
**Nessun nuovo caricamento consentito nel banco attuale**,utente assente e
recupero autonomo non affidabile. Non ripetere reset ciechi. Dato completo in
[usb-preflight-2026-12-22.json](usb-preflight-2026-12-22.json).

L'ultima verifica esatta del binario resta25d53/SDKboot292 nella sessione53;
la successiva lettura di stato èboot296,prima del tentativo USB. Nessun upload
intermedio da questa sessione. Le precedenti annotazioni «nessun reset eseguito»
descrivono i tentativi21dicembre,non questa nuova prova22dicembre.


Checkpoint 22 dicembre 2026. DEC-R2-ROW-LOCK-OWNER-TRACE approvato nella delega
esplicita sul timing. Implementazione sperimentale, **default OFF, mai caricata**.
Nessuna nuova prestazione fisica o correzione del ritardo attestata.

## Perché serve

La precedente cattura fisica ha misurato 1001 µs fra ingresso e ritorno
nell'acquisizione di rm.lock nella stessa finestra tardiva. Non identifica
chi avesse il mutex, quando lo rilasciasse o il tempo di ripresa del Runtime.
Questa sonda separa tali osservazioni senza cambiare servizi o lock.

## Contratto e limiti

SBB_DIAG_R2_ROW_LOCK_TRACE richiede R2 e critical-window; publish-cost deve essere
OFF. Un solo mutex registrato immutabilmente; metadati atomici con generazione,
snapshot a un tentativo senza spin. Ogni detentore scrive soltanto mentre possiede
il mutex, compresa la registrazione immediatamente prima del Give. Nessuna
scrittura dell'ex detentore dopo Give. Runtime conserva un testimone con il
proprio waitID/epoch/deadline/Ready/ripresa: può differire dalla finestra globale
peggiore. Non attribuire a quella globale i dati di un ID diverso.

Record pubblico version1: intestazione16B e campione52B. Flag1 completo,
2 detentore osservato,4 rilascio correlato,8 non attribuito,16 tempo invalido.
Il rilascio è annotato **prima** dell'effettivo Give: il tratto successivo comprende
Give, scheduling, preemption e overhead, non è una misura esclusiva dello scheduler.
Core ignoto resta ignoto. Cancel/epoch ritirano candidati Runtime; non azzerano
il proprietario condiviso durante il lavoro. Reset nativo dopo join dei task.

Oggetti252B, BSS netta+248B, testo+1844B rispetto alla sonda finestra senza questo
osservatore; zero nuova IRAM, frame esistenti massimo+32B. Nessun task/heap/coda,
frequenza, priorità, stack, controllo o protezione cambiati. Costi di parete con
sonda ON non qualificano le prestazioni OFF. Massimo3 letture clock aggiuntive per
ciclo osservato Runtime,2 per gli altri detentori,zero sugli altri mutex.

## Verifiche completate

- 6 gruppi ASan/UBSan: critical_window, internal_bus, interpreter, row_lock_trace,
  row_manager, scheduler. Correlazione, assenza, wrap, cancel, epoch e ambiguità.
- 3 gruppi nativi: bus_log_threads, row_lock_trace, runtime_services_threads.
  Contesa reale fra thread; proprietario non correlabile dichiarato sconosciuto.
- 3 gruppi OFF: interpreter, row_manager, scheduler.
- SDK ON/OFF compilati; audit compilatore/protezioni/IRAM/risorse ON completati;
  SDK OFF con configurazione SDK identica e simboli della sonda assenti.
- Decoder tools/analyze_row_lock.py verificato con record sintetici: rilascio
  correlato, wrap, record ritirato, ID globale diverso, assenza e dati invalidi.
  Queste sono verifiche del decoder, non misure simulate delle prestazioni.

Il tentativo di build completa host OFF si ferma sul target fake
platform_services_hal per esp_attr.h mancante. I tre target pertinenti costruiti
esplicitamente e i rispettivi test passano; non dichiarare verde l'intera suite.
La fixture RowManager R2 inizializzava Scheduler senza il worker richiesto:
due fallimenti riprodotti anche con osservatore OFF. Ora la sola fixture prepara
il worker; nessuna guardia di produzione né asserzione rimossa.

Artefatto ON1433296B, SHA256
8310afaa82a1d4ad051b71acb1e662ed46ae636be4d5d7f4fb9d24fd517c68d0.
ELF a565e4e2327a6c66b17149c64bd5473f102795cc709738cff984a4bb1dc56c66.
Base64a67d7 e hash dei sorgenti modificati in candidate-build.json.
I report completati attestano solo il loro perimetro, non la prova MCU.

## Stato hardware e ripresa

Sessione54: apertura seriale, Hello timeout, chiusura senza upload. Sessione55:
nessuna porta trovata, nessuna apertura o upload. Anche dopo il ricollegamento
segnalato dall'utente, inventario IOUSB privo del dispositivo ESP;22dicembre ancora
assente. Il tentativo di recupero libusb si arresta al controllo d'identità:
**nessun reset eseguito**, nessun handle aperto. Controllo UI degli avvisi del Mac
interrotto per errore del servizio: nessun esito sulle autorizzazioni OS.

L'utente ora è assente e richiede recupero USB verificabile prima di altri upload.
Non procedere con caricamenti o reset ciechi. Ultima immagine fisicamente verificata
resta25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91,
SDKboot292 nella sessione53,60s+funzionali10s,Stop/Delete e16righe isolate.
Nessuna nuova lettura d'identità possibile dopo i ricollegamenti: il vecchio boot
non descrive necessariamente quello corrente. Nessun firmware caricato dopo.

Quando disponibile: rilevare nuovamente porta e UID B30962499065124; verificare
identità/Idle/righe/archivio, dimostrare recupero USB automatico sul riferimento
prima del nuovo flash. Poi un upload protetto con conferma SDK, cattura18s nota,
sonda aggregati solo inIdle e decoder. Non copiare massimi da finestre diverse.
Scrivere il piano della correzione prima del codice; la delega timing è già valida.
Confrontare sulla scheda60s e VM07 originale; conservare funzioni e soglie.
Consolidare/ripristinare riferimento esatto con identità e conferma SDK.

Snapshot locali e strumenti di banco: work/v1-r2-row-lock-2026-12-21 (non pubblicare
binari o dump). La cache SDK condivisa è ora R2/Q16/critical-window ON e nuova
sonda OFF: **non è la baseline prodotto**. Nessuna adozione/main/tag/CI attestata,
nessun criterio originale di accettazione chiuso. Timing e recupero USB restano aperti.
