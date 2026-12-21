# R1 — cicli VM specializzati e localizzazione degli outlier

21 dicembre2026. Seguito della richiesta di continuare suR1 e risolvere il problema verificato. Specializzazione locale, senza nuovi contratti: la stessa turn_loop.inc viene compilata con politica costante nei percorsi1000istruzioni/preemption e64istruzioni/priorità. API, guardie, intervallo64istruzioni, stati, capacità32contesti, timer, sicurezza e priorità invariati. Gli altri casi e debug mantengono il percorso precedente. FlagR1 sempre defaultOFF: codice conservato solo come esperimento, non soluzione qualificata o adozione nel prodotto.

## Misura fisica e risultato

SchedaB30962499065124, solaUSB, senza carichi/peer/matrice;240MHz, SDKDebugOg protetto, progettoPerformanceO2. Immagine051ef91f687695d151dd141500dd9f8ae59512b7fb016d28959a935dc4d99203,1423472B,boot216. Tutti gli altri profilatoriOFF. Stesso programma/configurazione/carico delle [prove precedenti](../2026-12-21-deadline-r1/README.md), riferimento riusato con boot diverso, non rimisurato.30s solo+30s calcolo concorrente,1000campioni per richiesta e condizione; attesa iniziale10s separata perD16. Nessun debugger durante le finestre.

| Richiesta sotto calcolo | Mediana | p99 | Massimo |
|---|---:|---:|---:|
|1µs|253µs|715µs|1316µs|
|100µs|289,5µs|740µs|1699µs|
|1000µs|1358µs|1661µs|2008µs|
|wait_ms1|1368,5µs|1654µs|2517µs|

Sono intervalli fra letturetime_now che racchiudono il syscall, includono setup/ripresa/misura. Nessun intervallo inferiore alla richiesta osservato. Coppia senza attesa:mediana3µs,max2111µs sotto calcolo; non sottrarre massimi o costanti arbitrarie. Tutti i campioni e quantili inbench.json e record grezzi. Nessuna precisione elettricaGPIO o latenza puraISR deducibile.

Calcolo utile37050,70iter/s contro33950,21diR1B: **+9,13%**. Rispetto al riferimento43399,46: **−14,63%** (prima−21,77%). Miglioramento del programma di banco, non percentualeCPU per-core e non somma di risparmi storici. Non tutti i quantili temporali migliorano: il problema1ms resta presente.

## Prova con scadenza assoluta nota

Stessa immagine/boot216,30s relativi+30s periodici,1000campioni ciascuno, entrambi con calcolo. wait_until riceve un valore esplicito, non ricostruito dal tempo totale del syscall. Prima misura poche istruzioni PRIMA dell’ingresso effettivo nella chiamata; ultima misura dopo la ripresa. Quel breve tratto non osservato impedisce di attribuire con certezza la causa al timer o a una fase successiva al syscall.

- Relativo daora+1000µs: ultima lettura precedente sempre−997…−980µs dalla scadenza; ripresa mediana+340µs,p99+646µs,max+1411µs. **4/1000oltre+1000µs**. Nessun anticipo.
- Periodico con scadenza+=1000µs: mediana+309µs,p99+941µs,max+1373µs;6/1000oltre1ms.109/1000già in ritardo all’ultima lettura precedente, compresi tutti i6outlier: contiene recupero di arretrato, non isolare quei casi come nuovi guasti del timer.

Programmi/mappe, coppie prima/dopo, sequenze1000→1 e record inabsolute/. Nessun timestamp effettivoISR acquisito in questa prova. La causa resta aperta. [Proposta diagnostica](../../../docs/architecture/PROPOSED_DEADLINE_OUTLIER_TRACE_2026-12-21.md) **da confermare e non implementata**: osservare attese dei mutex/IRQ ed eventualmente ingresso/ripresa effettivi prima di cambiare scheduling o proprietà.

## Risorse e regressioni

312Bdata/BSS invariati,8284Btesto rispetto25d53 (+972B rispettoR1B), di cui316BIRAM invariati. ConfigurazioneSDK identica, guardie compilatore/IRAM/checksum/frame/budget passate. Snapshot separato dopo le prove:heapnetto248B,IRQcore1,Runtime13208B watermarkliberi su16377B osservabili (16KiB allocati),halt0,1699s,core ripresi. Non è picco di tutte le funzioni. DumpRAM/logdebugger privati esclusi.

9gruppi normaliON e9ASan/UBSanON passati (AppleClang21). Test di equivalenza esistente copre i due percorsi specializzati confrontando il contesto completo. OFF già verificato perR1 nel checkpoint precedente, non rieseguito qui; il nuovo codice è interamente sotto flag. Nessuna nuovaCI, suite integrale/nativa/four-SDK o qualifica periferiche attestata.

## Stato finale e ripresa

Riferimento esatto25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91 ripristinato con confermaSDK,boot217.60s stabili, comandiFREE/capture invalida e programma10s passati, Stop/Delete;Empty/Idle e16righe isolate. Sessione28chiusa,porta chiusa. Nessun readback finaleflash/journal completo attestato. Nessun main/tag o criterio originale chiuso.

Eseguireverify.py per controllo offline dei dati acquisiti, non simulazione o nuova prova fisica. source-manifest.json identifica base1989c5e e hash esatto del sorgente compilato; la cacheSDK privata conservaR1ON, quindi non usarla come build prodotto senza disattivazione esplicita. Prossimo passo dipendente: approvazione del piano diagnostico, poi60sOFF/ON e analisi. Nessuna ulteriore modifica architetturale approvata da questo rapporto.
