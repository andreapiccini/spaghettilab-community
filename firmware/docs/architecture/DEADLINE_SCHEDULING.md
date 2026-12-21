# Scadenze e attese — stato del21dicembre2026

Priorità utente: consolidare il comportamento al millisecondo perV1, conservando la possibilità di precisione maggiore in futuro. Non è approvata una nuova tolleranza: i criteri originali restano invariati. [ProveR1](../../tools/evidence/2026-12-21-deadline-r1/README.md).

## Stato operativo

Riferimento25d53 sulla scheda,boot217,60s+funzionali passati. Il codiceR1 è presente ma l’opzioneSBB_EXPERIMENT_DEADLINE_TIMER è defaultOFF; non è qualificato/promosso. CacheSDK di banco possono conservarlaON: per un prodotto ordinario usare una build nuova o configurare esplicitamenteOFF, non affidarsi al default di una cache precedente. Nessun tag/main aggiornato da questa prova.

## Invarianti da mantenere

- hal_time_us e wake_us rimangono inµs/64bit; wait_until mantiene confronto low32bit e wrapD86. Non quantizzare o arrotondare richieste a1ms, non eliminare wait_us: obiettivo temporale e unità dell’API sono distinti.
- Timer/coda trasportano avvisi, non autorizzazioni ad anticipare. Runtime ricontrolla la scadenza e conserva proprietà esclusiva dellaVM, dei servizi, delle syscall e del lifecycle.
- InR1 un soloGPTimer one-shot core1, tabella autorevole32contesti, flagISR persistente e notifica alla codaRuntime esistente. Scadenze già passate gestite inRuntime; nessun programma/callback generico nell’ISR.
- Precedenza solo ai punti sicuri: un servizio/syscall in corso termina. Massimo7checkpoint/passaggio e64istruzioni per turno prioritario, normaleD10=1000 invariato. GuardieStop/debug/configurazione/isolamento eD85 prima dell’esecuzione; scadenze vecchie non riavviano programmi ritirati.
- Safety/I2C/core0/protezioni restano proprietari dei loro percorsi. Nessun busywait, task/coda nuovi o modifica dei timerSafety/System inR1. La sceltaInitIPC registra il timer sul core1 senza creare un nuovo contesto.

## Cosa è dimostrato e cosa manca

Prova breveVM07:100/100eventi100ms con calcolo entro±1ms,max750µs. Non basta per promettere1ms sempre. Un delay richiesto1000µs ha raggiunto2283µs sotto carico: ritardo aggiuntivo1283µs. Le misure racchiudono il syscall fra due lettureVM e includono costo del percorso; non sono latenza puraISR né tempi di un pin.

La varianteB costa−21,77% di calcolo utile nel programma scelto.312Bdata/BSS,316BcodiceIRAM aggiuntivo (compreso nel testo7312B), delta nettoheap248B osservato; ISRcore1 e stack verificati nei rapporti. Tenere distinti dati, codiceIRAM, heap e margini del carico realmente provato. Nessuna garanziaµs o qualifica di periferiche implicita.

## Evoluzione

[Backlog di consolidamento](../backlog/TIMING_CONSOLIDATION.md): individuare gli outlier e il costo del percorso prima di adottareR1. Un’eventuale separazioneVM/manutenzione in task o una nuova politica di attesa richiedono un piano sui nuovi contratti: non spostare servizi o eseguireVM dall’ISR per aggirareC1. Per impulsi/bitstream precisi usare e qualificare le periferiche dedicate; il ritardo software non certifica un driverLED.

## Aggiornamento: specializzazione locale e scadenza nota

La stessa politica compilata costante nei due cicliVM recupera9,13% di calcolo
utile suR1B, senza nuovi stati/contratti né modifica dei budget1000/64 o delle
guardie; resta−14,63%contro25d53. Non è miglioramento uniforme delle latenze.
Scadenza assoluta relativa nota:4/1000riprese oltre1ms,max+1411µs; lettura
precedente anticipata ma prima di alcune istruzioni del syscall. Nessun
anticipo osservato; causa non attribuita. [Prove](../../tools/evidence/2026-12-21-deadline-vm-specialized/README.md).
R1 e specializzazione restano sperimentaliOFF. [Sonda successiva](PROPOSED_DEADLINE_OUTLIER_TRACE_2026-12-21.md)
richiede conferma prima di implementare i nuovi contratti diagnostici.
