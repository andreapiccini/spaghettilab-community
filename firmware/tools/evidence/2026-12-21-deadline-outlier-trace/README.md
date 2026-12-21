# Sonda scadenze — fase1,21dicembre2026

DEC-DEADLINE-OUTLIER-TRACE-20261221 approvata dall’utente dopo piano e chiarimento («ok puoi prosegure per risolverlo?»). Implementata solo la fase1, varianteSBB_DIAG_DEADLINE_TRACE defaultOFF e dipendenzaR1; altri profilatori esclusi daCMake. Nessuna modifica funzionale dello scheduling, delle soglie o della sicurezza. Fase2 non implementata in questo checkpoint.

## Risultato fisico

SchedaB30962499065124, solaUSB, senza peer/carichi/matrice,240MHz/SDKDebugOg protetto/progettoPerformanceO2. Immagine525040ec460769505a8e3b844555f457c66a7ceda7e53e4499c36f73c10884ee,1423952B,boot219. Stessa immagine/boot/programmaperOFF/ON:30sOFF+30sON,1000campioni ciascuno, calcolo concorrente. Warmup2s dopo gate, attesa iniziale del programma10s separata; nessun debugger durante le finestre. Programma pubblica argomento diwait_until ricostruibile e timestamp della lettura dopo ilwait; ISA/protocollo invariati. Il programma aggiunge una pubblicazione rispetto al checkpoint precedente, quindi non confrontare direttamente i suoi iter/s con programmi diversi.

| Gate sonda | Mediana dopo scadenza | p99 | Massimo | Oltre1ms/1000 | Calcolo utile |
|---|---:|---:|---:|---:|---:|
|OFF|343µs|688µs|1387µs|2|38458,10iter/s|
|ON|322µs|744µs|1924µs|1|38531,76iter/s|

VariazioneON/OFF+0,19%, compatibile con variazione fra finestre: non dichiarare vantaggio della sonda o un costo esattamente nullo. Non sono percentualiCPU per-core; costo fisso compilato e dinamico del gate distinti. Nessun anticipo osservato. Numero ridotto di outlier in finestre brevi: non dedurne una frequenza massima garantita o stabilità generale.

## Intervallo localizzato sul campione tardivo

La sonda ha osservato50619ingressi a lock suCore1 duranteallarmi classificati brevi alla nuova armatura (positivi≤2000µs), inclusa la fasepending fino al ritiro. Nessun overflow/intervalloambiguo. Il singolo intervallo peggiore misura1398µs attorno a xSemaphoreTake in health_supervisor_is_stopping, health_supervisor.c:156. Il mutex èhealth.lock. ELF esatto identificato nel manifest/snapshot; risoluzione offline conaddr2line, nessuna funzione chiamata dal debugger.

| Evento | Tempo low32µs | Rispetto alla scadenza |
|---|---:|---:|
|Scadenza esatta del campione406|81081240|0|
|UltimoIRQ advisory prima/dopo il lock|81081229|−11µs|
|Inizio intervallo attorno alla presa del lock|81081284|+44µs|
|Fine intervallo|81082682|+1442µs|
|Prima letturatime_now dopo ilwait|81083164|+1924µs|

La scadenza salvata dalla sonda coincide esattamente con quella pubblicata dal campione406. Dopo l’intervallo restano482µs fino alla letturaVM. I1398µs comprendono anche possibile descheduling, interrupt e piccolo costo della sonda: **non provano1398µs esclusivi di contesa**, né identificano il proprietario che deteneva il mutex. TimestampIRQ advisory senza certificazione della generazione; un IRQ lievemente anticipato è previsto dal confronto di contatori indipendenti e viene ricontrollato inRuntime, non autorizza una ripresa anticipata. Nessuna pretesa di latenza puraISR.

Il dato localizza un contributo dominante su questo campione, non tutte le cause di ogni outlier. La [correzione proposta](../../../docs/architecture/PROPOSED_HEALTH_STOP_ATOMIC_2026-12-21.md) rende atomica l’unica fonte dello stato di arresto e conserva il controllo, evitando il mutex nella sola query. **Piano distinto successivamente approvato («Approvo la correzione proposta»), non ancora implementato in questo checkpoint**; l’effetto va misurato, non considerato già certo. Nessuna riduzione della frequenza dei controlli, del watchdog o delle capacità autorizzata qui.

## Risorse e correttezza

Dati statici totali+384B rispetto25d53:312BR1+72Bsonda. Testo+8736B incl512BIRAM (+196BIRAM sul checkpoint precedente); codice e dati riportati separatamente. SDKconfig byte-identico, compiler audit/IRAM/checksum/frame/budget passati. ISRtimestamp chiama esp_timer_get_time inIRAM, store32bit diretto: disassembly verificato; nessun log/allocazione/callbackVM aggiunto nell’ISR.

Snapshot separato dopoStop/Delete:Runtime watermark13256B su16377B osservabili (16KiB allocati),heapnetto248B,IRQcore1; halt0,1649s,core ripresi. Non è picco di tutte le funzioni. DumpRAM e logdebugger privati esclusi.

11gruppi normaliON+11ASan/UBSanON passati;11gruppi normali conR1/sondaOFF passati. Cinque nuovi casi: gate conOFFesplicito e applicazioneRuntime, validazione bulk, esclusione dei timerlunghi/ritirati, massimo/IRQadvisory ewrap/saturazione. Sono regressioni di correttezza, non misure dei tempi della scheda. Nessuna nuovaCI, suite completa/fourSDK/nativa o qualifica di periferiche attestata. Correzioni di preflight documentate inpreflight-corrections.json; nessun controllo indebolito.

## Riproduzione e seguito

verify.py ricontrolla offline record, hash, coppie/sequenze e calcolo dai datiMCU; non è una simulazione né una nuova prova fisica. Programma sorgente/SBP/mappa inclusi. Il gate usa soltantoWARN/INFO diGenerator7, mantenendo logERROR disponibili; nel banco il generatore non è attivo. Gli scrittoriComm inoltrano solo richieste atomiche, Runtime applica cambio/reset. Startup/reload non attivano da soli la cattura. Rimangono tutti i lock operativi.

Ripristino intermedio25d53 esatto/SDKconfermato,boot220,60s+funzionali passati: vedereintermediate-restore-*.json. Sessione29 eUSB mantenute aperte per il nuovo esperimento atomico appena approvato; nessun programma attivo,16righe isolate. La chiusura finale sarà nel rapporto successivo. Il rapporto non chiude nessuno dei256criteri o106ticket originali e non promuoveR1/sonda nel prodotto. Nessun main/tag. Se approvata la correzione funzionale, confrontarla sulla scheda e mantenere solo un beneficio verificato; se inconclusiva, resta la fase2 diagnostica già approvata, senza altri cambi funzionali impliciti.
