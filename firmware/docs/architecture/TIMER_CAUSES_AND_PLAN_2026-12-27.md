# Timer: cause accertate, TODO e piano delle modifiche

## Stato attuale

Due correzioni sono state provate e ripetute sulla scheda. L'ultima candidata normale è `3dab8419`, preset `timer-post-scheduler-candidate`, senza sonda diagnostica. Nei due minuti: **77.407 attese, extra medio 7,096632 µs, massimo 55 µs**. Restano 1.326 eventi oltre 10 µs: l'obiettivo di tutti i picchi sotto 10 µs è aperto.

La scheda è stata lasciata in Standby, programma vuoto, 16 righe FREE, radio spente e log INFO. Conferma SDK e controllo finale di 10 s passati, boot 723, crash 0. Nessun debug JTAG dopo l'ultimo ripristino normale e caricamento della candidata. Owner USB esclusivo 156, dopo comando 7, prossimo 8.

## 1. Motivi dei picchi: cosa sappiamo e cosa no

### C1 — lavoro del recorder anche quando è inattivo

**Accertato nel codice:** `meter_round()` chiama capture, recorder, frequenza e stream; il controllo della scadenza avviene prima e dopo il giro completo. Il recorder inattivo arrivava comunque al controllo della coda comandi.

**Accertato nella prima traccia:** gli otto eventi maggiori attraversavano Meter, senza acquisizioni attive. Il callback era già arrivato, ma la VM diventava pronta dopo il giro. Nell'evento diagnostico da 59 µs, circa 50 µs dopo scadenza ricadevano negli intervalli recorder/frequenza/stream. Queste durate includono cache, interrupt e marcatori: non sono tempi CPU esclusivi.

**Verifica causale:** evitando soltanto il percorso del recorder completamente inattivo, la media normale passa da 7,490191 a 7,149779 µs, gli eventi oltre 40 µs da 154 a 12 e il lavoro utile aumenta circa del 3%. Il beneficio è ripetuto in due finestre. Questo conferma il contributo di lavoro inutile, **non** che il recorder spiegasse ogni picco. Il massimo di questa variante era ancora 64 µs.

### C2 — manca un controllo della scadenza dopo il turno ordinario VM

**Accertato nella nuova traccia:** tutti gli otto eventi maggiori della candidata C1 attraversano questa sequenza:

`interrupt anticipato → fine turno VM → servizio dispositivi → controllo scadenza → ripresa VM`

Il callback arriva circa 63–67 µs prima della scadenza. Il turno VM termina prima della scadenza; il firmware entra poi nel servizio dei dispositivi, che negli eventi osservati dura 73–101 µs e occupa 46–63 µs oltre la scadenza. Dal momento «programma pronto» alla lettura della VM restano circa 5,4 µs.

**Accertato nel codice:** fra `scheduler_round()` e il secondo `device_registry_round()` manca il checkpoint che è già presente dopo Registry. Le opzioni RegistryWorker e VMPublishWorker sono OFF nel profilo misurato: è il percorso diretto. Non attribuiamo l'intera durata al mutex, alla cache o a un particolare controllo interno: questa suddivisione non è dimostrata.

**Correzione mirata:** aggiungere il checkpoint esistente fra i due passaggi:

`interrupt anticipato → fine turno VM → controllo scadenza/ripresa VM → servizio dispositivi`

Il servizio resta eseguito. Nei due minuti senza sonda il massimo osservato scende da 64 a 55 µs, la media migliora leggermente e CPU/lavoro utile non peggiorano. Non è una garanzia worst-case.

### C3 — residui attuali fino a 55 µs

**Da accertare:** la posizione esatta dei sette eventi oltre 40 µs nella candidata finale e la causa degli altri eventi oltre 10 µs. Non sono stati tracciati individualmente sull'immagine finale, quindi non vengono assegnati automaticamente a Registry, Meter, cache o interrupt.

Il precedente evento normale da 64 µs non è ricostruito retroattivamente dalla sonda: sono finestre e immagini diverse. Le sonde localizzano classi di eventi riprodotte, non tutti gli eventi storici.

## 2. TODO ordinato

- [x] Conservare tracce appaiate e distinguere misura, codice e ipotesi.
- [x] Verificare ingresso comandi, proprietà degli stati, cancellazione e risposte del recorder.
- [x] Provare C1 per 60 s e ripeterla; controllare registrazione attiva e scaricamento.
- [x] Tracciare nuovamente prima di scegliere una seconda modifica: causa C2 individuata.
- [x] Documentare piano C2 prima del codice e conservare checkpoint di ritorno.
- [x] Applicare C2, due prove fisiche da 60 s, confronto di media/picchi/CPU/lavoro utile.
- [x] Verifiche mirate di scheduler, dispositivi, debug e Entry; registrare anche il limite del test con memoria compatta, senza nasconderlo.
- [x] Ripristinare protezioni normali dopo la diagnostica e verificare lo stato finale.
- [ ] Localizzare i residui C3 sulla candidata finale, prima di altre modifiche.
- [ ] Separare, dove necessario, lavoro del servizio da interruzioni/cache con prove controllate; non dedurre tempi esclusivi da intervalli di fase.
- [ ] Proporre la prossima correzione solo sulla causa così dimostrata, poi confronto fisico e regressioni pertinenti.

Questi punti appartengono all'ottimizzazione del timer già richiesta: non aggiungono condizioni alla checklist fissa dei 20 collaudi USB/rete.

## 3. Piano applicato e invarianti

### C1 — guardia del recorder inattivo

Riutilizzato `meter_recorder_runtime_idle()`: ritorno rapido soltanto con active=0, commandClaimed=0, subscribed=0, reply inattiva e download NONE. Il produttore pubblica il claim atomico prima di accodare e sveglia Runtime dopo l'accodamento; mantiene il claim fino alla risposta. Se una richiesta arriva dopo il controllo, il giro successivo la serve, come nel precedente caso di arrivo dopo un controllo coda vuoto. Risposte in backpressure, pulizia iscrizioni e download DRAIN/SEND mantengono il percorso originale.

Nessun nuovo stato, API, heap, task, lock o frequenza. Flag `SBB_EXPERIMENT_RECORDER_IDLE_GUARD`, default OFF; preset derivata dal riferimento Rows. Ritorno esatto `20fe2cc4` conservato. Commit checkpoint `1b082c8`.

### C2 — checkpoint prima del servizio dispositivi

Una chiamata a `runtime_deadline_checkpoint()` dopo il ritorno di `scheduler_round()`, nel ramo non in arresto. Mantiene controlli di stop, ammissione, generazione, comandi e limiti del dispatcher. Nessun servizio rimosso, frequenza ridotta o capacità modificata. Introduce un confine di scheduling autorizzato dalla delega temporale dell'utente; il piano precedente alla prova è conservato nelle evidenze.

Flag `SBB_EXPERIMENT_POST_SCHEDULER_CHECKPOINT`, default OFF, richiede Runtime R2 e timer hardware. Rischi valutati: costo per giro e precedenza concessa alla VM prima di Registry. Misurati esplicitamente CPU e lavoro utile; rollback esatto `a6c54747` conservato.

RAM statica aggiunta: **0 B** per entrambe le correzioni. Blocco IRAM selezionato: **8.007/8.192 B**, invariato. Frame Runtime 48 B invariato nell'ELF; non è una misura del massimo stack di ogni cammino. Nessun clock, soglia di sicurezza, stack assegnato, buffer, formato, ISA, protocollo, protezione SDK, bootloader o eFuse modificato. Default v1 invariati; nessun tag o promozione generale.

### Prossimo piano C3

Congelare una nuova traccia appaiata sulla candidata finale, con marcatori minimi e budget esplicito, poi classificare i maggiori eventi e contare timeline invalide. Un intervallo lungo non basta per accusare un lock o la cache: confrontare percorsi controllati prima di intervenire. Durante le prove non togliere funzioni. Dopo la diagnostica ripristinare il normale protetto e misurare senza sonda. Una variante per volta, 60 s, stesso pacchetto/carico/radio; conservare anche tentativi peggiorativi. Nessuna correzione C3 è ancora applicata.

## 4. Risultati normali confrontabili

Due finestre da 60 s per colonna, stessa scheda, pacchetto `fd32c056`, VM temporizzata più peer di calcolo/pubblicazione, Wi-Fi e BLE READY senza traffico dati radio né acquisizioni ADC attive. Tempi misurati dal clock VM: non precisione di un'uscita GPIO. CPU aggregata media sui due core, non per-core.

| Misura | Riferimento C | Dopo C1 | Dopo C2 |
|---|---:|---:|---:|
| Attese | 75.591 | 77.414 | 77.407 |
| Extra medio µs | 7,490191 | 7,149779 | 7,096632 |
| Massimo osservato µs | 59 | 64 | 55 |
| Eventi oltre 10 µs | 2.781 (3,679%) | 1.645 (2,125%) | 1.326 (1,713%) |
| Eventi oltre 40 µs | 154 | 12 | 7 |
| Eventi oltre 60 µs | 0 | 1 | 0 |
| Lavoro utile, giri/s | 37.296,72 | 38.413,95 | 38.447,64 |
| CPU aggregata % | 90,028 | 89,887 | 89,648 |

Nessun anticipo o crash nelle quattro nuove finestre. La differenza CPU è piccola: non dimostra un preciso risparmio per core. La media finale è circa 0,394 µs inferiore al riferimento iniziale, il lavoro utile circa +3,09%. La massima latenza osservata migliora, ma il target di tutti gli eventi sotto 10 µs non è raggiunto. Il PASS generico del runner non equivale al raggiungimento di quel target.

## 5. Funzioni verificate e limite del test host

C1: 17 casi recorder UBSan passati sia con storage originale sia con storage compatto selezionato. Prova fisica su 16 reti per 61,1 s: 5.241 record contigui, valori/cursori coerenti, download completo e suffisso, rifiuto cursore futuro e riuso. Non è una qualifica della frequenza nominale della fixture.

C2: 75 casi UBSan di scheduler, device_registry e debug_control passati. Entry: 9/10 nel profilo compatto; il caso fallito pretende almeno 1.843.200 B allocati, mentre il profilo ne usa 1.834.668. Lo stesso fallimento, con identici numeri, è riprodotto con il nuovo checkpoint OFF. Nel profilo di allocazione originale atteso dal test, con checkpoint ON, Entry passa 10/10. Nessun test o soglia è stato modificato per ottenere PASS. Questo limite di compatibilità del test resta documentato; non dichiarare tutti i gruppi verdi nel profilo compatto.

Otto casi fisici di debug passati: breakpoint condizionale e conteggio, snapshot in pausa, progresso indipendente del peer, step, log-only, rifiuti previsti e watchpoint con cattura digitale correlata da 10.000 campioni. Nessuna precisione elettrica attestata. Stile 548 file C/header/frammenti e 70 Python verificato.

Sono regressioni mirate, non una nuova qualifica completa di tutte le funzioni del firmware.

## 6. Evidenze e ripresa

- [C1: confronto e regressioni](../../tools/TIMER_RECORDER_IDLE_2026-12-27.md).
- [Sonda C2, sorgente e dati](../../tools/evidence/2026-12-27-recorder-residual).
- [C2: risultati finali, piano preventivo e patch](../../tools/evidence/2026-12-27-post-scheduler).
- [Ripresa operativa](../../tools/RESUME_FLASH_TIMING_2026-12-26.md).

La USB si è bloccata dopo la diagnostica e dopo un tentativo di ritorno normale. I fallimenti sono conservati: trasferimento completo ma Hello dopo riavvio assente, singolo reset debug fallito con LIBUSB_ERROR_IO. Dopo il ricollegamento fisico confermato dall'utente, il riferimento normale è stato ricaricato, confermato SDK e verificato (boot 722); poi caricata C2 e verificata fino al guard finale (boot 723). Non resta una sonda installata.

La sonda C2 ha 123 timeline non coerenti contate, nessun unmatched e flag validi per gli otto massimi. I suoi tempi non sostituiscono le misure normali. Un'etichetta observerOFF ereditata nel provenance grezzo del wrapper è errata per quell'immagine diagnostica: chiarimento conservato separatamente, valori grezzi immutati. Nessun nuovo messaggio Claude oltre CLAUDE-086; analisi e risultati comunicati tramite registro condiviso.
