# DEC-VM-PUBLISH-CONTINUATION-20261225 — prova autorizzata

L'utente approva esplicitamente la separazione fra registrazione del dato e
consegna, passaggi brevi e riduzione delle contese, con confronto fisico 60 s.
Obiettivo: extra del timer nominale 1 ms sotto 100 us, idealmente circa 50 us,
con media inferiore; nessuna soglia, capacità o funzione ridotta.

## Prima variante: separare soltanto la coda della syscall

Il commit esistente resta atomico sotto lo stesso mutex: valore/timestamp,
seriale/epoch, filtri, eventi, changed e fotografia dei destinatari. Soltanto
per le syscall VM, un descrittore Runtime-owned conserva l'esatto Event,
PublishObservation, callback, snapshot remoto e bitmap di risveglio. Il PT cede
il turno e riprende la stessa syscall senza ripetere il commit. Non esegue
l'istruzione successiva e non segnala successo finché la consegna è terminata.
Un solo descrittore, nessuna perdita: altri publisher VM cedono con il percorso
retry esistente. Pubblicazioni ordinarie/System/CAN restano sincrone.

Prima prova: intera consegna al tentativo successivo; se utile, callback e
risvegli suddivisi in passaggi limitati. L'ordine interno azioni, observer,
forward e wake resta invariato; il dato acquisito non è riletto dal topic.
Nessun nuovo task, ISR, coda dinamica o modifica di ISA/protocollo/persistenza.
Flag sperimentale default OFF; richiede VM_BUS_RETRY e Runtime R2.

## Contratti e limiti

L'interleaving tra PT può avvenire tra commit e consegna, già visibili ai lettori
contemporanei di altri task. Non equivale a completamento anticipato della
syscall. Le notifiche di questa pubblicazione non sono coalesciate o scartate.
Le pubblicazioni concorrenti ordinarie mantengono il comportamento preesistente
fuori lock; non si promette un nuovo ordinamento globale tra task. Le
pubblicazioni VM serializzano attraverso il descrittore unico.
Stop/reset/trap/unload completano la consegna pendente prima di cancellare i
retry o invalidare il programma. La barriera del ProgramManager deve fermare
Runtime prima di rimuovere topic, come già previsto. Callback possono pubblicare
in modo sincrono senza riacquisire un lock tenuto dal descrittore. Nessun puntatore
a stack, bytecode, buffer VM o Subscription viene conservato.

Budget: massimo 768 B statici interni aggiuntivi, nessun heap/PSRAM, stack da
confrontare sull'oggetto; nessuna modifica a dimensioni degli stack o protezioni.
Il descrittore non viene condiviso con System: API begin/step/drain solo Runtime.

## Verifica e ripristino

Riferimento normale 1bb4, stessa fixture e due radio READY, 60 s MCU. Misurare
numero, media, massimo, oltre 100/500/800/1000 us, anticipi e avanzamento peer.
Prima del flash verificare build, configurazione SDK invariata e budget statico.
Dopo beneficio concreto: casi commit una sola volta, snapshot immutabile,
consegna/ordine, annullamento/epoch/debug e regressioni pertinenti. Screening
non è qualifica definitiva o limite worst case. Se non migliora, conservare
patch e misure e ripristinare il riferimento esatto. CAN resta in pausa.

## R2 preparata: saltare solo le scansioni sicuramente vuote

La traccia precedente misurava anche circa 101 us dentro la sezione critica.
Per ridurre quel lavoro, una bitmap privata di 32 B, aggiornata sotto lo stesso
mutex da subscribe, certifica soltanto l'assenza di iscrizioni. Se il bit è zero,
la scansione delle 256 subscription non può produrre alcuna consegna e si salta.
Se è uno, si esegue esattamente il ciclo originale, con stessi filtri e ordine.
Unsubscribe può lasciare un falso positivo (lavoro superfluo, mai notifiche perse);
il ritiro del programma ricostruisce la bitmap dai record ancora validi. Init
la azzera. Nessuna lettura della bitmap fuori lock; nessuna cache temporizzata.
Costo totale atteso continuazione+bitmap: 552 B interni, entro il budget 768 B.
R2 si misura separatamente dopo la prima prova per non confondere le cause.

## Screening R1/R2 e R3 isolata

Riferimento fresco: 35325 attese, media extra 37.277 us, max353,1813oltre100.
R1 commit/consegna:34330,media44.131,max289,2061oltre100; media peggiora.
R2 aggiunge bitmap:35235,media37.727,max243,2131oltre100; nessun PASS100us.
Queste due varianti non sono adottate. R3 confronta SOLO bitmap32B sul codice
sincrono originale, eliminando descrittore e rinvio. Nessun nuovo contratto di
completamento, retry o ciclo di vita: tutti i percorsi originali sono ripristinati.
La bitmap resta un certificato conservativo di assenza sotto il mutex originale.

## R4 proposta: riuso della sola validazione immutabile (8 B)

La sonda precedente attribuiva circa 121 us strumentati alla preparazione prima
del lock. check_owner rilegge la tabella topic immutabile del pacchetto in PSRAM
ad ogni publish. Un memo privato Runtime-owned conserva UN SOLO successo esatto
(chapter16, network16), più validità (8 B allineati). Ogni altra coppia percorre
la validazione originale; nessun esito negativo viene memorizzato. Su hit si
riusa soltanto la prova che il capitolo dichiara/possiede il topic nel pacchetto.

La validità viene annullata prima di init/load/unload/reset del contesto, anche
quando il nuovo load fallisce. La tabella package non viene modificata in-place:
read_sections è chiamata solo da load. Cambiare capitolo cambia la chiave.
Le istanze driver continuano ogni volta instance_topic e il binding nel Registry;
la cache NON conserva target, permessi hardware, ownership del bus, qualità,
stato di sicurezza o risultato della pubblicazione. Il bus convalida ancora
l'owner reale sotto il mutex ad ogni commit. Nessuna cache temporizzata o
sincronizzazione fra task; nessuna modifica ISA/protocollo/persistenza.

Confronto separato R4 contro R3 a stesso carico60s. Costo atteso bitmap32+memo8
=40B interni sopra1bb4, nessun heap/PSRAM. Test mirati su coppia non autorizzata,
argomento oltre16bit, nuova immagine con ownership diversa alla stessa chiave,
load fallito/unload/reset, poi lifecycle/debug se beneficio fisico concreto.
Non eliminare verifiche bus o mapping dei driver, non adottare senza confronto.

R3 completata:35254attese,media42.931us,max286,3402oltre100. Scartata anche la
bitmap isolata; beneficio temporale non dimostrato. Prima di compilare R4,
rimossa la bitmap: R4 confronta SOLO memo8B sul bus sincrono originale.
Il budget R4 è pertanto8B, non40B; capacità/consegna immutate.

## R5 eventuale: confronto combinato dei due soli controlli ridondanti

Se R4 non basta, confrontare bitmap32B + memo8B insieme, mantenendo commit e
notifiche sincroni. Le due scorciatoie agiscono su fasi differenti: non sommare
stime o attribuire automaticamente un beneficio alla combinazione. Verificare
fisicamente con identica fixture60s, budget40B sopra1bb4, nessun descrittore,
nuovo task, rinvio, parametro di scheduling o modifica funzionale. Ripristinare
le scorciatoie che non mostrano un beneficio complessivo qualificabile.

## Esito delle cinque prove

R4 sola memo:34805attese,media40.947us,max285,2664oltre100. R5 combinata:
34223attese,media43.139us,max284,2760oltre100. Entrambe scartate, come R1-R3.
Tutti i sorgenti delle varianti ripristinati al commit0b985b2; nessuna nuova
scorciatoia o API in produzione. Ripristino del BIN1bb4 tramite normale OTA.
Il limite100us resta aperto. Non riattivare queste patch come soluzioni qualificate.
[Risultati e conclusioni](../../tools/PUBLISH_CONTINUATION_TRIALS_2026-12-25.md).
