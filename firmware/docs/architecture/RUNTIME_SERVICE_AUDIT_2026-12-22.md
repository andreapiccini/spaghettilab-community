# Servizi che condividono il turno della VM — 22 dicembre 2026

Analisi del codice richiesta dall'utente **prima** dell'implementazione della
separazione esecutore/servizi. Nessun costo in microsecondi viene inventato:
i conteggi sotto sono strutturali, non una profilazione del tempo CPU.

## Criterio di confronto aggiornato dall'utente

Privilegiare attese basse: media e distribuzione (mediana/p95/p99 dove esistono
campioni), riportando separatamente massimo e frequenza dei picchi. Il numero
di superamenti dei 2 ms totali non basta a classificare i candidati. Non
confrontare una media con una mediana, né carichi/strumentazioni diversi.
Non cancellare fallimenti storici o cambiare i criteri originali dei ticket:
la scelta del migliore esperimento e l'accettazione formale della v1 sono
valutazioni distinte. Una media migliore con una coda peggiore richiede un
compromesso esplicito, non una promozione o bocciatura automatica dal solo massimo.

Le prove sostenute comparabili esistenti danno ritardo medio aggiuntivo:
e10 173,24 e 173,20 µs; recovery-empty 179,31 µs; TimerSvc Core0 173,78 µs.
Quindi nessuna di queste ultime due offriva una media sensibilmente più bassa.
Operand-cache ha una mediana del carico a conteggio fisso, non la stessa media.
I 53.150 campioni sostenuti e10 hanno massimo +942 µs, zero oltre +1000 µs;
non attestano un limite universale. Nessun criterio originale viene chiuso.

## Due modi diversi di ritardare il programma

`round_runtime` in app/entry/contexts.c esegue nello stesso task Core1/priorità1
sia Scheduler/VM sia le routine seguenti. Queste routine devono restituire il
controllo prima del successivo checkpoint VM: la notifica hardware del timer
non interrompe a metà una funzione C che quello stesso task sta eseguendo.
Un frammento di un altro programma o una syscall già in corso può concorrere
al ritardo; non imputare tutto ai servizi senza misurarlo.

Safety (priorità5), Comm/CAN/System (priorità3) sono task distinti Core0.
Non occupano direttamente il task Core1, ma un mutex condiviso da loro posseduto
può farlo attendere. Il worker R2 Core0/priorità2 prepara attualmente telemetria
Runtime: non ha già assorbito l'intero elenco seguente.

## Elenco verificato

| Routine nel Runtime | Lavoro ripetuto a vuoto | Lavoro attivo / hardware |
|---|---|---|
| `device_registry_round`, due volte per giro | Reachability/health/remote; tabella 32 richieste; vari mutex. Ogni `registry_remote_round` scorre 8 ingressi e 8 uscite con un lock per posto anche vuoto: 32 coppie lock/unlock per giro Runtime considerando le due chiamate, oltre agli altri lock | Richieste ai driver, risposte, scadenze, retry, qualità e perdita dei dispositivi. Le capacità e i timeout non vanno ridotti |
| `debug_control_round` / `debug_watch_round` | Sessione/programma/coda; otto posti watchpoint copiati ciascuno sotto mutex anche se nessuno è abilitato; controllo delle notifiche ai 32 contesti | Pause/Step/snapshot e watchpoint. Il callback di pubblicazione prende inoltre il lock e scorre gli otto posti; nessuna azione VM diretta dall'ISR |
| `io_access_round` | Scansione di 227 posti logici di risorse in attesa; scansione dei 16 job pulse | Notifiche ai richiedenti, controllo dei job realmente attivi, scadenze e annullamenti. Non sono 227 letture dei pin |
| `meter_round` | Code capture/recorder, controllo frequency e scansione dei 16 stream | ADC/livelli solo con stream attivo e scadenza raggiunta, alla frequenza richiesta dal programma. Una capture attiva può elaborare fino a 32 blocchi da 512 campioni per passaggio: lavoro da separare dal percorso di risveglio, non da perdere |
| `generator_round` | Controlli di stato, percorso breve se inattivo | Generazione attiva e verifiche. La modalità analogica NET ha controllo carico ogni 10 ms: distinto dal monitor globale a 10 Hz. Non è attiva sulla scheda di banco senza matrice |
| `row_manager_round` | Coda completamenti, fault, getter Safety, mutex e scansione di 16 macchine a stati; `recovery_round` consulta Safety anche senza recupero. Non rilegge ADC/I2C per ogni riga stabile | Configurazione, temporizzazioni di assestamento, scritture e readback, verifica elettrica iniziale, isolamento, annullamento e ripristino dopo fault |
| `program_manager_runtime_round` | Gestione manuale e riconfigurazione consultano anche i mutex del manager in assenza di comandi | Load/Start/Stop/Delete/swap, trial e barriera di isolamento. Nessuna riscrittura continua della Flash |
| Bus, completamenti, Scheduler e salute | Eventi, contesti pronti/scaduti, controlli di ammissione/Stop e heartbeat | Proprietà e consegna degli eventi, fairness e sicurezza; vanno preservati nell'esecutore |

## Righe: cosa viene davvero riletto

Il readback dei gate è richiesto negli stati `SEND_READ`/`VERIFY` della
transizione. L'ADC della riga POWER/GROUND viene verificato durante `VERIFY`.
Una riga già stabile/IDLE non ripete quei passaggi a ogni giro. `vport_round`
ritorna immediatamente quando VP_IDLE. Il costo ripetuto è soprattutto controllo
software dello stato e accesso ai dati condivisi, non la continua rilettura
fisica di tutte le righe.

Il getter `safety_supervisor_recovery_state` legge il segnale digitale di alert
sotto il lock Safety: non è una misura ADC di ciascuna riga e non azzera latch.
Il monitor globale tensione/corrente è `power_round` nel task Safety Core0,
periodo 100.000 µs (10 Hz), più il refresh già approvato dopo un cambio Vport.
Le acquisizioni richieste dall'utente hanno invece le proprie frequenze.
Il monitor di corrente non sostituisce la conferma iniziale della configurazione,
l'isolamento verificato o la gestione di riconfigurazioni, cancellazioni e fault.

## Direzione della modifica autorizzata, ancora da implementare

1. Esecutore VM Core1 proprietario esclusivo di PC/stack/stati dei programmi e
   dei risvegli; notifica diretta del timer, percorso breve e senza manutenzione
   generica prima della ripresa. Mantiene ammissione/Stop e controlli obbligatori.
2. Servizi avanzati su evento o sulla loro prossima scadenza. Nessun servizio
   disabilitato perché il banco è vuoto: i nuovi ingressi devono pubblicare il
   lavoro e risvegliare il proprietario, senza notifiche perse.
3. Configurazioni righe stabili conservate; transizioni/readback/isolare/ripristino
   rimangono macchine a stati complete. Solo righe con lavoro pendente avanzano,
   mantenendo capacità, generazioni, timeout e conferme.
4. Separare preparazione/elaborazione pesante dall'esecutore, valutando Core0
   e budget reali. Comandi debug, mutazioni del programma e completamenti devono
   entrare all'esecutore con identità/generazione e durata dei buffer esplicite:
   non spostare funzioni che toccano la VM in parallelo senza cambiare il contratto.
5. Prima del codice registrare il piano concreto di ownership/code/risorse,
   controlli e compatibilità. L'utente ha approvato la direzione architetturale;
   questa analisi soddisfa la richiesta di spiegazione preventiva, non attesta
   che la nuova separazione sia già implementata o misurata.

Priorità di analisi: registry remoto ripetuto e watchpoint a vuoto, gestione
risorse/righe e budget delle acquisizioni attive. I conteggi non sono ancora una
classifica cronometrata dei 170 µs. Non fare ulteriori ottimizzazioni speculative
né abbassare frequenze delle funzioni utente per dimostrare un risultato.

## Spiegazione operativa richiesta prima di decidere la modifica

### Gestione dispositivi

Un dispositivo è un'istanza logica di driver dichiarata dal programma: per
esempio un sensore locale oppure un dispositivo su un'altra Backbone. Registry
associa ID, driver/proprietario, disponibilità e comandi ammessi. Esempio: il
programma invia un comando al dispositivo7, il registry lo consegna al driver
locale o al canale CAN remoto, mantiene chi sta aspettando e consegna risultato,
errore o timeout. Conserva token/generazioni per non consegnare una vecchia
risposta a un programma nuovo. Controlla inoltre se i dati che un dispositivo
promette periodicamente smettono di arrivare, ed eventuali retry già previsti.

Gli8ingressi e8uscite remoti sono posti per transazioni, non canali di misura.
Le32coppie lock/unlock derivano dalle due chiamate per giro e non producono32
acquisizioni elettriche. In assenza di transazioni quei giri verificano solo
che i posti sono vuoti. Attivazione appropriata: nuovo comando, risposta,
cambio raggiungibilità o scadenza prevista; mantenere timeout, consegna esatta,
capacità e invalidazione di risposte obsolete.

### Debug e watchpoint

Breakpoint/pausa/Step e snapshot del programma, più condizioni sui segnali:
per esempio "ferma quando supera una soglia" oppure "avvia una cattura".
L'utente propone debug attivato esplicitamente; con nessun debug/watchpoint
richiesto non deve esserci scansione degli8posti. Un watchpoint di trigger
acquisizione richiesto dall'utente è comunque un servizio attivo, anche senza
Step interattivo. Definire questo contratto nel piano, senza perdere trigger
esistenti. Resta necessario elaborare una richiesta di attivazione, cancellazione
o una risposta di sessione: nessun comando nuovo deve diventare invisibile
perché il percorso inattivo è addormentato.

### Risorse I/O

È arbitraggio e controllo dei permessi, non misura dei pin. Se due programmi
vogliono usare lo stesso bus o la stessa risorsa esclusiva, uno la possiede e
l'altro aspetta. Alla liberazione viene avvisato il prossimo. I227posti sono
capacità per righe/bus/pulse/topic, non227periferiche fisiche attive. `next()`
tenta già la notifica subito; il giro periodico ritenta le notifiche rimaste
pending quando la coda era piena. `io_pulse_round` controlla solo job realmente
attivi, le loro scadenze, annullamenti e la validità della riga. Candidati:
lista dei pending e risvegli legati agli eventi, preservando il retry quando
la coda piena si libera e la proprietà dei buffer hardware.

### Righe

Il cambio funzione è una transazione asincrona: disattivare il percorso vecchio,
attendere assestamento, impostare quello nuovo, attendere il completamento,
leggere la conferma e verificare la configurazione; poi notificare chi l'ha
richiesta. Fault, reset, Stop/rilascio e recupero possono avviare altre transizioni.
Il lavoro va ripreso a un completamento o alla prossima scadenza di assestamento.
La riga stabile non richiede un giro perpetuo di configurazione/readback.
Conservare il controllo fisico iniziale e le conferme di isolamento già previste.

### Misure/acquisizioni e collocazione sui core

Funzioni: letture puntuali ADC/livello, stream alla frequenza richiesta dal
programma, misura di frequenza/fronti, catture analogiche/digitali con trigger,
registrazione di valori già pubblicati. Quest'ultima non implica nuove letture
fisiche. Nessuna di queste misure della riga viene inventata dal giro a vuoto.
Il monitor globale alimentazione/corrente a10Hz è separato sul Core0.

Il campionamento veloce usa hardware/DMA e un worker `sampler` pinned Core0.
La catena non è però tutta sul Core0: il Runtime Core1 gestisce stato della
cattura, trigger, calibrazione, raccolta/impacchettamento; letture puntuali e
stream del `meter` chiamano anche `hal_analog_read` sincrono nel contesto del
chiamante. Quindi l'aspettativa dell'utente "misure su Core0" non è ancora
completamente soddisfatta. Il piano deve distinguere driver hardware, elaborazione
e consegna del risultato al programma, con risorse e buffer posseduti fino al
vero completamento. Frequenze e capacità delle acquisizioni utente conservate.

### Generatore

Produce onda/PWM o riferimento analogico tramite periferiche hardware; non
ricrea ogni fronte nel giro Runtime. Il servizio gestisce avvio/arresto, controlla
riga/protezioni quando attivo e consegna i completamenti. Il riferimento analogico
NET verifica il carico ogni10ms quando in uso. Inattivo senza risultato, stop o
cleanup pendente, il corpo fa solo alcuni test di flag: non accede all'hardware.
La chiamata stessa può essere evitata tramite stato/eventi; dopo aver spento
l'hardware può invece restare una conferma da consegnare, che non va persa.

### Gestione programmi

Upload/storage è in parte già nel Comm Core0. Il lato Runtime applica i comandi
al contesto VM: installare il pacchetto preparato, Start/Stop/Delete, swap e
trial con ripristino in caso di errore. Prima di staccare un programma aspetta
cancellazione I/O e isolamento confermati, così non libera memoria ancora usata
dall'hardware. Include la riconfigurazione manuale delle righe da Flow e il suo
rilascio alla perdita di sessione. Prepara anche lo stato per Flow: programma
caricato/in esecuzione, contesti vivi e tempi dei turni; il worker R2 elabora
parte della telemetria, ma il Runtime raccoglie ancora gli input a ogni giro.
Non serve riscrivere il programma in Flash a ogni passaggio. Comandi, completamenti,
scadenze trial e richiesta stato sono gli ingressi naturali per attivarlo.

Analisi solamente: nessuna nuova modalità debug, migrazione di acquisizioni,
cambio frequenze o riscrittura dell'esecutore applicata in questa fase di
spiegazione e decisione richiesta dall'utente.
