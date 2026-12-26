# Epoch non bloccanti e ProgramManager inattivo

Consolidamento25dicembre, coperto dalla delega esplicita sul timing.
[Prove, immagine e limiti](../../tools/TIMER_100US_FOLLOWUP_2026-12-25.md).
Le precedenti decisioni VM/bus/Registry restano valide: nessuna riscrittura
di macchine a stati, nessun servizio attivo diradato o funzione rimossa.

## Token di invalidazione

`internal_bus_program_epoch()` legge acquire un atomic_uint allineato4 B.
Il contatore originale e le tabelle restano sotto il mutex. Lo snapshot viene
pubblicato release al termine della rimozione dei topic utente, dopo il rebuild
e prima dell'unlock; init pubblica0 prima dell'avvio dei contesti. Il wrap
resta identico. Il getter non autorizza accessi diretti alle tabelle e non
restituisce una coppia coerente valore/epoch: usare le API bloccanti apposite.

`flow_channel_epoch()` legge soltanto lo snapshot atomico della sessione.
Init pubblica1 dopo la creazione riuscita del mutex; prima/fallimento restituisce0.
Comm pubblica il nuovo token **all'inizio del ritiro** della sessione, dopo
l'incremento anti-zero e prima della pulizia delle vecchie code sotto lock.
Una lettura può quindi invalidare prima il lavoro vecchio, senza attestare che
la pulizia sia già terminata. Invio, retention, dedup e accessi coerenti alle
code continuano a confrontare la generazione sotto il mutex esistente.
I nuovi comandi della sessione sono ammessi dal solo Comm dopo il clear.
Il token non sostituisce autenticazione, ownership o controllo delle risorse.

Chi aggiunge un nuovo writer dei contatori deve aggiornare lo stesso snapshot
nel punto di linearizzazione documentato. Non aggiungere cache periodiche o
letture non sincronizzate; cold init non è una reinizializzazione concorrente.
Sul targetS3 i getter sono load32bit con barriere senza chiamate bloccanti;
non estendere questa attestazione a un altro target/toolchain senza verifica.

## Riepiloghi privati del ProgramManager

Tutte le mutazioni delle macchine a stati restano sotto `manager.lock`.
Il Runtime legge soltanto un riepilogo acquire per decidere se il giro è
inutile. Se non è quieto esegue integralmente il percorso precedente.

- Manual rows: quieto solo con stageIDLE,nessuna riga posseduta,nessuna
  cancellazione e nessun requestid. `manual_unlock()` pubblica il predicato
  release prima di OGNI unlock, compresa l'uscita anticipata con Meter occupato.
  `program_manual_release()`, chiamata sotto il lock altrui, pubblica anche
  quando richiede cancellazione. Righe possedute non sono considerate inattive:
  controlli di sessione, readback, cancellazioni e isolamento restano attivi.
- Reconfiguration: quieto soltanto inCONFIG_IDLE. `config_unlock()` pubblica
  la fase prima di tutte le uscite, comprese API Comm e lettori sotto lock.
  Ogni transizione futura deve usare lo stesso helper. Le fasi RESERVED,
  REQUESTED,ISOLATING,PREPARED,DECIDED,DONE non vengono saltate dal riepilogo.

I produttori mantengono il comando/risveglio esistente e pubblicano prima del
rilascio. Una lettura quieta precedente all'arrivo del lavoro può rinviare
al prossimo risveglio, come un giro concluso prima della richiesta; non perde
né conferma un'operazione. Non sostituire i predicati con il solo numero delle
righe o dispositivi e non usare un try-lock che possa affamare lavoro attivo.

Costo totale linker24 B statici interni, nessun nuovo heap/PSRAM, task, coda,
buffer o riduzione di capacità. Restano pin, protezioni, frequenze, tempi di
sicurezza e il percorso di fallimento esistente.

## Diagnostica e verifiche future

La nuova sonda lockR2 identifica il proprietarioRuntime, non soltantoCore 1.
Il flag 16 nel record della ripresa significa che l'IRQ ha interrotto lo stesso
task che poi ha ripreso. I vecchi dati senza questa attribuzione rimangono
Core 1-wide; fase e coincidenza non sono uno stack né una prova di CPU esclusiva.
Mai sommare massimi di scadenze diverse o syscall a frammenti che le contengono.
Gli osservatori sono compilatiOFF nel consolidato.

Per modifiche future: confronto fisico rapido sul carico dichiarato prima del
consolidamento, poi bus/epoch, debug/sessione, manual rows/reconfigure, swap,
catture e OTA pertinenti. I test host e concorrenti non attestano microsecondi
sulla scheda. Non dichiarare tutte le funzioni o il limite 100 µs sulla base di
una misura favorevole; la qualifica 20/20 originale resta separata.
Per ulteriori spostamenti di codice usare `tools/check_r2_iram.py`: codice,
letterali e allineamenti, non soltanto le dimensioni dei simboli.
