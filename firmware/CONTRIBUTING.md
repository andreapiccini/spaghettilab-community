> Nuovo confronto temporale separato: [profilo misurato, costi e limiti](docs/architecture/TIMER_PRECISION_CANDIDATE_2026-12-25.md). La preset `timer-precision-candidate` riproduce le scelte sperimentali; `v1-candidate` resta il riferimento precedente. Non è un tag/release.

> **Ultimo intervento temporale:** [causa, confronto normale e limiti](tools/TIMER_CLOCK_CAUSE_2026-12-25.md). Preset v1-candidate abilita soltanto la correzione orologi selezionata; sonde di attribuzione restanoOFF. Il target100µs non è una garanzia raggiunta.

> **Manutenzione corrente del timer:** [risultati e limiti](tools/TIMER_100US_FOLLOWUP_2026-12-25.md), [contratti epoch/hint](docs/architecture/NONBLOCKING_EPOCHS_AND_MANAGER_QUIET.md). Per spostamentiIRAM verificare codice+letterali+allineamenti con `tools/check_r2_iram.py`; i soli simboli non bastano.

> **Qualifica corrente USB/rete: 20/20 PASS.** [Contratti VM/bus e Registry](docs/architecture/VM_BUS_RETRY_AND_QUIET_REGISTRY.md); profilo `v1-candidate` allineato al binario qualificato. Il rapporto finale distingue nuove prove e riuso delle evidenze storiche. Nessun nuovo obiettivo automatico.

> **Banco singola scheda, USB e rete:** [checklist definitiva di 20 righe](tools/SINGLE_BOARD_USB_NETWORK_CHECKLIST.md). Per questa campagna usare quel perimetro fisso; il timer è l’ultimo punto. Le coperture generali e gli stati storici sotto non aggiungono obiettivi automaticamente.

> Profilo e ripresa correnti: [campagna 25 dicembre](tools/RESUME_2026-12-25.md). Ricostruire il candidato con la preset esplicita `v1-candidate`; le preset baseline restano confronti storici.

> **Stile obbligatorio:** [CODING_STYLE.md](CODING_STYLE.md). Per C/header/frammenti usare clang-format con graffe Allman e4spazi; per i tool Python usare Black/PEP8. Eseguire `python3 tools/format_firmware.py --check` con le versioni fissate in `tools/requirements-format.txt`. Conservare API, protocolli, simboli diagnostici e copie storiche. Una modifica di stile non autorizza cambi architetturali.

# Modificare ed estendere il firmware

Questa guida vale per sviluppatori e agenti. L'obiettivo è estendere il firmware
preservando architettura, comportamento e verifiche accumulati. Le regole per
gli agenti sono anche in [AGENTS.md](AGENTS.md).

## Da dove partire

| Documento | Uso |
|---|---|
| [Ripresa corrente](tools/RESUME_2026-12-25.md) | Stato reale, immagini, decisioni approvate e passi ancora da confermare |
| [Architettura corrente](docs/architecture/README.md) | Strati, contesti, invarianti e mappa del codice |
| [Registro di implementazione](docs/architecture/IMPLEMENTATION_NOTES.md) | Precisazioni, differenze e decisioni ancora da approvare |
| [Stato dei 106 ticket](docs/backlog/STATUS.md) | Esiti per ticket; ogni riga originale rimane tracciata |
| [Indice del manuale](docs/architecture/REFERENCE_INDEX.md) | Copia portabile dei capitoli 0–12 e backlog originale |
| [Verifica finale](tools/FINAL_VERIFICATION.md) | Ultima campagna completa, limiti e artefatti |
| [Piano fisico](tools/COLLAUDO_FUNZIONI.md) | Collaudi mancanti e modulo di raccolta degli esiti |
| [Collaudo OTA sulla scheda](tools/OTA_BOARD_GUIDE.md) | Sequenza positiva/rollback, memoria, recupero USB e prove da conservare |
| [Cronologia](IMPLEMENTATION_STATUS.md) | Motivazioni e prove delle singole tappe, non lista attuale di NEXT |

La baseline software è il commit `2b0065767f33ed7ba0e3af33976c1c7b99b44a56`.
Le prove del 16 dicembre 2026 precedono quel commit e riguardano il sorgente
registrato nei manifest; non sono esecuzioni di CI di quel commit. Restano
49 righe fisiche (HAL-08/1, FW-01/1 e FW-02/1 superate successivamente) e 1 requisito PRG-01 contraddittorio. Le 2 righe CI di FND-03 sono provate: la positiva comprende run verde e download/hash reali del binario; vedere il [rapporto aggiornato](tools/CI_DOWNLOADABLE_ARTIFACTS_2026-12-18.md).
La prova negativa FND-03/1 è verificata; vedere il [report CI](tools/CI_VERIFICATION_2026-12-16.md). Tutti i flag di
completamento integrale dei ticket rimangono falsi.

## Prima di scrivere codice: classificare l'impatto

Leggi il ticket, le pagine «Da leggere prima», gli header del modulo, i chiamanti,
i test e i percorsi di errore/annullamento. Scrivi quale comportamento cambia,
quali contratti restano validi e quali regressioni potrebbero comparire.

Una correzione locale può procedere nel perimetro autorizzato soltanto se
preserva contratti ed elementi architetturali. Se tocca o può toccare l’architettura,
**fermati e segnala l'impatto prima di implementare**. Vale anche per una piccola
modifica che cambia ordine di avvio, un limite, un campo persistente, un timeout,
un nuovo task o la durata di possesso di un buffer. In caso di dubbio, fermati.

Presenta questo piano e attendi conferma esplicita dell'utente:

1. Requisito e comportamento attuale, con ticket/pagine/decisioni D# coinvolti.
2. Modifica proposta, ragione e alternative che conservano l'architettura.
3. Moduli/file, dipendenze, contesti, proprietà delle risorse e stati interessati.
4. Compatibilità con Flow, pacchetti, driver, persistenza e firmware già installati;
   migrazione e recupero dopo interruzioni, quando pertinenti.
5. Rischi, impatto su memoria/tempi/sicurezza, verifiche e piano di ripristino.

L'approvazione deve riferirsi al piano; un precedente invito a procedere non la
sostituisce. Registra data, decisione e perimetro nel registro, poi implementa
soltanto quel perimetro. Una nuova differenza richiede una nuova conferma.
Questo arresto riguarda anche interventi per rimuovere difformità già documentate.

## Procedura per una modifica compatibile

1. Controlla branch e modifiche locali; conserva il lavoro già presente. Collega
   il lavoro a un ticket esistente o creane uno con obiettivo e accettazione.
2. Segui il percorso esistente dall'ingresso al completamento. Identifica chi
   possiede stato/buffer, in quale contesto e fino a quale evento terminale.
3. Aggiungi o adegua prove significative per il nuovo comportamento e gli errori;
   per una regressione, conserva un caso che fallisce sulla versione precedente.
4. Implementa la modifica minima. Non duplicare dispatcher, scheduler, safety,
   bus, caricatore, verifica programmi o macchine a stati.
5. Esegui le verifiche proporzionate sotto; se falliscono, risolvi la causa.
   Non diminuire capacità né allargare scadenze per ottenere un esito verde.
6. Aggiorna lo stato del ticket con prove e limiti. Se un file coperto da hash
   cambia, la vecchia attestazione resta storica: non aggiornarne l'hash senza
   nuova revisione e prove. Conserva sempre le righe originali di accettazione.
7. Consegna diff, motivo, verifiche eseguite, rischi residui e documenti aggiornati.
   Una build verde non certifica un circuito, un collegamento RF o un avvio reale.

## Dove mettere una nuova funzione

| Tipo di lavoro | Percorso esistente da estendere |
|---|---|
| Comportamento di un programma/driver | ISA e servizi esistenti, `test/programs/*.sbs`, assembler; nuovo servizio/ISA richiede piano approvato |
| Messaggio o errore condiviso | `definitions/`, generatori, codec e client; non editare i generati |
| Comando Flow | Registrazione in `flow_channel`; per lavoro Runtime usa la coda esistente e risposta correlata |
| Accesso a una periferica | `io_access`, arbitraggio e HAL; backend sia SIM sia ESP, errori e durata buffer espliciti |
| Nuovo hardware supportato | HAL portabile e backend `platform/`; dati della scheda in `bsp/`; piano prima di nuovi contratti |
| Impostazione persistente | Contratto in `definitions/system.yaml`, validazione e cache `settings`; compatibilità/migrazione valutate |
| Test/diagnostica | `test/<area>/`, `test.cmake`, banco separato; nessun percorso diagnostico insicuro nella produzione |

Le API pubbliche stanno in `include/`, i dettagli in `.c` o `*_private.h`.
Usa `ErrorCode`, unità esplicite e costanti derivate dalle decisioni D#.
`cmake/sbb_module.cmake` raccoglie i `.c` direttamente nella cartella del modulo;
le sottocartelle non sono raccolte ricorsivamente. Sul target riconfigura CMake
quando aggiungi sorgenti. Registra i test aggiuntivi nel relativo `test.cmake`.
Il preset `twin` costruisce di default il solo eseguibile gemello: per tutti i
test usa `cmake --build build/twin`.

## Regole da controllare durante la revisione

- Nessun SDK sopra HAL; nessun accesso diretto al BSP da Application/Middleware.
  `tools/check_includes.py` controlla prefissi SDK, non dimostra l'intero grafo.
- Non introdurre cicli tra moduli Application/Middleware né include di header
  privati di altri moduli; usa API, hook registrati ed eventi già previsti.
- Safety mantiene l'I2C interno; i protothread non bloccano. Comandi Runtime
  ammessi solo attraverso il percorso e il confine del turno esistenti.
- Nessuna attesa o HAL lenta sotto lock; nessuna chiamata applicativa da ISR
  o callback SDK. I task privati Platform non diventano contesti applicativi.
- Dopo timeout/disconnessione non riusare buffer o token ancora posseduti dal
  backend. Scarta risposte di sessioni/epoch precedenti; gestisci code piene,
  scritture parziali, annullamento, teardown e riavvio.
- Controlla tipi, interi, lunghezze e overflow prima di narrowing o allocazione.
  Preserva limiti, ID esistenti, stato di sicurezza e percorsi di ripristino.
- Preserva il percorso senza debug, la calibrazione ADC applicata una sola volta,
  l'isolamento prima di swap/update/reset e la conferma esplicita del boot OTA.
- Radio spenta all'avvio, priorità USB, autenticazione prima di dispatch/dedup/
  keepalive. Nessuna chiave in chiaro di ripiego o programmazione eFuse automatica.

### Esperimenti temporali e riepiloghi di ammissione

Leggere [contratti e stato](docs/architecture/EXPERIMENTAL_ADMISSION_AND_BURST.md)
prima di modificareScheduler/RowManager/health. I flag sono defaultOFF e le
cache di banco possono conservarliON. Non promuovere con dati concorrenti
falliti o solo testsoftware. Il publisherrow_unlock è parte del contratto
sperimentale: nuovi percorsi sotto rm.lock devono aggiornare lo stesso risultato
prima del rilascio,compresoComm; nessuna lettura diretta non sincronizzata dei
campi o cache periodica. Non trasferire al candidato non caricato le misure
MCU di un’immagine precedente. Il budget dello stack riguarda anche la catena
di chiamate: verificare i frame singoli non basta.

## Ambiente riproducibile e comandi di base

Da radice, con Python 3.11+, CMake compatibile con preset v3 e Ninja:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install pyyaml nanopb==0.4.9 grpcio-tools nunavut==2.3.1
python3 tools/check_includes.py
cmake --preset sim -DPython3_EXECUTABLE="$PWD/.venv/bin/python"
cmake --build --preset sim
ctest --preset sim --no-tests=error
cmake --preset twin -DPython3_EXECUTABLE="$PWD/.venv/bin/python"
cmake --build build/twin
ctest --test-dir build/twin -R '_threads$' --no-tests=error --output-on-failure
```

La prima configurazione scarica Unity 2.6.0; i generatori possono richiedere
dipendenze Python. SIM deterministico e thread nativi verificano aspetti diversi:
il carico dell'host non è una misura dei tempi MCU. Esegui le prove native e le
build SDK in sequenza per non confondere sovraccarico host e regressione.
Il fattore temporale di alcuni scenari nativi non autorizza cambi alle scadenze
del firmware. Non ignorare un fallimento attribuendolo al carico senza evidenze.

ASan/UBSan: segui [SANITIZERS.md](tools/SANITIZERS.md), con build separate e
controllo del runtime prima di lunghe prove. Su questo Mac è verificato CLT21
con SDK macOS 26.5; i percorsi sono locali, non requisiti per tutte le macchine.
Non disabilitare sanitizzatori per aggirare un runtime difettoso.

DEC-CPU-240-20261216 e DEC-USB-LINK-20261216 sono approvate separatamente: CPU240MHz e conferma delle osservazioni USB assenti per30ms nel worker esistente. CMake richiede il clock SDK risolto a240MHz e rifiuta una cache160MHz. Su un checkout già compilato usa directory nuove e conserva i sdkconfig personali, per esempio `cmake --preset board -B build/board-cpu240 -DSDKCONFIG="$PWD/build/board-cpu240/sdkconfig"`, poi `cmake --build build/board-cpu240`: il preset di build continua altrimenti a puntare alla vecchia directory. Confronta le configurazioni risolte; non correggere silenziosamente quelle dell’utente. Il filtro USB non modifica il timeout Flow3s né introduce Hello automatici; con coda piena conserva lo scarto non bloccante preesistente. [Prove e limiti](tools/USB_LINK_2026-12-16.md). Ulteriori finestre, priorità, stack, buffer o budget richiedono un nuovo piano approvato.

ESP-IDF: versione verificata e CI 5.5.4 (backend ammette 5.5.x). Attiva l'SDK,
installa nel suo Python le stesse dipendenze, poi:

```sh
cmake --preset board
cmake --build --preset board
python tools/check_alert_iram.py build/board/backbone.elf
python tools/check_sampler_iram.py build/board/backbone.elf
cmake --preset bench
cmake --build --preset bench
cmake --preset demo
cmake --build --preset demo
cmake --preset usb_echo
cmake --build --preset usb_echo
```

Non servono flash o eFuse per queste verifiche. Console UART, USB riservata a
Flow; `usb_echo` è un firmware diagnostico separato. Per controllo immagine e
copia simulata usa [FIRMWARE_IMAGE_AUDIT.md](tools/FIRMWARE_IMAGE_AUDIT.md).
Le immagini precedenti hanno hash registrati: non attribuire quegli hash a una
nuova build, perché anche commit/tag possono cambiare i descrittori SDK.

## Verifiche proporzionate al cambiamento

| Modifica | Verifiche richieste prima della consegna |
|---|---|
| Solo documentazione | Link locali, riferimenti, conteggi e corrispondenza con sorgenti/evidenze; nessuna nuova attestazione runtime |
| Logica locale | Test del modulo e chiamanti, errori e regressione; integrazione del percorso e sanitizzatori se memoria/durate/tipi coinvolti |
| Stato condiviso/async/teardown | Quanto sopra, più gruppi nativi interessati, code piene, timeout, reset e sessioni vecchie |
| Contratti comuni, generatori, bus, Safety, VM, scheduler, avvio | Piano approvato se c'è impatto architetturale; suite SIM completa, sanitizzata e nativa normale/sanitizzata, build dei profili coinvolti |
| Platform/SDK/HAL | Backend SIM e sorgente target con confine SDK modellato, build ESP interessate; IRAM/immagine quando pertinenti; criteri fisici esplicitamente aperti |
| Release/integrazione complessiva | Suite complete, quattro profili, controlli immagine/IRAM, CI del commit pubblicato e piano fisico prima di dichiarare accettazione completa |

Conserva i comandi effettivi, versione toolchain, commit/stato sorgenti, numero
di test ed esiti, log e hash di immagini/report. Un test selezionato con regex
deve trovare casi (`--no-tests=error`). Una compilazione fallita non permette
di attribuire al nuovo codice l'esito di un vecchio eseguibile.

## Pubblicazione nel repository community

La cartella corrente vive sotto `firmware/` nel repository community. Leggere
[PUBLISHING.md](PUBLISHING.md): i workflow attivi sono nella `.github/workflows/`
della radice del repository, non nella sottocartella firmware.

## Aggiornare ticket, architettura e continuità

Lo stato leggibile è in `docs/backlog/STATUS.md`; le prove puntuali e gli hash
sono in `tools/acceptance_audit.json`. Le specifiche originali restano nello
snapshot del manuale: non riscriverle per far coincidere un risultato.
Per un nuovo requisito registra obiettivo, dipendenze, pagine/D#, file e contesti,
compatibilità, criteri osservabili e prove da eseguire; separa software, SDK,
CI e banco. Non modificare la numerazione dei 106 ticket originari.

Per ogni modifica aggiorna i documenti correnti pertinenti. Se cambia architettura
con piano approvato, aggiorna anche le pagine normative interessate e il registro
con riferimento alla conferma; conserva la baseline originale con i suoi hash.
Una semplice nota «implementato» non sostituisce la decisione dell'utente.

Prima di interrompere il lavoro lascia: commit/branch e diff pendente, ticket
toccati, comportamento ottenuto, verifiche realmente terminate e log, decisioni
confermate o ancora attese, rischi e prossimo passo concreto. Non lasciare job
in corso senza indicarne stato e comando di osservazione.

## Variante opzionale U77/CH446

Preservare [OPTIONAL_MATRIX.md](docs/architecture/OPTIONAL_MATRIX.md): soltanto
NACK esplicito della sonda 0x21 significa variante assente. Non mascherare errori
del bus o guasti successivi, né disabilitare 0x20/0x22/0x40. Le capacità Info
sono per scheda/sessione e non sostituiscono Safety/proprietà/modalità. Eseguire
i casi presenti, assenti, UNKNOWN, guasti e richieste miste prima di cambiare
questi percorsi. I risultati storici non certificano la nuova revisione.

## Fixture di compatibilità e versioni da tag

La versione deriva dai tag Git effettivi della repository che contiene il
firmware, anche nel monorepo community. Non presumere major 0 nei peer
simulati: una fixture compatibile deve usare il major locale pubblicato e
una incompatibile deve essere esplicitamente diversa. Preservare le asserzioni
su incompatibilità, ISA e prova completa della topologia. Non forzare la
versione né indebolire i controlli di produzione per ottenere una CI verde.
Verificare il caso senza tag e un tag con major diverso in checkout isolati;
non cambiare i tag dell'ambiente dell'utente per la prova.

## Buffer RMT per riga

Preservare [DEC-MEM-RMT-20261216](docs/architecture/PROPOSED_RMT_MEMORY.md): una sola direzione per job fino a cleanup e consegna del completamento; la union TX/RX resta privata e indipendente fra le16 righe. Eseguire `pulse_hal` normale e sanitizzato per cambiamenti di durata/proprietà, oltre alla matrice sopra. Il pool RX condiviso non è approvato. Il recupero statico e la creazione Runtime non certificano la continuità fisica: resta il [watchdog System](tools/RMT_MEMORY_2026-12-16.md).

## Finalizzazione OTA asincrona

Preservare [DEC-OTA-FINALIZE-20261216 e la guida](tools/OTA_FINALIZATION.md): dopo l’ammissione il lavoro SDK non è cancellabile; epoch nuova non libera record/slot o barriera. Nessun secondo job prima del risultato consumato o reset. Mantenere worker unico, budget5KiB e validazione SDK completa. Eseguire regressioni di token, errori, timeout, disconnessione e percorso CAN; la prova fisica di nuova versione e rollback resta indispensabile.

## Rilettura firmware da flash mappata

Preservare [DEC-FW-READBACK-MMAP-20261217](docs/architecture/PROPOSED_FW_READBACK_MMAP.md): richiedere una vista fresca nel giro di verifica, validarne puntatore e dimensioni, usare scratch256B e al massimo4096B per giro. La vista non va trattenuta nel writer o nel master. Hash del trasporto e dello storage restano distinti; mappare non significa usare il buffer ricevuto. Verificare corruzione/remap/errori, MMU e budget interno5KiB insieme al worker, poi OTA e rollback reali.

## Qualificare tutte le funzioni sulla scheda

Usare [guida operativa](tools/COLLAUDO_FUNZIONI.md), [copertura106ticket/256criteri](tools/COLLAUDO_COPERTURA.md) e [verbale](tools/collaudo_funzioni_plan.json). I criteri originali e gli esiti storici restano immutati; nuovi risultati vanno registrati per tentativo con immagine, variante, assetto e misure. La priorità corrente è qualificare funzioni reali e CPU/RAM sulla scheda, distinguendo gli assetti disponibili. Una suite host verde o una build riuscita non sostituiscono questo lavoro.


## Acquisizione e Safety a10Hz

Preservare [DEC-POWER-10HZ-20261219](docs/architecture/PROPOSED_POWER_10HZ.md), approvata: coppie V/I ogni100ms, età massima dello snapshot150ms, coppia completata entro3ms, attesa iniziale conversione1ms. Valutare soglie solo su nuovi campioni; il secondo campione alto consecutivo provoca lo scatto, un gap oltre150ms o un campione normale interrompe la sequenza. Non dichiarare una reazione software10ms né rilevazione di impulsi tra campioni. Manutenzione Safety10ms/attesa20ms, heartbeat50ms e taglio ISR/Alert invariati. Tenere separati i contatori di risvegli del contesto e il numero di valutazioni su campioni nuovi. Ripetere i test di soglie, campioni ripetuti/scaduti, errori, gate, recupero, vitalità e arresto per modifiche a questo percorso. Conservare i vecchi criteri nel backlog come storici, senza accreditarli alla nuova politica.


La [eccezione refresh VPORT](docs/architecture/PROPOSED_POWER_10HZ_REFRESH.md) è approvata separatamente: una richiesta coalescente avvisa Safety, senza bus nel chiamante né riuso di trasferimenti pendenti. `power_last_reading_after` verifica l'inizio della coppia, non soltanto il completamento: una tensione acquisita prima del cambio non è valida. Preservare5+5+10ms e95–105% di ROW-04; non trasformare la scadenza in attesa del prossimo polling100ms. Su errore il retry ordinario resta100ms. Budget statico aggiuntivo massimo32B; nessun nuovo layout di `PowerReading` o formato persistente/Flow.


## Prove di miglioramento CPU: prima la scheda

Il19 dicembre2026 l'utente dispone esplicitamente di fare modifica approvata, build/caricamento e confronto fisico prima, senza altre campagne simulate per stabilire se l'idea migliora. Solo dopo un beneficio misurato si completano regressioni e integrazione definitiva secondo la matrice. Applicare questa precedenza ai confronti prestazionali; non attestare una qualifica completa da un esperimento. Restano approvazioni architetturali, identità/backup, proprietà dei job, limiti/protezioni e ripristino. Riferimento: [procedura10Hz](tools/POWER_10HZ_VALIDATION.md).


### Scansione discovery nel candidato CPU del19 dicembre

La [decisione approvata](docs/architecture/PROPOSED_CORE0_DISCOVERY_SCAN_2026-12-19.md) usa maschere locali per evitare lock ripetuti su slot vuoti. Preservare proprietàCAN della membership, acquisizione protetta, rivalidazione dello slot e rinnovo fra fasi. Non sostituire `used` con `ready`/PRESENT: uno slotLOST o detached può richiedere manutenzione. Non conservare indirizzi o identità estratti dalla maschera come prova di lifetime. Capacità31peer, ordine e budgetRPC, timeout e confermeUID/full-version restano invariati. La prova su una scheda sola non qualifica il costo o tutte le transizioni con31peer: mantenere il limite esplicito nelle consegne e rieseguire la rete quando disponibile.


### Durata delle iterazioni CPU

Su richiesta esplicita del19 dicembre2026, i tentativi di ottimizzazione si confrontano sulla scheda in **60 secondi per versione**. Tenere uguali banco, immagine di riferimento, flag diagnostici, clock e carico; separare avvio/riscaldamento dal minuto misurato e controllare reset, errori, perdita dati e copertura delle finestre. Le campagne lunghe e le suite complete servono al consolidamento dopo un beneficio misurato, non a rallentare ogni iterazione. Uno screening breve non qualifica soak, picchi peggiori, carichi utente o rete multi-scheda. Le vecchie misure600s restano storiche; non ridurre timeout/protezioni del firmware per accorciare una prova. Per il recuperoUSB già aperto, conservare quando possibile la stessa connessione durante misura/OTA, rinviando le lettureSDK invasive al controllo finale.


Per snellire ulteriormente la sessione CPU, riusare il riferimento a parità di scheda/configurazione/flag/carico; eseguire un solo caricamento del candidato e60s di misura. Mantenere la diagnosticaON soltanto nella sessione di banco e toglierla alla fine, senza doppio flash o readback completo per ogni tentativo. Nuovo riferimento e controlli più ampi quando cambia il banco o emergono anomalie; backup, reread e suite complete al checkpoint/consolidamento. I controlli di integrità/rollback dell’OTA non vengono saltati. Nessun consenso implicito a nuove modifiche architetturali.

## Manutenzione RX e confronto diagnostico

Preservare la maschera privata di `receive.c`: rispecchia `sources[].node!=0`, anche mentre bound è falso per l’invalidazioneBus. Aggiornarla solo nello stesso lock dell’assegnazione node; un callback può ribindare il sorgente prima del commitbound, quindi non ricostruire il bit al termine della bind precedente. Nessun nodo/prova/expired è possibile con mascherazero; revocheepoch/mapping e drop pendenti precedono comunque il ritorno veloce. Con nodi configurati resta la manutenzione completa. Per modifiche a questo percorso eseguire il caso `test_reentrant_unbind_preserves_winning_source_and_lease_maintenance`, bridge/clock normali e sanitizzati e can_threads, oltre alle prove pertinenti.

`SBB_DIAG_RX_COMPARE` è una sonda da banco OFF di default e richiedeCPU_PROFILE. Duplica solo il giroRX con helpernoninline, aggiunge24B e conta giriRuntime; source13 WARNING/INFO seleziona il percorso solo quando tale flag è compilato. Salvare/ripristinare esattamente tutti32livellilog e attendere F082 fresco prima della misura. Non esporre questo meccanismo come configurazione di prodotto: senzaflag non c’è selettore né contatoreRuntime. [Piano e limiti](docs/architecture/AUTO_CORE0_RX_COMPARE_2026-12-19.md) · [Prove fisiche](tools/CORE0_RX_BOARD_2026-12-19.md). Hash e misure dei precedenti binari restano legati a quei binari: cambi di compilazione/layout richiedono misure nuove.

## BufferTunnel vuoti

La guardiaFREE prima della copia diSlot è mantenuta dopo approvazioneutente e prova fisicaOFF. Controllo e copia devono rimanere sotto lo stesso mutex: perFREE rilasciare econtinue del solo slot, preservando la manutenzioneowner/epoch/controllo precedente e tutti gli slotoccupati. Nessun puntatore aSlot oltre il lock, nessuna eliminazione di buffer/capacità. Rieseguire can_tunnel/flow_channel normali eASanUBSan piùcan_threads/flow_threads, preservando timeout/ownership/backpressure/ACK e casi sessionevecchia; qualifica lunga e retefisica rimangono distinte. [ProvaOFF](tools/CORE0_TUNNEL_OFF_BOARD_2026-12-19.md) · [Aree successive](tools/CORE0_NEXT_AREAS_2026-12-19.md). I5312B sono copie evitate per giro a vuoto, non RAM liberata o percentualeCPU garantita.


### GuardieCPU da preservare nel giro Comm/CAN del19dicembre2026

FirmwareProofneedsround è un suggerimento privato di manutenzione (WAIT/HASH), mai un’accettazione della prova: laquery deve restare fresca rispetto allo stato di boot. Preservare il caso READY→bootcambiato che rifiuta ancora laquery. Per lequoteCAN, peers_mask rispecchia node!=0 nello stesso lock: expiry della solaquota con identityviva mantiene record/bit, riserva euncertainty. Non trasformare ilramovuoto in esclusione dipeerLOST otimeout. Audit delpadding sulMCU e caso cleanup→nuovalifetime→expiry sono obbligatori quando cambiano questi percorsi.

Il consumo di Runtime va confrontato insieme ai giri/s e alcarico dichiarato: alleggerire un giro può aumentare i giri/s e l’occupazione totale. Il tentativo di raggruppare lock remoti e quello driveridle sono stati scartati dopo misura fisica; non considerarli prerequisiti mantenuti. [Ordine, risultati e ripresa](tools/CPU_PASS_ORDER_2026-12-19.md). Nessun valoreON va attribuito alla versioneOFF senza nuova misura; il segnale ordinarioOFF è aggregato, non percore.

La sonda delle fasiRuntime aggiunge il quinto flag temporaneo `SBB_DIAG_RUNTIME_PROFILE`, defaultOFF e subordinato aCPU_PROFILE/RX_COMPARE. Quando si chiude il banco disattivare esplicitamente **CPU_PROFILE, CAN_PROFILE, RX_COMPARE, COMM_PROFILE, RUNTIME_PROFILE e RUNTIME_IDLE_WAIT_COMPARE**: le cacheSDK conservano le scelte precedenti. Verificare assenza di dati/helper temporanei e non attribuire le percentuali del binario strumentato alla versione ordinaria. Il decoderRuntime verifica anche ordine dei record, richiesta di attesa e risvegli; i tempi di fase includonoIRQ/preemption e la coda rappresenta attesa del task. [Risultati e limiti](tools/CORE1_PHASE_BOARD_2026-12-19.md).

### Lezioni del giro Core1 del19 dicembre2026

I tentativi FlowEpoch e RegistryIdle sono stati scartati; non reintrodurli come ottimizzazioni qualificate. F08D/F08E sono ID storici riservati, non funzionalità produttive attive. [Risultati](tools/CORE1_REGISTRY_IDLE_REJECTED_2026-12-19.md): il minor costo per giro ha aumentato i giri/s, riducendo il beneficio totale. Confrontare CPU percore e giri/s nello stesso binario/boot; i tempi lordi delle fasi non equivalgono a consumo CPU esclusivo. Prima di cambiare attese/risvegli occorre un piano che preservi deadline, completamenti e servizi. La delega automatica riguarda questa sessione, non autorizza modifiche architetturali future senza conferma del piano da parte dell’utente.

### Attesa Runtime a riposo

Preservare [RUNTIME_IDLE_WAIT](docs/architecture/RUNTIME_IDLE_WAIT.md), revisione R2 approvata e [misurata sulla scheda](tools/CORE1_IDLE_HINT_BOARD_2026-12-20.md). Ogni nuovo ingresso asincrono pubblica prima il lavoro e poi avvisa Runtime. Una nuova scadenza deve impedire il suggerimento di inattività o invalidarlo. Il flag appartiene a Runtime e non autorizza comandi, risultati o rilascio di risorse. Conservare i casi di mailbox prima della riserva, richieste remote con inventario vuoto, coda di risveglio piena e tutti i 16 posti comandi su Hello. I moduli continuano a girare e i limiti attivi restano invariati. Attese oltre 2 ms richiedono un nuovo piano.

Per i contatori usare `tools/runtime_idle_hint_decode.py`: legge raw di 16 byte o archivi JSON esadecimali con verifica dell’hash. Conservare la modalità rigorosa per il banco vuoto. Nei controller persistenti usare nomi modulo unici o processi nuovi: cambiare sys.path non ricarica moduli già importati. Conservare manifest e fallimenti originali, producendo una rianalisi separata; un errore del decoder non giustifica un nuovo flash.


### Checkpoint CPU20dicembre

Leggere [consolidamento](tools/CPU_CONSOLIDATION_2026-12-20.md): la candidata usa esplicitamente `-DSBB_FIRMWARE_OPTIMIZATION=performance`, SDKDebugOg e tutte le sei sondeOFF. Il default resta sdk-default in attesa dei gate fisici; ricompilare senza l’opzione non riproduce la candidata. Preservare lock/ordine delle guardie remote e inizializzazione degli snapshot locali; non introdurre maschere/batching dei lock o saltare round. Ulteriori esperimenti sospesi per decisione dell’utente; priorità collaudi e Flow.
