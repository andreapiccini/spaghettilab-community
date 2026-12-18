# Prova programmi via USB — 18 dicembre 2026

**Esito parziale: caricamento/avvio/arresto/eliminazione osservati sulla scheda; prova della sequenza temporizzata via Flow non superata. Nessun ticket dichiarato integralmente qualificato.** CPU e altre prove restano aperte.

## Banco e programma

Firmware completo baseline SHA256 `343f6ff347fc20cc31d76bdb07a21c279a6ba028945c77017451c93ef8d3673c`, Flow0.0.0, ESP32-S3 a240MHz, solaUSB, senzaU77/matrice e senza carichi. Prima delle prove: backup integrale4MiB verificato, slot1/seq8/SDKVALID, nessun programma e righe libere. Immagine firmware non modificata durante questa campagna.

Fixture originale `test/programs/loop_and_counter.sbs`, pacchetto SHA256 `cc22329e054bcc4eb173dcca05b27a4f46ce9bc7d14b8133f8a0e43da4413bd9`: contatore interno0x0100 ogni100ms con deadline assolute, più contesto VM infinito limitato dai turni. Nessun pin, bus fisico o altra risorsa elettrica dichiarata. Assembler e definizioni confrontati con quelli della baseline. Questo è carico intenzionale: CPU99% durante il programma non è una nuova misura del consumo idle.

## Tentativi conservati

Il primo caricamento ha richiesto0,845s, Start5,722s. Osservati43valori; il test attendeva almeno99pubblicazioni consecutive. Lo script si è fermato su quel controllo. La pulizia iniziale dello script ha poi trovato `KeyError('stop')`: il client Python non esponeva Stop/Delete, sebbene fossero già presenti nel protocollo e nel firmware. Lo script di banco era quindi incompleto; non attribuire questa eccezione alla MCU. Recupero con i messaggi esistenti: Stop confermato, Delete confermato, programma vuoto/righe libere e archivio515 invariato.

Il secondo tentativo usa il client corretto e mantiene gli stessi criteri. [Aggregati](evidence/2026-12-18-program-usb/attempt2-summary.json):

| Controllo | Osservato |
| --- | --- |
| Caricamento |0,892s, programma pronto |
| Start |5,755s, due contesti0/1 in esecuzione |
| Finestra di ricezione dopo subscribe |10,257s |
| Valori Flow ricevuti |43, criterio minimo99 non superato, contatore con salti |
| Tempi relativi alla prima pubblicazione osservata |errore da-1545 a+231µs rispetto a100000µs per incremento; criterio relativo±1000µs non superato |
| Stop |confermato, stato5 e nessun contesto in esecuzione |
| Delete |confermato, stato0, modalitàIdle1 e righe libere |
| Registro guasti |generazione515/hash invariati, nessun nuovo guasto registrato |

Le osservazioni arrivano da Flow: i valori mancanti possono dipendere dalla consegna/coalescenza, dal carico o da un problema da individuare. Non dimostrano da soli che la VM abbia saltato pubblicazioni. Il riferimento temporale è la prima pubblicazione ricevuta, non l'istante reale del primo avvio: manca ancora il confronto completo PC/scheda di VM-07/2. Non trasformare questo test parziale in accettazione dell'interprete, scheduler, bus o latenza end-to-end.

## Correzione del client e verifiche

`tools/flow_cli.py` ora serializza Stop/Delete già definiti, espone `stop` e `delete --confirm`, mantiene destinatario `--board`, gestione errori e attesa del risultato asincrono12s già usata da Start. Delete senza conferma viene rifiutato prima di aprire la porta. Nessuna modifica di schema, firmwareC, ISA, SDK, task, risorse o protezioni; Delete non è FactoryReset.

Aggiunti quattro test: i casi Stop/Delete falliscono sul vecchio client; sono verificati codecC reale, destinatario, conferma eCLI. Suite Flow client:104test superati. Codec e protobuf riutilizzati soltanto dopo confronto dei sorgenti invariati; non è una nuova build MCU o una nuova attestazione CI. Stop/Delete del client corretto sono stati esercitati fisicamente nel secondo tentativo.

## Ripresa

Scheda riconsegnata con firmware343 invariato, programma eliminato, modalitàIdle1, righe libere. ExitSafe è stato confermato per questa prova: lo stato inizialeSafe4 non viene riprodotto provocando un guasto. Backup e log grezzi privati conservati; non sovrascrivere i due tentativi.

Prossimo controllo indipendente: acquisire il contatore con il recorder interno e confrontarlo con lo stream Flow per distinguere esecuzione e consegna, senza introdurre nuove API o cambiare soglie. T05/T06/T08 sono ancora parziali; le restanti funzioni e prove fisiche del [piano](COLLAUDO_FUNZIONI.md) restano da qualificare. L'ottimizzazione CPU dei descrittori remoti attende il piano architetturale confermato; questo test non lo approva.

## Terzo tentativo: confronto con recorder interno

Stessa immagine343 e stesso pacchetto, senza modifiche firmware. Avviato il recorder esistente sul topic256 per10secondi e scaricati100record da12byte; contatore66..165 consecutivo, nessun valore intermedio mancante. Solo36di questi100valori compaiono nello stream Flow osservato; per i36in comune, valore e timestamp coincidono esattamente. Le ulteriori osservazioni Flow prima/dopo la finestra non sono confrontate come se avessero la stessa durata. [Traccia e aggregati](evidence/2026-12-18-program-usb/recorder-attempt3.json).

Questo distingue due aspetti: in questa finestra la VM ha pubblicato tutti i100incrementi, mentre Flow non li ha consegnati tutti al client osservatore. Il contratto VALUE del bus conserva l'ultimo valore cambiato, quindi può coalescere pubblicazioni se il lettore non le preleva in tempo; questi dati non localizzano ancora il punto preciso di ritardo/perdita. Non modificare la politica VALUE o le code per forzare un risultato.

Il recorder misura uno scostamento relativo alla prima pubblicazione da-544 a+2037µs rispetto a100ms per incremento: la precisione±1ms non è dimostrata e resta da confrontare con il riferimento PC completo. Non basta il conteggio corretto per dichiarare superata VM-07/2. Anche LOG-04 resta parziale: provati10s/un segnale, non la prova originale60s/più segnali/wrap/leak. Recorder e programma fermati; Delete confermato, statoEMPTY/Idle1, righe libere e archivio515 invariato.

Prossima diagnosi utile: distinguere la saturazione causata dal contesto VM infinito dai costi dei servizi di sistema, ripetendo il confronto con un solo contatore temporizzato. È una fixture diversa e va registrata separatamente; non sostituisce la prova originale con competizione. L'ottimizzazione CPU proposta continua ad attendere conferma esplicita.

## Isolamento del carico e riferimento alle scadenze reali

Tentativo4: variante diagnostica con il solo contatore temporizzato, capitolo infinito rimosso; **non sostituisce la fixture originale di VM-07**. Recorder100valori consecutivi,72presenti anche in Flow e28non osservati nello stream della stessa finestra. Scostamento relativo alla prima pubblicazione da-466 a+1123µs. Il carico concorrente influenza quindi la consegna, senza spiegare da solo tutte le omissioni. [Aggregati](evidence/2026-12-18-program-usb/recorder-attempt4.json). Cleanup completato.

Per ricostruire le scadenze, tentativo5 ha provato una lettura variabili senza pausa: il firmware ha correttamente rifiutato con PRG_STATE_NOT_ALLOWED0x0906; nessuna cattura temporale valida da quel tentativo. Tentativo6: dopo Pause, errore nel solo script che tentava di convertire in protobuf un risultato già dizionario; non è una regressione MCU. Entrambi conservati localmente, fixture arrestata/eliminata e righe libere verificate.

Tentativo7 usa il percorso previsto Pause→StoppedAt con fence→snapshot congelato su8pagine→Resume. Prima della registrazione è atteso1s per esaurire il recupero dei deadline trascorsi durante la pausa. Snapshot alPC36, confine dopo wait_until/prima del salto del contatore:local0=53,local1=8404395µs. Il programma aggiorna local1 a ogni incremento prima dell'attesa, quindi la fase32bit è `local1 - 100000 * local0`; la pubblicazione del valoreV è attesa a`fase + 100000*(V-1)`, con sottrazione modulare32bit. Non si aggiusta arbitrariamente la fase per far rientrare i campioni.

[Snapshot, campioni e calcolo](evidence/2026-12-18-program-usb/recorder-attempt7.json):100valori consecutivi;ritardo dalle scadenze da832 a2238µs, **93su100oltre1000µs**. Questo test del singolo contatore non soddisfa la precisione±1ms e sostiene la necessità di ottimizzare i percorsi reali; il confronto completo PC/scheda originale resta aperto. Nessuna modifica di tick, priorità, budget istruzioni, attese o protezioni applicata per migliorare il risultato. Snapshot/debug sono terminati prima della registrazione; non è un campionamento con debugger hardware collegato.

Pause, snapshot paginato e Resume sono osservati sulla scheda ma non qualificano tutte le funzioni DBG. Recorder/programma arrestati, pacchetto eliminato, modalitàIdle1/programma vuoto/righe libere e archivio515 invariato dopo ogni tentativo. Il firmware MCU rimane343.

La [fixture del singolo contatore](evidence/2026-12-18-program-usb/counter_only.sbs) è conservata con le prove: assemblarla con lo strumento del repository e verificare lo SHA del pacchetto contro il verbale prima dell'uso. Non attiva risorse fisiche. Per la fixture originale con competizione usare sempre `test/programs/loop_and_counter.sbs` integro. Questa aggiunta di prova non modifica la produzione o i criteri del backlog.

## Breakpoint e singolo passo sulla scheda

Con la stessa fixture del singolo contatore e firmware343, prova completata:Pause con fence/notifica, breakpoint semplice alPC5, ripresa fino al breakpoint(StoppedAt sequenza2), snapshot congelato, Step di una sola istruzioneLOAD_L0 e nuovoStoppedAt sequenza3 alPC7. Locali invariate e stack passato da[]a[53], coerente con quella singola istruzione. Rimosso breakpoint, ripreso il contatore e osservato nuovo progresso; poi Stop/Delete e verificaEMPTY/Idle1/righe libere/archivio515 invariato. [Prova puntuale](evidence/2026-12-18-program-usb/debug-attempt1.json).

È una prova positiva del percorso di base DBG sulla MCU; non copre ancora condizioni/conteggi/limiti dei breakpoint,Step sulle attese, watchpoint o la continuità di un secondo protothread mentre il primo è fermo. Nessun criterio originale intero chiuso per deduzione. Non è stato usato un debugger hardware né modificato il firmware per questa prova.
