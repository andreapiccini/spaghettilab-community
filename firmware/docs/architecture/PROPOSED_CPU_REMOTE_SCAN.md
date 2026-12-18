# DEC-CPU-REMOTE-SCAN-20261218 — evitare copie e lock sugli slot remoti vuoti

Stato: **proposta, non approvata; nessuna modifica funzionale applicata**.

## Problema e obiettivo

CTX-01/2 richiede CPU aggregata sotto5%; resta aperto. Il confronto fisico600s misura73,9037% sulla baseline343,71,0199% con Size del progetto,68,9701% con Size anche SDK. L'ultimo candidato non è qualificato per un messaggio watchdog all'avvio ed è stato rimosso dalla scheda. Baseline343 ripristinata e verificata. Non adottare i profili sperimentali per questo intervento.

Il campionamento delle funzioni sulla baseline individua costo distribuito fra I²C/Safety/CAN sul core0 e controlli periodici Runtime sul core1. Un intervento concreto e limitato riguarda DEV-04: `registry_remote_round()` e `incoming_round()` acquisiscono/rilasciano `registry.lock` e copiano un descrittore per ciascuno degli8slot, anche quando sono tutti vuoti. `device_registry_round()` è chiamata due volte per giro Runtime: i due array producono fino a32coppie di lock/unlock per giro senza alcun trasferimento remoto.

Questo è un primo intervento misurabile, **non una soluzione dichiarata del requisito CPU né un nuovo obiettivo sostitutivo**. Non promettere una percentuale di risparmio; I²C, Safety e CAN restano da ottimizzare sulla base di misure.

## Modifica proposta

In `middleware/device_registry/remote.c`, per ciascun array calcolare una maschera locale degli slot occupati sotto il lock già esistente. Rilasciare il lock prima della scansione e delle chiamate esterne. Eseguire il percorso attuale, con tutte le rivalidazioni, soltanto per gli indici presenti nella maschera. Lo snapshot non diventa autorità sull'identità o durata degli slot: dopo ogni rilascio del lock conservare i controlli di occupazione, epoch/generation/token, identità peer e deadline.

Non introdurre contatori o bitmap persistenti, allocazioni o strutture condivise nuove. Due maschere locali per8slot; nessuna nuova capacità o memoria statica prevista. Misurare comunque stack e dimensioni effettive del binario; non presumere costo zero perché il compilatore potrebbe usare lo stack.

Un ingresso CAN che occupa uno slot dopo lo snapshot può essere osservato al giro successivo anziché durante la scansione corrente. Conservare il percorso di wake esistente, il limite di attesa Runtime1000µs e il trattamento di coda piena. Documentare/provare questo caso; non rivendicare equivalenza concorrente senza verifica. Nessun aggiornamento dello stato di un trasferimento viene saltato sulla base della sola vecchia maschera.

## Perché richiede conferma

API, core e proprietari rimangono gli stessi, ma cambia il momento in cui una scansione osserva un ingresso concorrente e la durata del tratto sotto lock. Le regole AGENTS e l'istruzione dell'utente richiedono un piano confermato per possibili effetti su concorrenza, tempi e durata dei dati. Non basta il precedente consenso all'ottimizzazione del compilatore.

## Perimetro e invarianti

- DEV-04 e CTX-01/2; codice funzionale limitato a `middleware/device_registry/remote.c`, test relativi e documentazione/stato.
- Conservare8slot entranti e8uscenti, cache64risultati, semantica dei tombstone e prenotazione prima dell'esecuzione, copie e riuso protetti, correlazione delle risposte e replay.
- Nessun resolver/topology/CAN chiamato mantenendo un lock che prima era rilasciato; nessun nuovo ordine di acquisizione.
- Completamenti e operazioni dispositivi restano eseguiti da Runtime; callback CAN mantengono il proprio contratto.
- Nessun cambiamento a code, priorità, core, periodi, timeout/retry, Safety/freschezza, watchdog, clock240MHz, stack, buffer/capacità, ISA/Flow, dati persistenti, partizioni, boot/rollback o pin.
- Compilazione della baseline e protezioni originali; nessuna patch SDK e nessuna integrazione del candidato SDK0.7.
- Tutti i criteri fisici mancanti, inclusa la prova con peer CAN reale assente dal banco USB, restano aperti.

## Alternative

Mantenere le scansioni esistenti: nessun rischio nuovo ma costo invariato. Usare bitmap persistenti: più veloce in teoria ma aggiunge stato da mantenere su tutti i percorsi; escluso da questo piano. Un lock unico su interi giri: escluso perché allunga la sezione critica e può invertire l'ordine con chiamate esterne. Allungare l'attesa Runtime o fermare CAN senza peer: escluso perché modifica tempi/servizi e non risolve il costo nei percorsi attivi.

## Verifiche e scelta

1. Revisione di tutti i percorsi che occupano, liberano o riusano gli slot; verificare wake, reset, rientro e callback concorrenti prima del codice.
2. Test significativi su slot vuoti, parzialmente/pienamente occupati, ingresso dopo snapshot, liberazione/riuso con nuova generation, risposte tardive, cambio epoch/peer, timeout/retry, reset e saturazione della coda wake. Usare gli strumenti di simulazione esistenti; nessun test hook nel firmware di produzione.
3. Suite host normale/sanitizzata e native concorrente/sanitizzata secondo CONTRIBUTING; conservare ogni fallimento, senza allargare timeout o rimuovere controlli. Compilazioni ESP32 dei quattro profili e controlli IRAM/protezioni; confronto risorse con la baseline.
4. Sul banco disponibile, prima backup e fallback verificato, poi600s+60senzaFlow nello stesso assetto, programma fermo, righe libere, nessun debugger; registrare archivio, clock, CPU e sensori interni. Diagnostica per core separata. Provare anche comandi/attese/stop senza carichi prima di adottare il risultato; non inventare una prova peerCAN.
5. Nuovo default solo con risparmio riproducibile e nessuna regressione nei controlli pertinenti; CTX-01/2 rimane aperto se il5% non è dimostrato. Aggiornare rapporto e piano del prossimo intervento sulla base delle misure reali.

## Rischi e ripristino

Rischi: slot arrivati dopo snapshot non risvegliati, riuso scambiato per il precedente trasferimento, aumento della contesa durante la scansione sotto lock. Le rivalidazioni e le prove concorrenti sono obbligatorie. In caso di differenza inattesa fermare la variante, conservare evidenze e ripristinare il completo343 tramite il percorso già qualificato, con hash/SDKVALID/60s. Nessuna migrazione o cancellazione di dati richiesta.

Riferimenti: [regole di manutenzione](../../AGENTS.md), [architettura](README.md), [stato backlog](../../docs/backlog/STATUS.md), [rapporto CPU e campionamenti](../../tools/CPU_PER_CORE_2026-12-18.md). Prima dell'implementazione leggere integralmente la procedura CONTRIBUTING, le note d'implementazione e DEV-04 con le pagine «Da leggere prima»; questo documento non sostituisce quelle verifiche.
