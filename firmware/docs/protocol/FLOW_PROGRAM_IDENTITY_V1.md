# FLOW-REC-01 — contratto del decoder, versione 1

Implementato su `firmware/flow-reconnection-identity`, piano `eef6dda7` e
[HAL R1](../architecture/PROPOSED_FLOW_REC_01_BOOT_ID_HAL_R1.md) approvati.
Schema, client, fixture ed evidenze sono consegnati nello stesso commit del codice.
La query è stata provata anche su Backbone reale via USB, con radio spente.
[Risultati e limiti](../../tools/FLOW_REC_01_IMPLEMENTATION_CHECKPOINT.md).

## Negoziazione e lettura

Protocollo principale 1. Hello/Info resta leggero: `Info.program_identity_version`
(tag14) uguale a1 annuncia la richiesta; assente/zero significa UNSUPPORTED per
il client. `Info.boot_id` (tag15) è opaco, 16byte oppure vuoto se sconosciuto.
Una riconnessione/Hello nuovo o un cambio UID invalida il contesto precedente.

Dopo Hello inviare `Frame.read_program_identity` (tag66), nonce uint64 nonzero
nuovo per richiesta, `expected_boot_id` dal Hello corrente. La risposta è
`Frame.program_identity` (tag67), con stesso request_id, UID e nonce espliciti.
Richieste con nonce zero o lunghezza boot diversa da0/16 sono rifiutate.

La query copia metadati in RAM: nessun hash, lettura/scrittura flash, deploy,
reset, sottoscrizione o Start. Conserva sessione/controllore e trasporti esistenti.
Può essere letta anche durante configurazione/recovery, senza aggirare i gate
delle operazioni che modificano lo stato.

Il client confronta UID atteso, nonce, boot corrente noto e `boot_mismatch`.
Boot differente richiede un nuovo Hello: non ripetere automaticamente deploy o
Start. Una risposta ottenuta prima del riavvio è inutilizzabile anche se slot,
digest e request_id coincidono. Con boot UNKNOWN la lettura diagnostica resta
possibile, ma il programma non può essere attestato per la riconciliazione.

## Semantica

`IdentityAvailability`: UNKNOWN0, ABSENT1, KNOWN2, UNSUPPORTED3. UNKNOWN significa
non attestabile; ABSENT è assenza accertata. Non usare zero-byte digest o slot come
fallback. Il supporto della richiesta è negoziato separatamente tramite Info.

`active` descrive il pacchetto realmente associato all'interprete. SHA-256 copre
tutti gli esatti byte SBBP e la stessa lunghezza di `LoadBegin.sha256`, senza
padding di partizione. LoadEnd verifica anche i byte mappati e conserva digest
per-slot; il boot ricostruisce il digest dallo slot salvato verificato. Il vecchio
setting SHA globale non è un'attestazione dell'immagine attiva.

A può restare attiva mentre B è READY; durante il trial, B è l'immagine associata
anche se il setting dello slot persistente indica ancora A. Rollback attesta A
dalla sua cache verificata e cambia generazione. Generazione identifica i confini
di associazione durante lo stesso boot, non un contatore persistente di deploy.
Overflow rende la disponibilità UNKNOWN, senza riciclare il contatore.

VM: UNKNOWN0, ABSENT1, LOADED_STOPPED2, EXECUTION_ENABLED3. EXECUTION_ENABLED
significa esecuzione abilitata, non attività CPU continua o assenza di pause di
singoli contesti. Lo Stop conserva digest e associazione. Durante una mutazione
il firmware restituisce UNKNOWN per VM/active; una richiesta ancora in coda
segnala STARTING/STOPPING/DELETING, mantenendo l'associazione effettiva corrente.
Solo STABLE è utilizzabile come attestazione conclusiva; TRIAL non è conferma.

Staging ha tentativo, digest atteso, dimensione, prefisso consecutivo scritto con
successo, fase, verifica ed errore dello stesso tentativo. Il digest atteso non è
il digest del prefisso. Dopo disconnessione conserva evidenza diagnostica come
INTERRUPTED, senza mantenere il permesso allo Start. Dopo reboot il tentativo
volatile è UNKNOWN. PROMOTED indica un tentativo concluso, non una seconda VM;
TRIAL_FAILED non equivale a verifica SHA fallita. Nessun download/ripresa è
implicitamente promesso da questi campi.

La configurazione riporta versione/revisione logica pubblicata quando disponibile.
Comm confronta il riferimento prima/dopo lo snapshot senza lock annidati; se
cambia o sta applicandosi, riporta UNKNOWN/transizione. Non attesta l'esecuzione
sincronizzata di tutti i peer. Manifesto progetto, sorgenti e inventario sono nei
ticket successivi, non ricostruibili automaticamente dal bytecode.

### Valori completi degli stati

| Campo | Valori wire |
|---|---|
| `vm_state` | 0 UNKNOWN; 1 ABSENT; 2 LOADED_STOPPED; 3 EXECUTION_ENABLED |
| `transition` | 0 UNKNOWN; 1 STABLE; 2 STARTING; 3 TRIAL; 4 ROLLBACK; 5 STOPPING; 6 DELETING; 7 BOOT_RESTORE |
| `staging.phase` | 0 UNKNOWN; 1 ERASING; 2 RECEIVING; 3 VERIFYING; 4 READY; 5 TRIAL; 6 PROMOTED; 7 INTERRUPTED; 8 REJECTED; 9 TRIAL_FAILED; 10 NONE |
| `staging.verification` | 0 UNKNOWN; 1 PENDING; 2 VERIFIED; 3 FAILED |

Le disponibilità governano i dati: con UNKNOWN/ABSENT non interpretare i campi
numerici/default come evidenza valida. Configurazione transitoria non autorizza
il riuso dei binding di osservazione. L'errore staging è il normale ErrorCode,
non un contatore o la conclusione della VM attiva.

## Client e fixture

`Client.program_identity()` esegue soltanto la lettura e valida la correlazione.
`program_identity_matches()` richiede boot/generazione noti, VM abilitata,
transizione STABLE e SHA attivo atteso. Usarlo solo dopo la validazione della
risposta nel contesto corrente. Non concede autorizzazione al deploy.
CLI: `tools/flow program-identity` se il wrapper usa questo checkout; in alternativa
`python tools/flow_cli.py --help` per la selezione del trasporto esistente.

[Fixture binarie](fixtures/flow-rec-01-v1/manifest.json): 18 campioni validi sintetici, più due frame negativi,
protobuf e COBS+CRC32 LE+delimitatore0, pacchetti SBBP A/B e hash nel manifest.
Il fixture massimo con security32B è un test del codec, non una busta radio
con MAC valido. Nessun dato/credenziale del dispositivo è incluso.

Rigenerazione dopo `cmake --preset sim` e build:

```sh
python test/flow_identity/fixtures.py build/sim/flow-python \
  build/sim/test/flow_cli_codec_peer docs/protocol/fixtures/flow-rec-01-v1
ctest --test-dir build/sim -R 'program_manager|flow_identity_fixtures|flow_cli'
```

Il generatore verifica il round-trip con il vero codec C e il decoder Python,
correlazione stale/UID/nonce, client legacy e invalidazione al cambio scheda.
Limiti: messaggio generato200B, massimo Frame protobuf conservativo255B,
COBS+CRC+delimitatore al massimo262B; fixture massima effettiva251/257B.
Sono sotto i gate384/392. Info cresce al massimo20B. Nel JSON atteso uint64 è rappresentato come stringa, bytes come base64 ed enum
come nome simbolico, secondo protobuf JSON. Gli scambi nel manifest elencano
l'ordine Hello/Info/richiesta/risposta e l'esito atteso; la fixture di budget
massimo è solo un test del decoder, non uno scambio semantico riproducibile.

Retry: se la lettura scade o il frame è invalido, scartare tutto il pacchetto e
ripetere solo la query con nonce nuovo nel contesto valido; non riusare una
risposta vecchia. Con boot cambiato ripetere Hello prima della query. Se lo stato
è transitorio, interrogare successivamente con frequenza limitata dal client;
non introdurre polling firmware, attese bloccanti o comandi correttivi impliciti.
Il helper di match attesta il programma: per riprendere osservazioni Flow deve
verificare separatamente compatibilità della configurazione, risorse e permessi.

Nessuna crescita della union
Frame: assert di dimensione/allineamento rispetto a Topology già presente.
