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
