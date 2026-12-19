# DEC-CORE0-CLOCK-PEER-EVENTS-20261219

**Priorità aggiornata:** proposta soltanto. Non implementare prima della diagnostica CAN campionata; procedere solo se i dati indicano che questo percorso pesa abbastanza da giustificare la modifica.

Piano della sessione autonoma CPU/RAM, ancora autorizzata esplicitamente dall’utente. Applicare soltanto dopo selezione/ripristino di TUNNEL-COPY. Ticket CAN-01/CTX-01 e binding clock CAN esistente. Nessun cambiamento a priorità, tempi di clock, prove, creazione/ereditarietà delle epoche, fencing, capacità o formati.

## Problema e percorso dei dati

Il task CAN, ogni millisecondo, scorre fino a 125 timestamp peer sotto BridgeLock per aggiungere i peer vivi alla mappa `known`, anche quando il publisher è già stabile e nessun peer cambia. `known` è intenzionalmente persistente: perdere heartbeat non deve far dimenticare un peer senza risposta e autorizzare una nuova epoca. Non cancellarne i bit per diminuire il costo.

La scrittura runtime non nulla in `bridge.peers[node]` avviene soltanto in `can_identity_receive`, dopo validazione completa dell’Heartbeat, sotto BridgeLock. Lo conferma la ricerca di tutti gli assegnamenti. `can_clock_network_receive` contiene anche un percorso Heartbeat che aggiunge `known` soltanto se il timestamp coincide esattamente con il suo successivo campionamento del tempo; sul target quei campionamenti possono differire. Eliminare semplicemente la scansione senza coprire questa scrittura perderebbe peer: vietato.

## Modifica proposta

Aggiungere un helper privato nello stesso modulo CAN, da chiamare con BridgeLock già posseduto, subito dopo l’aggiornamento validato di `bridge.peers`. Quando il clock è già publisher, aggiunge il nodo remoto valido alla mappa `known` esistente. Non crea prove, non verifica peer, non cancella bit e non aggiunge cache o contatori. Lasciare intatto il precedente percorso Heartbeat nel ricevitore clock.

Nel round conservare la scansione completa ogni volta che il publisher non era già attivo, prima della chiamata che può attivarlo: copre avvio, nuovo proprietario USB, clock non mappato e cambio nodo (che prima disattiva il publisher). Con publisher già attivo gli aggiornamenti validati sono coperti dall’helper; evitare soltanto la ripetizione del giro sui 125 timestamp. Conservare inoltre una scansione completa al censimento già esistente di 32 secondi, senza nuovo timer. Fino alla mappatura il percorso originale resta interamente attivo. Query, challenge, peer verificati, budget RPC, scadenze 100 ms/3 s, domain e pubblicazioni 900 ms restano originali.

File: `can_private.h` (solo contratto interno con lock posseduto), `identity.c` (unico evento di aggiornamento), `clock_network.c` (helper e selezione della scansione). Nessuna API pubblica o nuova dipendenza fra moduli. Uno snapshot `was_publisher` va letto dopo le eventuali invalidazioni/cambi nodo e prima dell’attivazione del publisher nel round.

## Differenza e rischi da verificare

Un heartbeat valido del publisher stabile viene ricordato al momento dell’aggiornamento invece che al successivo giro CAN: stesso stato intenzionale di peer osservato, senza attendere la coincidenza di due campionamenti di microsecondi. Questo anticipo è conservativo: non produce una nuova epoca né aggira una prova. Le mappe restano sticky come prima. L’inizializzazione azzera il bridge prima di creare clock e collega il ricevitore HAL soltanto dopo; una nuova inizializzazione quindi non eredita aggiornamenti senza helper. Mai usare un bitset di soli peer attualmente presenti per dimenticare witness senza risposta.

Rischi: un assegnamento non coperto, salto della prima scansione dopo ritorno USB/collisione, accettazione di heartbeat malformato, lock ricorsivo o bit locale. Helper senza lock aggiuntivo, validazione nodi e esclusione locale; inventario degli assegnamenti e test startup/role/node. L’helper non deve essere chiamato da frame non validati. La scansione completa di censimento è una riconciliazione supplementare, non una scusa per ritardare un peer nuovo.

Zero nuove allocazioni e RAM statica/PSRAM, capacità e stack allocati invariati; audit del delta per ogni frame massimo +32 B. Una chiamata e un bit update per heartbeat valido quando publisher, invece di 125 letture ad ogni giro stabile. È una valutazione del lavoro dal codice, non una misura del guadagno prima del collaudo. DMA non sostituisce questa manutenzione di stato: si usa l’evento già validato anziché rileggere periodicamente tutta la tabella.

## Verifica e scelta

Una variante, build/audit prima di OTA, stessa B/USB sola/240 MHz/EMPTY/nopeer e flag CPU ON/CAN OFF. Riferimento più recente mantenuto; 60 s fisici, riscaldamento dichiarato. Mantenere soltanto Core 0 oltre un punto migliore, Core 1 non peggiore di oltre un punto, RAM invariata e nessun errore/reset/perdita. Altrimenti ripristino protetto e revert dei soli tre file; conservare l’esito.

Dopo un beneficio misurato: can_clock_core/can_clock_network/can_bridge normali e ASan/UBSan, can_threads; nuovo caso deterministico separa di almeno 1 µs aggiornamento identità e ricevitore clock, prova che un peer valido viene interrogato dopo publisher stabile, che un heartbeat malformato non viene ricordato, e che il ritorno USB recupera un peer visto mentre publisher disattivo. Conservare tutti i casi epoche indipendenti, peer senza risposta e clock-domain/fencing. Sono controlli host di correttezza, non misure CPU simulate.

La rete fisica con più schede e il costo sotto carico restano aperti: il banco attuale senza peer dimostra solo il consumo. Nessuna chiusura di ticket o attestazione di tutte le funzioni. Readback SDK/journal, nuova CI, consolidamento e diagnostica OFF separati.
