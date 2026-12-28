# DEC-FLOW-REC-01-IDENTITY — piano approvato

Stato: **APPROVATO e IMPLEMENTATO nella sessione corrente**. Ambito: richiesta corrente dell'utente
su FLOW-REC-01, con la sola parte di FLOW-REC-03 indispensabile a identificare
l'immagine associata alla VM. Ticket Flow collegati: 048, 049, 051, 052.
Base ispezionata: `9eed26d9`, branch di preparazione
`firmware/flow-reconnection-identity`. Prova funzionale sulla Backbone completata; [consegna e limiti](../../tools/FLOW_REC_01_IMPLEMENTATION_CHECKPOINT.md).

La richiesta definisce gli obiettivi funzionali. Questo piano precisa i nuovi
contratti di protocollo, pubblicazione e risorse richiesti prima del codice da
[AGENTS.md](../../AGENTS.md) e [CONTRIBUTING.md](../../CONTRIBUTING.md).
L'approvazione delle precedenti prove temporali non viene estesa a questo lavoro.

## Problema verificato nel codice

- `loader.c` verifica il digest del flusso ricevuto; `manager.digest` appartiene
  all'ultimo LoadBegin. Non è un'identità per-slot leggibile dell'immagine attiva.
- `verify.c:header` richiede che la dimensione SBBP dichiarata sia esattamente
  la dimensione verificata. Il digest riguarda tutti i byte, intestazione inclusa.
- Durante il trial di cinque secondi `swap.c` può aver già collegato ed eseguito B,
  mentre `manager.active` indica ancora A. Il cambio persistente dello slot viene
  commesso successivamente in `program_manager_round`.
- Un rollback può ripristinare A dopo un errore nella persistenza; il singolo
  setting SHA256 può già contenere B. Non va usato come prova dell'immagine A.
- `Status` usa telemetria pubblicata da Runtime; Comm non può leggere la VM.
- La disconnessione invalida il caricamento pronto/ricezione secondo la policy
  esistente. Non deve trasformarsi in un nuovo Start o in una ripresa automatica
  del trasferimento.
- `topology_discovery_expected` fornisce un piano pubblicato e rifiuta una
  transizione. Per questa query serve un riferimento leggero, senza copiare
  l'intero roster o associare dati appartenenti a due revisioni diverse.
- Frame usa già i tag 10..65; Info usa i campi 1..13; il protocollo corrente è 1.
  I nuovi numeri proposti sotto non riutilizzano campi pubblicati.

## Contratto proposto

Una singola richiesta, ammessa soltanto dopo il normale Hello e nei permessi
esistenti. Nessuna autorizzazione al deploy deriva dalla risposta. Nessuna
registrazione, sottoscrizione, azione Runtime, hash o lettura Flash nella query.

### Estensione additiva dello schema

Protocollo principale ancora **1**; capacità negoziata
`Info.program_identity_version = 1` nel nuovo campo **14**.
Assente/zero significa capacità non supportata: Flow non deduce il supporto
soltanto dal numero di firmware o dalla presenza di Status.

`Info.boot_id`, nuovo campo **15**, contiene al massimo 16 byte. È generato una
sola volta per avvio con il provider dedicato HAL R1 approvato e rimane immutabile tra Hello.
Non richiede radio accesa, nuove chiavi, scritture NVS o eFuse. Se non ottenibile,
la capacità della query resta distinguibile ma l'identità di avvio è UNKNOWN e
la riconciliazione autorevole non è consentita. Non inventare un fallback basato
su uptime o slot. È un identificatore di istanza, non una credenziale o prova di
autorizzazione.

| Nuovo messaggio Frame | Tag | Campi essenziali |
|---|---:|---|
| `ReadProgramIdentity` | 66 | `request_nonce` uint64 non zero; `expected_boot_id` 16 byte ottenuti da Info |
| `ProgramIdentity` | 67 | UID; boot_id e disponibilità; nonce della richiesta; generazione e validità; stato VM; transizione; immagine attiva; staging; riferimento configurazione |

Il nonce della richiesta è scelto da Flow ed è solo correlazione/freschezza;
non è una nuova autenticazione. La risposta restituisce l'identità di avvio
corrente anche in caso di mismatch, segnala il mismatch e non autorizza il riuso
di binding. Flow confronta nonce, UID e boot_id con il Hello corrente: una vecchia
risposta non sblocca il deploy dopo reboot, anche con request_id riciclati.
Le normali regole di request_id/cache/retry restano valide: per una nuova lettura
usare un nuovo request_id e nonce, non riutilizzare una risposta cache di prima.

Tutti i campi bounded in nanopb, nessuna callback o stringa variabile nuova.
SHA-256: esattamente 32 byte; boot_id: al massimo 16; nessun manifesto o roster
completo. Un messaggio completo sostituisce la paginazione in questo ticket:
una risposta parziale/CRC invalido non è una fotografia. Non servono token
persistenti, pagine mantenute in RAM o una scadenza con effetti sul dispositivo.

### Disponibilità, VM e transizioni

Ogni riferimento distingue esplicitamente **UNKNOWN, ABSENT, KNOWN, UNSUPPORTED**.
Lo SHA di tutti zeri non indica né immagine assente né digest noto: fa fede lo stato.

Stato VM: UNKNOWN, nessuna immagine associata, immagine caricata con esecuzione
ferma/disabilitata, esecuzione abilitata. Quest'ultimo non promette che tutti i
protothread siano eseguibili: possono attendere eventi o essere sospesi dal debug.
Non dedurre lo stato da `Status.running`, né avviare un programma per verificarlo.

Transizione: UNKNOWN, STABLE, avvio/sostituzione in corso, TRIAL non confermato,
ROLLBACK, arresto, eliminazione o ripristino di boot. Durante un intervallo in cui
la VM è in mutazione e manca ancora una pubblicazione completa, rispondere con
stato/immagine UNKNOWN e la transizione corrente; mai presentare A come attiva
soltanto perché è ancora lo slot persistito.

Dopo il collegamento completo e l'eventuale Start di B, Runtime può pubblicare B
con digest noto e transizione TRIAL. B è effettivamente associata ma **non ancora
confermata**. Solo dopo il commit già previsto la transizione diventa STABLE.
Flow deve richiedere lo stato/transizione atteso oltre al digest: il trial non
costituisce conferma del deploy. Il rollback pubblica allo stesso modo A con una
nuova generazione, mantenendo ROLLBACK fino alla conclusione.

### Immagine attiva e generazione

Il riferimento attivo comprende disponibilità, SHA-256 e lunghezza esatta SBBP.
È legato allo slot/puntatore realmente collegato da Runtime, non a candidate,
ultimo LoadBegin o singolo setting SHA256. Un programma fermo può conservare
un'immagine associata e il suo digest. Una fixture locale senza metadati attestati
è UNKNOWN, non ABSENT e non attribuita a uno slot arbitrario.

La generazione è uint64, valida entro il boot_id. Avanza quando cambia
l'associazione della VM (detach/attach, incluso rollback), non ad ogni query,
Hello o giro. La conferma del trial può cambiare la transizione senza ricaricare
B; Stop/Resume senza sostituzione non inventano un nuovo artefatto. Valore iniziale
e incrementi saranno fissati nei test; al wrap si invalida la disponibilità,
senza riuso silenzioso o nuove azioni sulla VM. Boot_id distingue i riavvii.

### Staging e prefisso ricevuto

Riferimento separato con disponibilità e identificatore uint64 di tentativo,
anch'esso relativo al boot_id; SHA atteso; lunghezza totale; numero di byte del
prefisso contiguo ricevuto con scritture terminate con successo; fase e risultato
della verifica; eventuale errore. **Prefisso significa byte consecutivi confermati,
non una promessa di presenza/verifica del resto della partizione.** Il digest
atteso non è presentato come digest già verificato del prefisso.

Ogni LoadBegin accettato crea un tentativo nuovo e invalida l'identità dello slot
che sarà cancellato. Contatori, digest, esito e tentativo vengono pubblicati
insieme sotto il lock esistente. Il prefisso avanza solo dopo la scrittura
riuscita. Un errore non accredita byte parzialmente scritti come confermati.

LoadEnd conserva le verifiche esistenti e attesta anche i byte effettivamente
mappati dello slot con SHA-256 standard; il risultato deve corrispondere al digest
atteso dello stesso tentativo prima di dichiarare VERIFIED. La cache per-slot
conserva digest e lunghezza verificati. Non si aggiungono algoritmi crittografici.

Alla disconnessione si conserva la sola evidenza diagnostica coerente in RAM:
tentativo interrotto, prefisso ed esito già raggiunto. Non si mantiene un permesso
allo Start che il lifecycle attuale revoca. Dopo reboot lo staging non persistito
è UNKNOWN, non un falso pacchetto assente o un offset riprendibile. La promozione
completata distingue il tentativo terminato dall'immagine ancora candidata.
Un fallimento del trial non equivale a un fallimento dello SHA del pacchetto.

### Configurazione effettivamente applicata

Aggiungere un getter leggero a topology_discovery: disponibilità, versione e
revisione del piano pubblicato, con indicazione di transizione. La versione zero
può essere valida. Questa è la configurazione logica pubblicata/applicata della
Backbone; non attesta che ogni peer del cluster stia eseguendo il suo frammento.

Comm legge il riferimento prima e dopo la copia del Program Manager, senza lock
annidati. Se cambia o è in applicazione, lo dichiara UNKNOWN/transitorio, senza
mescolare la configurazione vecchia con una nuova associazione VM. Nessuna copia
del piano, nuova persistenza o scansione della rete. Inventario, manifesto,
descrittori e attestazione globale restano nei ticket successivi.

## Proprietà e punti di pubblicazione

1. **Comm/loader:** proprietario del tentativo e della verifica; SHA dei byte
   ricevuti e dello storage, contatori, invalidate/verified per-slot. Lavori lenti
   sempre fuori dal lock. Hash al caricamento/boot, mai nella query o nel giro VM.
2. **Runtime:** proprietario dell'associazione effettiva, generazione, stato VM
   e fase di sostituzione/rollback. Pubblica metadati bounded al confine esistente,
   prima che una fotografia possa dichiarare l'associazione valida. Nessun nuovo
   task, coda o lettura diretta dei contesti VM da Comm.
3. **Comm/commit esistente:** conclude la transizione soltanto quando il commit
   previsto ha avuto successo. Non anticipare né spostare il commit persistente.
4. **Query Comm:** copia un unico snapshot sotto `manager.lock`, rilascia il lock,
   poi acquisisce il Frame di risposta, preservando l'ordine manager → Frame.
   Nessun lock trattenuto durante invio o Flash. Stessa policy per USB e tunnel
   esistenti; non aggirare controllore, modalità, sessioni o autenticazione radio.
5. **Avvio:** dopo la verifica già presente del pacchetto salvato, ricostruire il
   digest sull'esatta lunghezza SBBP mappata; nessun nuovo formato NVS. Non fidarsi
   del setting SHA256 globale quando potrebbe riferirsi al candidato fallito.

## Budget e gate obbligatori

Questi sono limiti proposti da verificare, **non misure già ottenute**.

| Risorsa | Limite |
|---|---|
| Nuovi task, code, buffer heap e scritture persistenti della query | 0 |
| RAM statica aggiuntiva totale MCU | massimo 256 byte, incluso boot_id, metadati slot/tentativo e handler |
| Nuovo codice IRAM selezionato / budget timer | 0 byte aggiunti; non toccare linker, timer, clock o priorità |
| Stack massimo del nuovo handler Comm | 384 byte; Frame rimane condiviso, mai sullo stack |
| Nuovi helper di pubblicazione lifecycle Runtime | massimo 64 byte di frame ciascuno, fuori dal giro caldo |
| Risposta protobuf massima, Frame e security radio inclusi | massimo 384 byte |
| Wire COBS con CRC e delimitatore | massimo 392 byte, sempre sotto il limite esistente 600 |
| Incremento massimo Info con capacità e boot_id noto | 20 byte protobuf |
| Aumento union `sbb_Frame` / cache Frame esistenti | 0, da verificare sui layout MCU |

Se un gate non è rispettato, fermare l'adozione e proporre una revisione; non
riallocare stack, ridurre capacità o allargare limiti per far passare il test.
La lettura non deve aggiungere lavoro periodico significativo a Runtime.

## File e compatibilità

- `definitions/flow.proto`, `flow.options`: campi/tag/enum nuovi; rigenerare con
  generatori esistenti, senza editare manualmente i prodotti.
- `message_codec.h`, codec/casi: estendere soltanto il limite di tag e i casi.
- `flow_channel.c` e header privati/pubblici: boot identity immutabile, Info.
- `program_manager` loader/boot/swap/manager/header: metadati e snapshot coerente.
- `topology_discovery` header/apply: riferimento applicato leggero, sola lettura.
- `mode_manager`: classificare la query come lettura, preservando tutti i gate.
- `flow_cli.py`: lettura e verifica di UID, boot, nonce, stato e digest; nessun
  percorso che chiami deploy o Start come conseguenza della riconnessione.
- test codec, lifecycle Program Manager, threading e fixture decoder Flow.

Vecchi client continuano con protocollo 1, Hello/Info/Status/Load invariati e campi
sconosciuti ignorabili. Nuovi client richiedono capacità esplicita per scheda.
Nessuna migrazione di partizioni, ISA, pacchetti, driver o NVS. Il firmware vecchio
non fornisce questa attestazione: niente fallback al solo slot o running.
Il rollback firmware resta possibile: non viene scritto nuovo stato persistente.

## Matrice di accettazione e fixture

| Caso | Attestazione da verificare |
|---|---|
| A associata, B in ricezione | Attiva A; staging B, tentativo e prefisso corretti; VM invariata dalla query |
| A associata, B VERIFIED/READY | Ancora A; B separata; LoadEnd non vale come attivazione |
| B in trial | B solo dopo pubblicazione Runtime completa; TRIAL non confermato; nessun falso A stabile |
| B confermata | B, generazione corretta, STABLE dopo il commit, staging non scambiato per attivo |
| Rollback ad A, anche errore di persistenza | A verificata dal suo slot; nuova generazione; nessun uso del setting SHA di B |
| Reboot e vecchia risposta | Nuovo boot_id; vecchio nonce/boot respinti dal client, anche con stessi slot/digest/request_id |
| Query durante detach/attach/stop | Snapshot completo coerente o UNKNOWN transitorio, mai campi provenienti da immagini diverse |
| Disconnessione dopo chunk e prima/durante verifica | Stesso tentativo/ultimo prefisso confermato; interrotto/risultato preciso; nessuna ripresa o Start impliciti |
| Boot salvato, nessuna immagine, fixture locale | Rispettivamente digest ricostruito, ABSENT, UNKNOWN quando non attestabile |
| VM ferma, configurazione cambiata/in applicazione | Stato preservato; riferimento nuovo o esplicitamente UNKNOWN, nessun Start/commit |
| Capability legacy e lettura incompleta | Legacy UNSUPPORTED; CRC/frame incompleto scartato, nessuna attestazione parziale |
| Massimi protobuf/nanopb/COBS | Valori massimi reali, hash 32 byte, security radio, limiti statici e wire rispettati |

Test attraverso il vero codec e il lifecycle simulato, inclusi query senza
avanzare Runtime e assenza di scritture/azioni della query; test concorrenti per
la pubblicazione. Non sono simulazioni usate per dichiarare prestazioni del timer.
Regressioni proporzionate a CONTRIBUTING: SIM, sanitizer quando disponibile,
threading dei moduli toccati, compatibilità legacy e build ESP32-S3. Riportare
separatamente limiti dell'ambiente e verifiche fisiche non eseguite.

Consegna Flow dopo implementazione: commit pubblicato su branch, schema e options,
capability versione 1 e tabella numeri, guida di validazione/retry, fixture binarie
protobuf e COBS+CRC con manifest JSON, SBBP A/B e relativi SHA attesi. Fixture per
tutti i casi principali e per una risposta obsoleta. Non sono un'autorizzazione
al deploy né attestazione dell'intero progetto distribuito.

## Alternative scartate e ripristino

- Usare manager.active/Status.running/ultimo digest: produce attestazioni errate
  nel trial, staging o rollback; contrario al requisito.
- Hash nella query o accesso Comm alla VM: costo non bounded e ownership errata.
- Solo contatore di boot o uptime: può essere riciclato/reset; identificatore di
  avvio opaco più correlazione della richiesta evita il riuso accidentale.
- Sidecar persistente/manifesto/sorgente/download: modifica storage non necessaria
  per questa query; rimandata ai ticket dedicati.
- Nuovo task o buffer di fotografie paginabili: non serve per una risposta bounded.

Implementazione su branch isolato; rollback al commit base, senza modifiche NVS.
Conservare il candidato timer R50 e il banco attuale. Nessun caricamento firmware,
reset, eFuse o rilascio main/tag è parte della preparazione del piano.
