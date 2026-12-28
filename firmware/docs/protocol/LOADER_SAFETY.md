# FLOW-REC-01-SAF: evidenza Safety del caricamento

Estensione additiva di FLOW-REC-01, base `1653b724`, sul ramo
`firmware/loader-safety-readback`. Contratto architetturale autorizzato dalla
richiesta dell'utente: [piano](../architecture/LOADER_SAFETY_READBACK_PLAN.md).
La decisione Safety permette scritture del loader; non autorizza deploy,
Start, controllo del cluster o associazioni di progetto.

## Schema, scoperta e correlazione

Sorgenti definitivi: `definitions/flow.proto`, `flow.options`, `published.lock`.
`protocol_version` resta 1; dopo Hello verificare `Info.loader_safety_version == 1`.
L'assenza/zero significa capacità non supportata: non inventare un consenso.
`Info.program_identity_version` resta 1. `Info.loader_safety_test_control` è true
solo nella compilazione banco esplicitamente selezionata, mai in quella normale.

`ReadLoaderSafety` (body 68) contiene nonce uint64 nonzero e boot ID atteso di
16 byte. `LoaderSafetyStatus` (69) riporta UID, boot ID e disponibilità, nonce,
boot_mismatch, decisione/motivo, ID del permesso, controller e configurazione,
staging, ID ammesso dal tentativo e decisione specifica di quel tentativo.
Confrontare request_id, UID selezionato, boot ID confermato da Hello e nonce.
Un boot diverso, disponibilità sconosciuta o nonce errato impedisce l'uso della
risposta. Un nuovo Hello può cambiare l'autorità logica: acquisire nuovamente
l'evidenza, senza riutilizzare quella della sessione precedente.

Decisioni: UNKNOWN=0, ALLOWED=1, DENIED=2. Soltanto ALLOWED è un consenso.
Motivi: UNKNOWN=0, READY=1, INITIALIZING=2, POWER_UNKNOWN=3, ALERT=4,
TRIPPED=5, SHUTDOWN=6, CONFIGURING=7, BENCH_INTERLOCK=8, EPOCH_EXHAUSTED=9,
CONTROLLER=10, BOOT=11, CONFIGURATION=12, STALE_PERMIT=13, ATTEMPT=14, MODE=15.
I motivi descrivono il blocco osservato, non un'autorizzazione implicita in
presenza di altri dati mancanti. Una lettura potenza fallita/scaduta o una
configurazione non attestabile dà UNKNOWN e impedisce comunque la scrittura.
WARNING da solo non equivale a TRIPPED; nessuna soglia è stata modificata.

Le disponibilità usano l'enum esistente: UNKNOWN=0, ABSENT=1, KNOWN=2.
Un tentativo non attestabile è distinto da nessun tentativo. Il riferimento
configurazione ha gli stessi significati di FLOW-REC-01: versione/revisione della
configurazione Topology effettivamente pubblicata, oppure assenza nota. Non è
un hash dei livelli elettrici istantanei o del progetto Flow.

Controller: trasporto, epoch della sessione, nodo e UID della Backbone gateway.
Su USB diretta l'UID è quello della Backbone stessa; non identifica il computer
Mac o una persona. Sul tunnel CAN viene usata l'incarnazione confermata dal
management CAN, senza pretendere che il gateway sia un dispositivo I/O della
configurazione applicativa. Non sono nuovi meccanismi di autenticazione.

## Identificatore e tentativo

Il permesso è opaco per Flow, lungo 28 byte: boot16 + generazione Safety uint64
LE + epoch Flow uint32 LE. Non è segreto né sufficiente da solo ad autorizzare
una scrittura: firmware ricontrolla sessione, policy e tentativo. Resta stabile
mentre il consenso continua a essere valido. Revoca, riarmo, cambio di autorità,
configurazione e passaggi di modalità che rendono il loader non disponibile
invalidano la vecchia generazione. Campioni sani ordinari non rinnovano l'ID.
Un intervallo senza evidenza potenza sufficientemente fresca impedisce il
ripristino silenzioso del vecchio consenso. Esaurimento della generazione:
UNKNOWN/EPOCH_EXHAUSTED, nessun riavvolgimento a un valore precedente.

Client nuovo:

1. Hello, verifica capacità e identità, query correlata con ALLOWED.
2. LoadBegin include `safety_permit_id`. Il Result restituisce `load_attempt`
   nonzero, ID ammesso e `confirmed_prefix=0`.
3. Ogni LoadChunk include lo stesso `load_attempt`. ACK restituisce tentativo,
   ID ammesso e prefisso contiguo confermato; verificare tutti i riferimenti.
4. LoadEnd include tentativo e ID. Result riporta gli stessi riferimenti.
   La verifica del candidato non significa che sia attivo: usare il readback
   ProgramIdentity per l'immagine associata alla VM, separatamente dallo staging.

Dopo revoca il vecchio tentativo rimane legato al vecchio ID, anche dopo un
riarmo immediato. Vecchi Chunk/End e Begin con il vecchio ID sono negati. Serve
un NUOVO Begin esplicito, con il consenso nuovo: esso ritira la vecchia ricezione
non riprendibile ed esegue un nuovo erase. La query non esegue questa operazione.

La fase staging è l'ultimo avanzamento osservato dal loader: se la revoca è
avvenuta senza un successivo comando, può ancora indicare RECEIVING. Non è
un consenso a continuare: `attempt_decision=DENIED` e l'ID ammesso diverso dal
corrente attestano il blocco. La query non cambia la fase per simulare una
cancellazione o una ripresa; il primo comando negato/nuovo Begin aggiorna il
lifecycle secondo il suo contratto.

Client legacy può omettere i campi nuovi: Begin viene legato implicitamente al
consenso corrente ed è comunque sottoposto alla Safety. Un vecchio tentativo
non viene sbloccato dal riarmo. Dopo un NUOVO Begin, invece, un Chunk legacy
senza identificatore non può attestare a quale tentativo apparteneva: per
questa garanzia completa è necessario il client con i nuovi campi. Wire
compatibilità non significa permesso di scrivere quando la Safety è UNKNOWN.

## Confine flash, concorrenza e prefisso

Il controllo Flow precede dedup e ACK rapido; il loader ricontrolla e usa la
prenotazione Safety al confine HAL. Begin erasa lo slot inattivo per settori
4096 byte, ognuno ammesso separatamente. Chunk scrive al massimo 512 byte.
La prenotazione serializzata dal lock Safety è il punto di ammissione di UNA
chiamata backend. Il lock non viene mantenuto durante flash o attese SDK.
Se arriva una revoca dopo quell'ammissione, quella sola chiamata può terminare;
la successiva è negata. Non si può abortire retroattivamente una chiamata flash
iniziata. `operation_in_flight` descrive la prenotazione ancora aperta, non
una promessa di osservabilità istantanea da USB: Comm può essere occupata
nella chiamata e rispondere alla query soltanto dopo il completamento.

Se la scrittura ammessa riesce, il prefisso e lo SHA ricevuto avanzano anche se
il risultato finale è HAL_FORBIDDEN per la revoca sopraggiunta. Il readback
mostra quel prefisso confermato. Se il backend fallisce, il prefisso non avanza:
non è una garanzia che nessun bit fisico sia stato modificato prima dell'errore.
Durante erase il prefisso ricevuto rimane zero e non misura i settori cancellati.

End non scrive flash: verifica digest, immagine e metadati in RAM. Controlla il
consenso all'ingresso e prima della pubblicazione READY. Revoca durante verifica
impedisce READY; se l'ultima ammissione alla breve finalizzazione è già avvenuta,
quella finalizzazione può completarsi. Una receipt è sempre riferita al suo
ID: non prova che il consenso sia ancora valido quando Flow la riceve.

Un retry identico arriva prima al controllo corrente, quindi un vecchio ACK o
Result memorizzato non scavalca una revoca. Risposte già trasmesse/accodate
prima della revoca possono ancora arrivare come ricevute storiche: verificare
il loro ID e usare una query nuova per conoscere il consenso corrente.
Un timeout non autorizza né resume né un nuovo Begin automatico. Rileggere lo
stato; la decisione di ricominciare il caricamento resta esterna alla query.

Query: soltanto lettura di snapshot e normale invio risposta; nessun Start,
Stop, erase, scrittura flash/configurazione, riarmo, incremento generazione o
ripresa del trasferimento. Le modifiche di sessione dovute a Hello restano
separate. VM/slot attivo non vengono cambiati dai controlli del loader.

## Limiti, risorse e fixture

Nessun nuovo task, coda, mutex o buffer dinamico. Budget architetturale della
nuova parte: massimo 128 byte statici MCU, Frame union invariata, handler con
frame individuale <=512 byte, fence callback <=128 byte. Misure ELF e limiti
fisici applicati sono nel rapporto di consegna; non dedurre il costo runtime
dal solo conteggio delle righe di codice.

Pacchetto SBBP resta <=131072 byte, Chunk 512, packet COBS/CRC <=600. Il test
codec usa Chunk valido massimo, index255 e UID/request/attempt massimi, anche
con i 32 byte del campo security: nessuna riduzione della capacità di trasporto.
Le opzioni nanopb fissano boot16 e permit28. La query non include manifesti,
bytecode o sorgenti; tali interrogazioni rimangono separate.

[Manifest e campioni](loader-safety-fixtures/manifest.json): protobuf grezzo e
frame completo COBS/CRC emessi dal codec C firmware, valori decodificati attesi,
ordine e comando di rigenerazione. Pacchetti A/B e hash sono gli stessi byte
SBBP di LoadBegin.sha256. I casi sono sintetici; non sono catture fisiche.

## Procedura banco senza guasti elettrici

Una Backbone di sviluppo, sola USB, VM assente e tutte le 16 righe FREE/isolate;
nessun corto, sovraccarico, seconda scheda o periferica. Verificare che la porta
sia libera (`lsof /dev/cu.usbmodem101`), UID e boot dopo Hello. Non terminare
processi Flow di altri né iniziare aggiornamenti mentre la porta è occupata.

1. Installare mediante la procedura OTA protetta esistente la variante compilata
   con `-DSBB_LOADER_SAFETY_BENCH=ON`, verificando hash e conferma SDK dell'avvio.
   Nessuna modifica di eFuse, chiavi o bootloader. La compilazione normale ha OFF.
2. Verificare Info.loader_safety_test_control=true. Il body 70 è un interlock
   negativo riservato alla USB locale, con conferma, boot atteso, VM ferma e
   righe isolate. REVOKE nega soltanto il loader; REARM rimuove soltanto quel
   blocco, se la Safety reale è già sana. Non cancella trip/latch, non abilita
   uscite e non cambia limiti. Se rifiuta il riarmo, fermarsi e leggere il motivo.
3. Usare un unico client aperto per tutti i passaggi. Non usare comandi CLI
   separati che inviano un nuovo Hello fra revoca e verifica: cambierebbero
   anche l'autorità, confondendo la prova.

Esempio ripetibile, dopo build/generazione protobuf e installazione banco:

```sh
python firmware/tools/loader_safety_bench.py \
  --port /dev/cu.usbmodem101 \
  --proto-dir BUILD/flow-python \
  --uid 0x1c2904c21524 \
  --package firmware/docs/protocol/loader-safety-fixtures/package-B.sbbp \
  --output loader-safety-board-result.json \
  --confirm-candidate-write
```

Lo script controlla l'identità, legge due volte senza alterare la VM, esegue
Begin/revoca/riarmo immediato, tenta vecchi Chunk/End/IDBegin e li pretende negati.
Poi un nuovo Begin, Chunk0 confermato a512, revoca fra Chunk e verifica del
prefisso dopo diniego/riarmo. Infine un caricamento nuovo completa End verificato
ma NON Start; viene eliminato esplicitamente soltanto il candidato della prova.
Il programma attivo deve essere assente prima dell'avvio del banco. Non usare
questa procedura per cancellare programmi dell'utente.

4. Conservare JSON e fallimenti originali, distinguendo errori dello script da
   risultati firmware. La simulazione della revoca dentro una singola scrittura
   è distinta da queste prove reali fra comandi: non attribuire al banco fisico
   un punto di revoca che non è stato osservato.
5. Ripristinare con OTA protetta la variante normale OFF, confermare avvio e
   capability, controllare VM assente/righe isolate, chiudere il client e
   verificare nuovamente `lsof` vuota. Nessuna eFuse o soglia va modificata.

Rollback dell'implementazione: immagine FLOW-REC-01 precedente, SHA
`000ad34f4a57ad501833c18d9afbb1ab40ba93f8152b5b7ff83b59094b4080a5`,
già conservata localmente. Il firmware precedente non annuncia la capability;
Flow deve riconoscerlo e non fingere che la nuova evidenza sia disponibile.
