> **Stato corrente:** riferimento normale R13 confermato e misurato su 3 minuti: 124.764 campioni, media 6,996818 µs, massimo 34 µs. Target medio e massimo <10 µs aperto. R18b/R24/R28 non adottate; R29b (lookup servizi) in prova. [Sintesi e ripresa leggibile](../../tools/TIMER_DIAGNOSIS_RESUME_2026-12-27.md). Le sezioni sotto sono cronologia; per azioni USB leggere prima lo stato macchina.

> **Stato hardware: BLOCCO USB, firmware avviato non confermato dopo il ritorno OTA.** Codice selezionatoR13; R15/R16scartate, R17solo preparata e rimossa dal sorgente. [Ripresa e ordine operativo](../../tools/RESUME_FLASH_TIMING_2026-12-26.md).

> **Riferimento normale corrente R13:** 83.184 attese su due minuti, extra medio6,995925µs, massimo30µs,691oltre10. **Target medio e massimo strettamente<10µs ancora APERTO.** Media circa7µs; il massimo dello screening non è una garanzia worst case. Nessuna funzione rimossa o soglia allargata.

# Timer: cause accertate, TODO e piano delle modifiche

> **Stato corrente:** candidato normale R9 (5f91fa98), media7,000866µs,
> massimo36µs in82.019attese. Il target è **media e massimo osservato entrambi
> strettamente sotto10µs**: media raggiunta, massimo aperto. Le sonde temporanee
> sono conservate separatamente e non sono risultati del profilo normale.
> Ultimo ripristino normale confermatoSDK eguard70,boot742/crash0.
> I paragrafi iniziali successivi sono cronologia; prevale questo stato.


> **Ciclo atomico in corso, non chiuso.** R5 risvegli a bit non adottata: un picco aggiuntivo da 1.440 µs nella ripetizione. R6 debug inattivo confermata in due minuti e regressioni mirate; normale `5c8a232e`, media 7,062453 µs, massimo 53 µs, 1.145 eventi oltre 10 su 78.827. CPU aggregata 89,972%, sostanzialmente uguale al controllo R3 contemporaneo; lavoro utile +2,17%. Nessuna RAM statica aggiunta. Guard fresco passato, boot 732, crash 0. Il residuo richiede nuova localizzazione sul candidato, senza chiudere l'obiettivo sotto 10 µs.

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

### C3 — ciclo atomico sui residui: localizzazione in corso

Andrea richiede di continuare senza chiudere il ciclo per un risultato parziale. Il riferimento normale resta3dab8419. La prima tracciaR4b, letta tramite i log dopo la prova senzaJTAG, ha37.014attese e massimo48µs:cinque degli otto massimi attraversano Scheduler ordinario,unoRows,due debug. Il dettaglioR4c distingue due massimi nella richiesta publish,cinque neldebug eunoRows. Sono classi riprodotte con sonde,non una ricostruzione retroattiva del55normale.

Nel maggiore eventoR4c,publish prosegue per33,48µs dopo la scadenza,poi terminano il frammento,la contabilità e il riarmo prima della ripresa;pronto→clock circa5,46µs. Non è ancora dimostrato quale parte interna di publish consumi queltempo:la cattura successivaR4d distingue selezione,commit e distribuzione. Gli altri rami restano nella lista e non sono eliminati dai test.

La lettura via log produce594parole complete;il primo lettore aveva la categoria sbagliata,corretta dalheader generato(Scheduler20). Dati recuperati senza ripetere il minuto,duplicati identici verificati e fallimento conservato. Ritorno normale dopoR4b eR4c:confermaSDK,nessun bloccoUSB segnalato. Questo non prova cheJTAG fosse la causa dei blocchi precedenti.

Piano e budget del ciclo in [DEC-TIMER-RESIDUAL-ATOMIC](PROPOSED_TIMER_RESIDUAL_ATOMIC_2026-12-27.md). Non applicare una correzione interna prima di localizzare il relativo tempo. Obiettivo di chiusura:nessun evento osservato oltre o uguale a10µs nelle prove normali di conferma sul carico definito,media/CPU/lavoro utile conservati e regressioni pertinenti positive;non garanziahard real-time universale.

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

## Aggiornamento del ciclo atomico: R4–R6

Le tracce R4b/R4c/R4d sono conservate, con sorgente/configurazione e report completo, e sono lette dopo la prova tramite i log: nessun halt JTAG. La fase finale dei risvegli di publish visita 48 destinatari nel codice attuale;64 è il numero di bit della maschera. La prima comunicazione aveva confuso i due numeri, poi corretti dal contratto dell'header.

R5 attiva il percorso esistente di enumerazione dei bit. Prima prova: media7,033283/max47; ripetizione: media7,079503/max1440, due eventi oltre100 e uno oltre1000. Non adottata. Il successivo controllo R3 esatto dà media7,101317/max49/CPU89,981%: la piccola differenza CPU iniziale non è attribuita con certezza aR5. Il picco1440 rimane un dato reale del tentativo scartato, non eliminato dal calcolo né attribuito senza traccia.

R6 usa soltanto DEBUG_EMPTY_GUARD sullaR3, con BUS_WAKE_BITS esplicitamenteOFF. La guardia include mailbox,trigger,risposte,notifiche,allocazioni,snapshot,reconfigurazione e epoche; ogni lavoro o cambio richiede il percorso originale. La coda dell'ultima watch viene svuotata dopo la disabilitazione serializzata con i publisher. Nessuna nuova cache o capacità persa. Due60s:39.368/media7,059388/max44 e39.459/media7,065511/max53. Insieme78.827/media7,062453/max53/1.145oltre10/2oltre40/zeroanticipi/crash. Lavoro39.121,09giri/s contro38.290,53delcontrollo contemporaneo, CPU89,972contro89,981%. BloccoIRAM selezionato8.007B invariato, RAMstatica+0.

R6: tre gruppi UBSan debug_condition/debug_control/watchpoints passati, anche la prova con Comm/Runtime/Safety/System concorrenti. Otto casi fisici debug e successiva riaggiunta watchpoint con generazione2 e cattura correlata passati. Guard fresco10s passato. Non è qualifica integrale o prova di tutti gli eventi sotto10µs.

Due vecchi guard di ritorno(17 e22) erano bloccati dal controllo «output già esistente» perché la copia delle cartelle aveva incluso una ricevuta precedente. Le copie sono etichettate come NON valide; i ripristini16/21 avevano proprie confermeSDK e controlli di sola lettura ai boot727/729. I nuovi guard usano cartelle vuote, con risultati freschi. Le catture temporali conservano i propri dati iniziali/finali e non sono qualificate dalle ricevute copiate.

Prossimo passo: traccia sul normaleR6, con dettaglio del percorso righe già osservato e controllo degli altri rami. Nessuna nuova correzione prima dei dati. La sessione continua fino al criterio definito o a un blocco fisico non recuperabile.


## Nuova localizzazione R7: giro righe dopo il controllo della scadenza

La traccia sulla candidata R6 contiene 38.401 attese, 709 oltre 10 µs e 5 oltre
40 µs. Gli otto massimi hanno una timeline valida; altre 354 timeline non valide
sono contate e conservate. Sei degli otto massimi attraversano il gestore delle
righe, due lo Scheduler ordinario. La sonda altera il costo: la sua media di
7,218093 µs non si confronta come beneficio con il firmware normale.

Nel massimo da 53 µs, l'interrupt arriva a −64,47 µs mentre la fase indicata è
il controllo della scadenza. Poi inizia il giro righe. La VM diventa pronta a
+47,55 µs e legge l'orologio a +53 µs. La ripresa pronta→orologio costa 5,45 µs.
Il ritardo maggiore è dunque precedente alla disponibilità della VM.

| Tratto osservato | Durata inclusiva | Termine rispetto alla scadenza |
|---|---:|---:|
| Impostazione VPORT | 20,30 µs | −26,94 µs |
| Completamenti e fault | 17,40 µs | −9,54 µs |
| Controllo epoca Safety | 29,46 µs | +19,92 µs |
| Ammissione lavoro pendente | 3,53 µs | +23,45 µs |
| Ripristino righe | 16,41 µs | +39,86 µs |
| Ritorno al chiamante | 3,76 µs | +43,62 µs |
| Controllo scadenza e ripresa | 9,38 µs | +53,00 µs |

**Causa accertata del percorso:** esiste una finestra fra la lettura iniziale di
`pending` e l'ingresso nel servizio successivo. L'interrupt può arrivare in
quella finestra; il servizio termina prima che il checkpoint successivo riprenda
la VM. Non è dimostrato che i 29,46 µs siano attesa di un mutex: il getter
principale dell'epoca usa già una lettura atomica in questo profilo. Le durate
includono interruzioni, accessi alla memoria e costo della sonda.

**Correzione R8 da provare:** riunire i controlli del caso senza lavoro in un
prefisso breve, senza saltare completamenti, fault, cambi di epoca o richieste.
Il corpo completo resta disponibile quando necessario. Il piano dettaglia
proprietà del primo completamento copiato, limite di 32, rischi, regressioni e
ritorno esatto alla R6. Nessun risultato fisico R8 è ancora attestato.

La sonda R7 è archiviata, rimossa dal sorgente attivo e sostituita sulla scheda
dalla R6 normale: conferma SDK e nuovo guard 41 passati. Il target resta aperto.


## R8 — miglioramento confermato, residuo ancora aperto

Il prefisso delle righe riunisce i controlli del caso senza lavoro. Consuma al
massimo lo stesso numero di completamenti e applica il primo dopo le impostazioni,
come prima. Fault, richieste e cambi di epoca conservano il percorso completo.
Non concede ammissione alle righe e non modifica verifiche fisiche o Safety.

| Confronto normale, due finestre da 60 s | R6 | R8 |
|---|---:|---:|
| Attese osservate | 78.827 | 82.248 |
| Extra medio | 7,062453 µs | 7,021447 µs |
| Extra massimo | 53 µs | 38 µs |
| Oltre 10 µs | 1.145 | 897 |
| Lavoro utile del peer | 39.121,09 giri/s | 41.401,07 giri/s |
| CPU aggregata occupata | 89,972% | 89,009% |

Nessun anticipo o crash. RAM statica aggiuntiva zero; catena dello stack +48 B,
entro 64 B previsti. Codice veloce selezionato 8.155/8.192 B inclusi letterali e
allineamenti. Nessuno stack allocato o buffer ridotto. SDK invariato.

Passano tre gruppi UBSan (righe, Safety, Scheduler), due test con task concorrenti
(isolamento e shutdown I2C), il nuovo caso di completamenti sulla coda locale e
otto casi fisici di debug/cattura. Il primo avvio della prova debug era fallito
prima dei comandi per due asset non copiati: errore conservato, poi asset copiati
e nuova esecuzione positiva. Guard finale nuovo positivo, boot735/crash0,
Standby/programma vuoto/16FREE/radioOFF/INFO.

Immagine c4e18959622444d487c7348646a3cdac38d479ab37ef82d30e3c239160b55054,
preset `timer-row-empty-prefix-candidate`, default della modifica OFF. È un
checkpoint utile, non la soluzione del target di tutti i picchi sotto 10 µs.
Il residuo normale da38 µs non è ancora attribuito a una specifica istruzione;
la precedente traccia ha anche eventi Scheduler/publish da affrontare.
Evidenze: tools/evidence/2026-12-27-row-empty-r8. Ritorno esatto alla R6 5c8.


## R9 — eliminato il giro dei destinatari vuoti

`publish` conserva il ciclo originale dei48destinatari quando deve notificare
qualcuno o segnalare overflow. Quando entrambe le maschere sono vuote evita
soltanto quel lavoro senza effetti. Callback, osservatori, inoltri e commit restano
invariati. R5 con enumerazione ctz resta separata e non adottata.

Due60s normali: **82.019attese, media7.000866µs, massimo36µs,
737oltre10µs**, zero anticipi/crash. Lavoro utile41501.07giri/s,
CPU aggregata88.991%. RispettoR8 si riduce la coda,
con media e CPU preservate. Il picco residuo normale non è ancora attribuito.

RAMstatica+0,framepublish816B invariato,IRAM8.155B,SDK invariato. Passano bus,
watchpoint eScheduler UBSan,concorrenza bus/log,composizione conWakeBitsON sullo
host e una cattura fisica avviata dalwatchpoint. Guard55nuovoPASS,boot736/crash0.
Build dopo correzione preset OFF riproduce esattamente lo stessoBIN5f91fa98.
Evidenze: tools/evidence/2026-12-27-bus-empty-r9. Il target tutti<10 resta aperto.


## R10 — cosa è accertato sul tick e cosa resta da separare

La sonda versione3 conserva la lettura originale della VM e la racchiude fra
due letture di CCOUNT. Il punto del tick è dentro l'ISR Core1, prima del lavoro
del kernel SDK. Il push successivo è spostato temporaneamente in un helper Flash:
questa immagine è diagnostica, non un nuovo candidato normale.

- 38.626attese: media7,045254µs, massimo796µs,413oltre10 e2oltre100.
- Tick nei40µs precedenti ilclock in1.423campioni(3,68%). Fra i413oltre10,
  260(62,95%) hanno questa associazione;153non la hanno.
- 781tick sono successivi all'inizio delbracket;53bracket durano oltre2µs.
  Le785timeline non valide sono contate e conservate. Gli otto massimi restano
  nel report anche quando l'associazione è invalida.
- Il massimo796 cade a+5,028646s: il punto deltick è a+783,77µs dalla scadenza,
  quindi non spiega l'intero ritardo. Ilbracket delclock dura1,029µs.

**Accertato:** esiste un'associazione forte con iltick per una parte dei residui.
**Non accertato:** durata esclusiva dell'ISR, tempo nel lock delkernel, causa dei
153eventi senzaassociazione, origine esatta del796. Non chiamare il796risolto o
attribuirlo automaticamente allaFlash. La vicinanza al5,029234s dellaR5 è un
indizio riprodotto da seguire.

Ilcodice SDK5.5.4 mostra che iltickCore1 chiama `xTaskIncrementTickOtherCores`,
che entra nel lockdelkernel condiviso e può richiedere un cambio ditask. Ilcodice
ProgramManager conferma che dopo la prova inizialedi5s Comm salva SHA256,nome e
slotattivo con tre `settings_write`. Sono percorsi verificati nelcodice; manca
ancora l'appaiamento temporale per attribuire ilpicco alla persistenza.

R10rimossa: R9normale5f91esatta ripristinata e confermataSDK,guard60PASS,
boot738/crash0/Standby/vuoto/16FREE/radioOFF/INFO. NessunJTAG. Evidenze in
`tools/evidence/2026-12-27-tick-pair-r10`. Ilciclo resta aperto: misurare il lavoro
interno delkernel e l'intervallo di persistenza prima di scegliere la correzione.


## R10b/R10c — separati kernel, decisione e persistenza

R10b ha38.859attese e massimo34µs. Nei picchi33–34 il lavoro della routine
`xTaskIncrementTickOtherCores` dura circa1µs:restano25–28µs dopo il suo ritorno.
Il massimo campionato della routine è5,54µs. Questo esclude che l'intero ritardo
osservato sia il lock all'interno di quella routine. Non esclude altre attività
nella coda dell'interrupt o nel percorso della VM.

R10c registra anche la decisione restituita dalla medesima routine:38.981attese,
media7,017778µs,max32µs,394oltre10. **Sette degli otto massimi hanno l'ultimo tick
lontano e nessuna richiesta di cambio task.** In un caso26µs iltick vicino
richiede invece un cambio;è una classe diversa. Non modificare le priorità
per attribuzione generica di tutti i massimi al cambio task.

Le3scritture di conferma del programma durano7.571 e7.749µs complessivi nei due
minuti. Nessuno degli otto massimi di ciascun minuto interseca quell'intervallo.
Il796della sonda precedente non è ricomparso: la causa resta aperta,senza filtrare
l'avvio iniziale o dichiararlo risolto.

SDK metadata:Runtimepriorità1,TmrSvcpriorità1,daemon senzaaffinità. Nessuna
priorità,affinità o routine SDK è stata cambiata. Le sonde richiamano l'originale
una volta e sono rimosse dal sorgente attivo;normalR9 ripristinataSDK/guard70,
boot742/crash0/Standby/vuoto/16FREE/radioOFF/INFO. Il piccolo assembler per la
sola copia del metadato nella sondaR10c non fa parte del firmware normale.

## Vincoli riconfermati dall'utente e confronto Obsidian

L'utente riconferma:funzioni previste invariate,documentazione completa e
resoconto finale delle modifiche architetturali;target medio e massimo<10µs.
Rilette nelvault `VAULT_ARCHITETTURA_FIRMWARE` le pagine contesti_esecuzione,
flussi_5_esecuzione,dati_8_servizi,backlog_e3_interprete_scheduler e guida corrente.
Restano invariati servizi/argomenti/errori,32contesti,1.000istruzioni perturno
logico,isolamento,comandi ai confini delturno,prova5s/persistenza/rollback,
Safety proprietaria I2C e gruppo sistema separato dalgruppo utente.

Ilvault contiene anche i valori iniziali del12dicembre;la sua guida rinvia al
checkout e alle approvazioni registrate per lo stato corrente. Non riscrivere
quelle specifiche né annullare modifiche già approvate per un confronto con una
pagina storica. Le eventuali nuove revisioni di risorse o contratti saranno
registrate singolarmente,con funzioni preservate e verifiche reali.


## R11 — tabella servizi: confronto negativo e ripristino

Spostati solo612B di metadati costanti,con38record/stringhe/codicecritico/flag
identici verificati nei dueELF.40.962attese60s:media7,002881µs,max60µs,
373oltre10,zeroanticipi/crash,peer41.481,49/s,CPUaggregata88,925%.
Nessunbeneficio sulla media rispettoR97,000866µs e massimo peggiore36→60.

**Decisione:scartata**,senza conservare ilcostoRAM. Questo confronto non sostiene
che lasola tabella dei servizi sia lacausa principale dei residui;non esclude
altriaccessiFlash o fase di pubblicazione. Tutte lefunzioniC erano identiche.
Opzione,preset,fragmentrimossi e archiviati come patchripetibile. R9normale5f91
ripristinataSDK/guard74,boot744/crash0/Standby/vuoto/16FREE/radioOFF/INFO.
Continuare localizzazione dentroScheduler/publish,prima di un'altra correzione.

## R12 — localizzazione completa, non firmware adottato

37.955 campioni60s, media7,039837µs, max57µs,472oltre10, zero anticipi/crash;
seen=lastCounter=37.955/missed0. Due massimi57/51 collocano la scadenza nella
coda publish; segue un tratto di contabilità406→407 di16,31/16,00µs prima del
checkpoint. Altri massimi in normale frammentoVM, meter e ProgramManager:
non è una causa unica. Marker costano e alterano il carico: non confrontare
questa media come ottimizzazione normale. SDK/codicecritico identici aR9.

Sui massimi ricostruiti il bracket di calibrazione è0,80..0,91µs e nessunflag;
resta quantizzazione1µs. Nel totale3544bracket>2µs,666salti offset>2µs,
rangeoffset -730..1205cicli. Questo limita l'attribuzione microscopica, non
annulla i tempiVM originali o le perdite (zero). Nessun hookIRQ/kernel.
Sonda rimossa dal sorgente, report completo e patch ripetibile archiviati.
ProssimoR13: layout della contabilità, ordine/capacità/controlli invariati.

## R13 — disposizione della contabilità, beneficio ripetuto

R12 collocava16µs fra ritorno frammento e comandi nei due massimi publish.
R13 sposta l'identico blocco di contabilità in helper privatoIRAM. Restano
identiche le operazioni e il loro ordine prima dei comandi e del checkpoint;
nessuna esecuzione ricorsiva, nuova coda/task o acquisizione dati differente.
La lettura di fine turno avviene all'ingresso del helper: include il suo piccolo
costo di chiamata; non viene cambiata la lettura del timer usata dal programma.

Spazio finanziato dalla separazione del solo completamento/fallimento della
prova iniziale in un helperFlash. Controllo timer e stato atomico restano nel
percorsoIRAM; CAS,5s,emit/restore e rollback avvengono nello stesso ordine.
Nessun rinvio della persistenza, nessun servizio saltato. Flag sperimentaleOFF
nelle basi e preset dedicata `timer-round-accounting-candidate`.

Due minuti fisici senza osservatore:41.598/41.586 attese,medie6,996707/6,995143,
max30/26µs,353/338oltre10. Insieme83.184,media6,995925,max30,691oltre10,
zero anticipi/crash/>80/>100/>1000. R9 aveva82.019,media7,000866,max36,
737oltre10. Il confronto indica un piccolo beneficio, non elimina gli outlier.
Lavoro concorrente42.466,43giri/s (+2,33% rispetto41.501,07),CPU aggregata
circa88,57% rispetto88,99; nessuna interpretazione per-core di quella telemetria.

SDK identico; protezioni e radioREADY conservate. Dati staticiDRAM+0;
IRAM selezionata8027/8192B rispetto8155, codice+literal+padding contati.
Nuovi frame diretti32B/48B su percorsi separati≤64B; stack allocati invariati.
Due gruppiUBSan Scheduler/ProgramManager e8casi fisici debug/watch/capturePASS.
Sono regressioni pertinenti, non una nuova attestazione universale delle funzioni.
Errore di configurazioneR13 iniziale intercettato prima del flash, conservato;
R13b è la variante realmente provata, BIN4b29fd9b49f07445c54bbfd2c90a7ba2e208fd7d73842bc86b1991bf4eaffd3f.

## R14/R14b — classi distinte sullo stesso evento

R14 conserva37374campioni ma la calibrazione è insufficiente:36747bracket>2µs,
tutti gli otto massimi flag4. Non usata per attribuzioni certe. R14b sposta
soltanto il bracket del misuratore inRAM; l'orologio originaleVM resta invariato.

R14b:37644campioni60s,media7,019870,max49,384oltre10,missed0. Tutti gli otto
massimi flag0,bracket0,77..0,87µs. Nel totale32bracket>2µs,28salti offset>2µs,
476copie ring interrotte: conservati e marcati, nessun filtro dei tempiVM.

| Eventi validi | Fase e dato accertato | Cosa non dimostra |
|---|---|---|
|49/42/39µs|Coda publish; ultimo tick423/570/480µs prima della scadenza,yield0|Non esclude altriIRQ o fetchFlash; marcatori costano|
|30µs|Tick a-2,47µs,routine1,01µs,yield1;31,45µs dopo fino alclock|Non identifica il task selezionato né costo CPU esclusivo|
|29/28µs|Dopo frammento ordinario,prima del checkpoint|Non è prova di un altro kernel switch|
|27/27µs|Controllo meter prima del checkpoint|Non isola da solo quale getter interno costa|

**Conclusione:** nessuna causa unica. R15 prova l'uscita diretta quando tutta
la snapshot di consegna publish è vuota, senza saltare alcuna consegna reale.
Classe cambio task da studiare separatamente: il codice SDK reale decide il
round-robin dal numero di task nella ready-list globale della stessa priorità,
senza filtro di affinità in quel controllo. Quindi una richiesta di cambio non
prova che un altro task abbia davvero lavorato suCore1. Non attribuirla senza
prova aTmrSvc né cambiare affinità assumendo che ciò elimini il costo globale.

Entrambe sonde rimosse e archiviati patch/report/fallimenti/audit. Ripristino
R13esatta conSDK/guard94,boot751/crash0/Standby/vuoto/16FREE/radioOFF/INFO.
IRAM massima8159/8192 e dati3832B; nessuna variante diagnostica adottata.

## R15 — uscita dalla consegna vuota non utile, rimossa

41595campioni60s,extra medio7,025267µs,max38µs,479oltre10,zeroanticipi/crash;
compute42406,95/s,CPUaggregata88,264%. RispettoR13 peggiorano media,max e quota
oltre10; il lieve datoCPU non basta. Nessuna adozione. Predicato/CMake/flag
rimossi dal sorgente e patch/evidenze archiviati. Conservati anche i marcatori
di diagnostica nei rami senza lavoro; nella build normale le sezioniELF allocate
sono identiche prima/dopo tale precisazione, ma BIN diverso per metadataELF:
provata soltanto la vera immagineR15b34795988...,nessuna equivalenza di test dahash.

Questo confronto non dimostra che la coda publish sia irrilevante: esclude
soltanto questa uscita anticipata come miglioramento utile sull'assetto attuale.
ProssimoR16 riparte dal sorgenteR13,senza conservareR15, con il solo flag esistente
Runtime1→2. Il25dicembre il medesimo flag su un assetto diverso (lead32 e vecchi
percorsi,media27,813/max220µs) non aveva chiuso l'obiettivo; non viene ignorata
quella prova. La diagnosi attuale riguarda un residuo30µs emerso dopo successive
ottimizzazioni e richiede un confronto sul nuovo checkpoint, non deduzioni dal
vecchio pacchetto/clock. Rischi e criteri nella sezioneR16 del piano.

## R16 — confronto negativo e blocco fisico della ripresa

Due minuti83289campioni,media6,993252,max43µs,692oltre10; singoli26/43.
Ritardi sostanzialmente uguali aR13 e massimo peggiore: **non adottata** la
priorità2. Nessuna nuova politica di scheduling conservata,nessuna soglia
allargata e nessun servizio disattivato. Non attribuire al soloTick una causa
non confermata da questo confronto.

Nel ritorno esattoR13 il trasferimentoOTA termina, ma Hello e recupero non
rispondono;owner156 chiude la porta dopo comando100. **Firmware attivo da
identificare, ripristino non confermatoSDK.** Ultima immagine confermata:R16,
boot753; ultimoR13 conguard riuscita:94/boot751. Non usare il vecchio guard per
attestare la nuova accensione. Sorgente operativo tornato esattamente aR13d7141f4.

R17 pronta solo come diagnosi offline della selezione task, NON caricata o
misurata; codice temporaneo rimosso e patch archiviata. Prima riprendere serve
riconnessione fisicaUSB,owner nuovo eR13esatta con nuova confermaSDK/guard.
Obiettivo resta media e picco<10µs; miglioreR13 media6,995925/max30 su83184attese.
