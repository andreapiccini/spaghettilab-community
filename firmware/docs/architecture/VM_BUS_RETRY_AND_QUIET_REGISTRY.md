# VM, pubblicazione senza attesa del mutex e Registry vuoto

Stato: consolidati nel profilo `v1-candidate` dopo il piano approvato
DEC-VM-BUS-RETRY e la correzione locale del giro Registry.
[Prove, immagine e limiti](../../tools/SINGLE_BOARD_FIXED_QUALIFICATION_2026-12-25.md).
Le precedenti varianti isolate e i loro fallimenti restano cronologia; non sono
la variante combinata qualificata. Nessun nuovo task, core o limite temporale.

## Contratti da preservare

- `hal_try_lock` è utilizzabile nel contesto task. `ERR_OK` trasferisce il
  possesso del mutex; `HAL_BUSY` non trasferisce alcun possesso. Non trasformarlo
  in un ciclo di attesa né usarlo da ISR.
- `internal_bus_try_publish` tenta il mutex prima di preparare la pubblicazione.
  In caso di occupazione non pubblica, non aggiorna i dati e non invoca callback.
  Una pubblicazione riuscita mantiene gli stessi controlli, permessi, ordine,
  commit e callback del percorso originale; le callback rimangono fuori dal lock.
  Gli altri chiamanti continuano a usare l’API bloccante esistente.
- Solo `publish` e `publish_bytes` della VM usano questa variante. Su `HAL_BUSY`
  conservano gli argomenti e riportano il PC alla stessa istruzione, restituendo
  il turno. Non confermano un successo anticipato, non aggiungono una coda e non
  replicano una pubblicazione già completata. Gli altri programmi possono avanzare.
- Il bit privato di retry viene azzerato nei percorsi di inizializzazione,
  caricamento, reset, trap, unload e Stop. Pausa, step e breakpoint devono
  distinguere un nuovo ingresso dal tentativo già iniziato. Non contare due volte
  la stessa syscall né lasciare stato pendente dopo l’uscita dal programma.
- Il giro Registry termina subito solo dopo aver verificato, sotto il mutex
  esistente, **tutte** le condizioni: nessun dispositivo, nessun risveglio
  pendente, lato remoto inattivo e nessuna richiesta, coda o token locale pendente.
  Se una condizione manca, percorre la manutenzione originale completa.
  Non è una cache periodica e non autorizza a saltare dispositivi configurati.
- I produttori conservano il percorso di pubblicazione e risveglio esistente.
  Una futura aggiunta di lavoro o risorse al Registry deve aggiornare i predicati
  autorevoli prima di poter riusare questa uscita anticipata. Non leggere lo stato
  fuori dal mutex né sostituirlo con una stima del tempo trascorso.

## Riproduzione e modifiche future

La preset `v1-candidate` imposta esplicitamente
`SBB_EXPERIMENT_VM_BUS_RETRY=ON` e
`SBB_EXPERIMENT_REGISTRY_QUIET_GUARD=ON`. I default generali restano OFF per
conservare i confronti storici; non assumere che una vecchia cache CMake
rappresenti il profilo qualificato. Il manifest lega sorgenti, flag e immagini.

Per modificare proprietà dei dati, retry, contesti o predicati, seguire
[AGENTS.md](../../AGENTS.md) e il piano architetturale prima del codice.
Preservare i casi di regressione `test_vm_bus_retry`, i controlli del bus,
Registry, scheduler e debug. Per una modifica che influenza i tempi usare il
confronto fisico breve concordato, quindi consolidare soltanto le funzioni
influenzate. La chiusura attuale della checklist non autorizza nuovi obiettivi
automatici né garantisce una latenza massima per carichi non provati.
