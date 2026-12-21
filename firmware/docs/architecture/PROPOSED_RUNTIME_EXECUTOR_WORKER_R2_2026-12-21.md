# DEC-RUNTIME-EXECUTOR-WORKER-R2-20261221 — approvato, implementazione in corso

**Approvazione esplicita, 21 dicembre 2026:** «Si approva procedi.»
Il perimetro è quello di questo piano: implementazione incrementale, budget
indicati, confronto fisico dei core e nessuna promozione automatica.


## Richiesta e stato

21 dicembre 2026. L’utente chiede di eliminare le attese strutturali del firmware,
progettando sul tempo minimo di 1 ms, preservando tutte le funzioni. Il 10%
(100 µs) non è un limite definitivo: indica anche l’1% (10 µs), con l’obiettivo
di ridurre ulteriormente i ritardi evitabili. Consente di valutare lavoro di
sistema sul core 0 se migliora realmente il comportamento del core 1.

Il piano concreto è stato confermato prima del codice secondo AGENTS.md.
La conferma include task, contratti, arbitraggio e budget descritti sotto;
non autorizza estensioni indefinite o modifiche di sicurezza.

Requisiti: TIM-01..05, CTX-01, SCH-01..04, VM-05/07, DBG/PRG/IO/MEAS e HLT.
Decisioni interessate: C1/C2, D10/D11/D12, D83/D84/D85/D86. Fonti:
[contesti](reference/11_implementazione/contesti_esecuzione.md),
[contratti correnti](DEADLINE_SCHEDULING.md),
[prove](../../tools/evidence/2026-12-21-deadline-burst/README.md).
I criteri originali rimangono invariati e nessun ticket viene chiuso dal progetto.

## Perché cambiare il modello di esecuzione

Runtime esegue VM, selezione, lifecycle, instradamento dei completamenti e giri
interi di manutenzione. ProgramManager carica/scarica la VM; altri servizi e
syscall condividono stato e lock. Spostare interi round su un altro core senza
cambiare i contratti introdurrebbe corse sui dati e sull’epoch.

Burst16 migliora il caso concorrente ma lascia quattro superamenti di +1 ms
su 1.250 campioni. Il ritardo mediano è già 221–277 µs, dunque non basta eliminare
pochi outlier. La sonda osserva 1.196 µs dopo Ready in un caso; non attribuisce
ancora tutto l’intervallo a uno specifico servizio o lock.

## Struttura proposta

### Esecutore: Runtime, core 1

Runtime rimane l’unico proprietario di PC, stack, contesti VM, scadenze,
configurazione attiva e transizioni Stop/Pause/Swap/debug. Non si aggiunge una
seconda VM né si esegue codice utente nell’ISR.

Il GPTimer esistente risveglia direttamente l’esecutore con un avviso persistente,
indipendente dalla posizione di un messaggio nella coda dei completamenti.
La coda conserva i dati; l’avviso segnala che occorre controllarli. L’attesa
HAL deve osservare entrambi senza finestre di perdita del risveglio: anche
comandi e completamenti devono poter interrompere l’attesa. Non aggiungere
un polling a 1 ms, due attese separate o un ciclo attivo a microsecondi.

La decisione di esecuzione ricontrolla sempre tempo, stop, epoch, isolamento,
configurazione e debug. L’avviso del timer non autorizza un’esecuzione anticipata.
Scelta per scadenza, equità fra pari e rotazione per il lavoro ordinario.

D10 resta un limite logico di 1.000 istruzioni: il lavoro di calcolo può essere
interrotto fra istruzioni sicure senza aumentare il totale del turno. Primo
prototipo: verifica dell’avviso al massimo ogni 16 istruzioni; eventuale prova
ogni 8 è inclusa solo se la prima non basta. Non eseguire una seconda syscall
mentre la precedente modifica ancora lo stesso stato.

Le syscall lente devono restituire il controllo mediante i completamenti e gli
stati di attesa esistenti, con risultati correlati. Le operazioni immediate
restano immediate e brevi; niente attese sincrone di risposta dal core 0.
Se una syscall non può essere resa asincrona conservandone risultato, errori
e significato, fermare quella migrazione e proporre la differenza esplicitamente.

### Servizi: worker privato, candidato sul core 0

Primo prototipo: un solo worker di servizio, core 0, priorità 2 e stack 8 KiB.
Runtime conserva core 1, priorità 1 e stack 16 KiB. Safety 5, I2C 4 e
Comm/CAN/System 3 restano invariati. Il worker usa un ruolo di piattaforma
esplicito: non cambia globalmente la mappatura dei gruppi esistenti.

La priorità 2 è inferiore a quelle dei servizi di sistema citati; questo non
esclude interferenze attraverso lock, memoria o interrupt. Va provato.
Il worker esegue solo lavoro di servizio migrato con proprietà definita,
mai funzioni utente generiche o accessi diretti alla VM.

| Area da riesaminare | Core 1 / proprietario | Candidato core 0 |
|---|---|---|
| Stato dei programmi, debug, cambio programma | Tutte le decisioni e il commit | Preparazioni su dati copiati; mai load/unload VM concorrenti |
| Stato esposto a Flow | Snapshot coerente prodotto da Runtime | Aggregazione e preparazione delle risposte sullo snapshot |
| DeviceRegistry | Richieste del programma, ammissione e risultati VM | Raggiungibilità, salute e lavoro remoto, previa separazione dello stato |
| IO, Meter, Generator | Inizio/ripresa della syscall e stato VM | Lavoro lento autonomo, usando DMA/periferiche già disponibili |
| Righe e alimentazione | Applicazione delle barriere prima dell’esecuzione | Manutenzione solo se resta coerente con isolamento e proprietari attuali |
| Health e heartbeat | Progresso effettivo dell’esecutore | Raccolta e supervisione; mai heartbeat fittizi al posto del core 1 |

Non spostare interi moduli perché compaiono nella tabella: per ciascun percorso
occorrono chiamanti, accessi ai dati, completamenti, timeout e cancellazioni.
Safety resta proprietaria dell’I2C interno. Spostare il lavoro di una verifica
non significa spostare la decisione finale che ammette l’esecuzione.

## Contratti fra esecutore e servizi

- Richieste e completamenti per valore: identificatore di operazione, epoch,
  tipo e riferimenti a buffer posseduti con durata esplicita. Nessun puntatore
  allo stack o al contesto VM in una coda asincrona.
- Due canali limitati, richiesta e completamento, almeno 32 descrittori ciascuno
  per non restringere i 32 contesti esistenti. Non duplicare i buffer di cattura
  o introdurre allocazioni per richiesta. Verificare anche la capacità attuale
  di richieste non originanti dai contesti; non ridurla per rientrare nel budget.
- Il produttore pubblica i dati prima dell’avviso. Coda piena non perde eventi,
  risultati o stop: stato persistente e gestione della saturazione dichiarata.
  Nessun nuovo errore visibile al programma soltanto perché il worker è lento.
- Stop/Swap/configurazione chiudono l’ammissione e invalidano la generazione.
  Il proprietario dei buffer li libera solo dopo completamento o annullamento
  confermato. Risposte vecchie non agiscono sul nuovo programma.
- Barriere di sicurezza e stop non devono restare in coda dietro lavoro ordinario.
  Le condizioni di errore chiudono l’ammissione; un vecchio snapshot OK non può
  autorizzare il programma durante una transizione o dopo un fault.
- Letture veloci: stato coerente e aggiornato con pubblicazione esplicita.
  I dati derivati non diventano una seconda fonte autorevole. Niente attese
  su mutex del worker nel percorso fra scadenza e prima istruzione.
- Anche heartbeat e guardie condivise vanno rivisti per evitare attese bloccanti
  nel percorso temporizzato. Il proprietario pubblica il proprio progresso;
  System lo controlla con dati coerenti. Non trasferire al core 0 il compito di
  dichiarare vivo l’esecutore. Timestamp a 64 bit non si leggono senza un
  protocollo coerente sull’ESP32 a 32 bit.

Il worker deve avere una supervisione del proprio progresso distinta da quella
dell’esecutore. Implementare una sottoparte interna di Runtime con scadenza
500 ms, senza cambiare ID persistenti: un blocco del worker attiva il percorso
di fault/cleanup esistente riferito a Runtime, con diagnostica che identifica
la sottoparte. Non alimentare il suo progresso dal timer o dall’altro core.
Nessun timeout operativo o di sicurezza viene allungato.

## Tempistiche e servizi preservati

R2 sostituisce esplicitamente i sette crediti per giro di manutenzione di R1:
quel giro non è più il ritmo dell’esecutore. Un gruppo di dispatch visita al
massimo una volta ciascuno dei 32 contesti scaduti, con un frammento massimo
di 16 istruzioni per contesto (massimo512 istruzioni per gruppo, non448 per
vecchio giro). Fra due gruppi deve avanzare anche un frammento ordinario di un
contesto pronto, con cursore equo. In assenza di lavoro ordinario si passa
alla prossima scadenza o all’attesa, senza ritardi artificiali.

Le istruzioni dei frammenti sono addebitate al turno logico del contesto: D10
resta un massimo di 1.000 istruzioni, non si azzera a ogni interruzione per
creare lavoro aggiuntivo. PC, stack, risultati e conteggio residuo sopravvivono
alla sospensione. Un turno ordinario può proseguire fino al proprio budget
quando non ci sono scadenze; non si limita tutto il calcolo a16 istruzioni.
I controlli D85 vengono eseguiti anche ai confini sicuri dei frammenti, mai a
metà syscall o aggiornamento. Comandi di stop e fault hanno precedenza sul
lavoro utente e non consumano la quota ordinaria per poter essere serviti.

Questi sono nuovi contratti di arbitraggio da approvare, non una conferma
retroattiva delle prove R1/Burst. Misurare fairness e throughput; non accettare
tacitamente una perdita di lavoro utile. Nessun obiettivo di precisione viene
usato per saltare controlli o completamenti. Il passaggio opzionale a8 istruzioni
conserva il medesimo modello di addebito e una sola visita per contesto.

Per le attività periodiche, scadenze assolute basate sulla fase precedente
evitano la deriva cumulativa: usare `wait_until`, senza reinterpretare
`wait_ms` o `wait_us`, che restano relativi. Non scartare o duplicare eventi
arretrati per nascondere un ritardo. Misurare separatamente ritardo singolo,
variazione del ritardo e deriva della sequenza.

Un’attesa lunga comprende una sola ripresa finale: il progetto mira a una
latenza aggiuntiva piccola, non a un errore proporzionale ammesso del 10% su
ogni durata. Dimostrare 1 ms non certifica automaticamente carichi o condizioni
differenti. Con più scadenze simultanee le esecuzioni restano seriali sul core 1.

## Budget proposti, non consumi misurati

Il worker non rientra nei vecchi limiti di R1. Per questo progetto soltanto:

| Risorsa rispetto al riferimento esatto25d53 | Tetto proposto |
|---|---:|
| Data/BSS aggiuntivi, inclusi descrittori e sonde | 4 KiB |
| Heap interno aggiuntivo d’inizializzazione, inclusi worker/TCB/code/timer | 12 KiB |
| Nuove allocazioni nel funzionamento a regime | 0 |
| Stack esistenti | Invariati; worker aggiuntivo 8 KiB |
| Incremento dei frame esistenti | ≤256 B per funzione |
| Testo aggiuntivo complessivo | 64 KiB, di cui massimo4 KiB IRAM |
| Immagine | Sempre entro lo slot1536 KiB |

Il budget include R1 e le sonde; non sommare tetti separati per aggirarlo.
Prima del flash verificare stack delle nuove catene, memoria interna realmente
libera e codice ISR. Se i limiti o le capacità non sono compatibili, fermarsi
senza ampliamenti impliciti. Non ridurre stack o buffer esistenti per compensare.

## Implementazione e verifiche dopo approvazione

1. Integrare l’attribuzione del ritardo e inventariare i percorsi bloccanti.
   La sonda proposta da48 B può essere inclusa nella variante di banco; non
   deve diventare l’unico lavoro al posto della revisione architetturale.
2. Costruire il confine esecutore/worker con una sola area migrata per volta,
   iniziando dalla preparazione della telemetria di stato; non trasferire subito
   tutte le periferiche. Richieste, epoch, annullamento e supervisione devono
   funzionare prima di migrare IO o registri. Tutto dietro flag defaultOFF.
3. Confrontare lo stesso worker, stessi job/flag/priorità, prima sul core 1
   e poi sul core 0. Core 1 è solo il controllo sperimentale; la collocazione
   finale si sceglie dopo misure di latenza, CPU per core e progresso dei servizi.
4. Migrare ulteriori percorsi solo entro i contratti sopra e quando le misure
   ne giustificano il costo. Nessuna riscrittura di driver o bus già funzionanti.
5. Regressioni mirate normali e ASan/UBSan, concorrenza reale fra i proprietari,
   saturazione, risvegli durante l’attesa, fault, epoch, completamenti tardivi,
   Stop/Pause/Swap/debug, wrap e configurazione. Prima del banco: build SDK,
   include, profilo compiler, checksum, IRAM, risorse e immagine.
6. Prove fisiche rapide60s/versione, stessa scheda, clock240MHz, carichi/sonde
   e riscaldamento dichiarati; una modifica per confronto. Misurare scadenza→VM,
   durata vista dal programma e pubblicazione/azione, con distribuzione completa
   e superamenti di10,100 e1000 µs. Sono fasce di analisi, non promesse di precisione.
7. Con beneficio reale: VM07originale600 eventi, lifecycle, fairness e progressi
   di servizi; CPU/stack/heap e contesa dei lock separati dalle finestre temporali.
   Se le sonde per-core e di latenza sono incompatibili, usare campagne distinte
   equivalenti: non presentarle come misure simultanee dello stesso carico.
   Il banco solaUSB non certifica CAN multi-scheda, RF o periferiche assenti.

Non adottare lo spostamento se riduce il ritardo sul core 1 ma introduce code
che crescono, starvation, ritardi Safety/Power, errori o perdita di prestazioni
non accettata. Non scegliere in base alla sola media CPU o a un solo percentile.

## File, compatibilità, alternative e ripristino

Moduli: `app/entry`, `app/scheduler`, `app/interpreter`, `app/program_manager`,
`middleware/device_registry`, `io_access`, `meter`, `generator`, `row_manager`,
`health_supervisor`, HAL `platform_services` e backend SIM/ESP. Nuovi contratti
nei rispettivi header pubblici; dettagli privati nei moduli proprietari.
Adeguare la creazione dei contesti e la diagnostica senza rinumerare i cinque
contesti/ID esistenti. Nessuna nuova dipendenza SDK sopra HAL.

ISA, pacchetti, API Flow, pinout, partizioni, NVS/calibrazioni, sicurezza e
protezioni SDK rimangono compatibili. Il nuovo modo è una variante sperimentale,
non una migrazione dei programmi. Cambi necessari a questi contratti richiedono
una nuova proposta prima del codice.

Alternative: solo priorità non elimina i lock; soltanto checkpoint ha già
mostrato limiti; manutenzione a passi con un solo proprietario è il controllo
alternativo se la concorrenza costa più del beneficio. Non implementare questo
ultimo modello come sostituzione tacita del worker: presentare la revisione.

Ripristino a fine tentativo: immagine esatta25d53, confermaSDK,60s e controlli
funzionali/programma10s/StopDelete, INFO,16 righe isolate,USBchiusa. Conservare
anche i fallimenti. Nessun main/tag, cambio di tolleranza, eFuse o erase.
La pubblicazione del progetto non è un risultato fisico né un’approvazione.
