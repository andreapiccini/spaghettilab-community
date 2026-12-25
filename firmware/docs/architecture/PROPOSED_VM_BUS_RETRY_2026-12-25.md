> **Esito corrente:** piano approvato; la variante R4 combinata con il controllo del Registry vuoto è stata consolidata e adottata nel profilo `v1-candidate`. [Contratti e prove](VM_BUS_RETRY_AND_QUIET_REGISTRY.md). Le varianti isolate non adottate e i loro risultati rimangono cronologia.

# DEC-VM-BUS-RETRY-20261225 — piano approvato, esperimento non adottato

L’utente ha approvato esplicitamente: «Sì, approvo il piano DEC-VM-BUS-RETRY. Procedi in autonomia con la modifica e i test da un minuto sulla scheda, mantenendo tutte le funzioni e senza allargare le soglie».

**Stato corrente:** implementato e provato in quattro varianti, non promosso per mancato beneficio complessivo dimostrato. Codice applicativo ripristinato al riferimento, patch e prove conservate nel [rapporto](../../tools/VM_BUS_RETRY_2026-12-25.md). Il riferimento normale R19 è nuovamente sulla scheda. I contratti sotto documentano l’esperimento approvato; non sono contratti adottati nel firmware normale.

## Problema misurato

Il timer interrompe puntualmente, ma una pubblicazione di un altro protothread può bloccare tutto il task esecutore VM mentre aspetta il mutex del bus. Anche il programma con il timer scaduto deve aspettare che quella chiamata termini.

La sonda finale ha correlato la stessa scadenza fra timer, chiamata VM e acquisizione del mutex:

| Misura diagnostica | Osservato |
| --- | ---: |
| Interrupt rispetto alla scadenza | −13 µs |
| Tentativo immediato di ottenere il mutex | Fallito in 2 µs |
| Attesa successiva nella chiamata bloccante | 1.816 µs trascorsi |
| IRQ → VM pronta | 2.084 µs |
| VM pronta → ripresa | 23 µs |

All'inizio dell'attesa il detentore era il controllo qualità System sul Core 0, dentro `internal_bus_check_quality`. Il chiamante VM sul Core 1 era dentro `publish_at`, nel protothread concorrente. Il rilascio del medesimo detentore non è stato correlato: i 1.816 µs includono possibile descheduling e non misurano il suo costo CPU esclusivo. La sonda altera il carico: questi non sono i tempi del firmware normale e non provano la causa esatta del singolo campione storico da +1.331 µs.

Nel riferimento normale fresco: 29.030 attese, extra medio 41,397 µs, massimo 813 µs, nessun anticipo o extra oltre 1 ms in 60 secondi. Nella precedente prova con tre scritture: 29.127 attese, media 40,938 µs, un extra di 1.331 µs, esterno agli intervalli delle scritture. Il criterio stretto sui picchi resta aperto.

Due alternative compatibili sono state provate e scartate: guardia locale senza notifica qualità vuota (medie 50,819 e 51,165 µs; picco 1.362 µs con scritture) e algoritmo qualità esistente sui soli topic dichiarati (43,897 µs, picco 1.172 µs). Nessun loro codice o flag è stato mantenuto. [Rapporto e prove](../../tools/TIMER_OUTLIER_DIAG_2026-12-25.md).

## Modifica proposta

La sola pubblicazione VM prova a ottenere il mutex senza attendere. Se non riesce, conserva istruzione e argomenti e restituisce il turno allo scheduler esistente. Gli altri protothread e i checkpoint delle scadenze possono avanzare. Il programma riprova nei turni successivi; alla prima acquisizione riuscita esegue esattamente il corpo di pubblicazione attuale una sola volta.

Non introduce una coda asincrona né comunica un successo prima della pubblicazione. Non esegue codice utente in ISR. I servizi di sistema mantengono le API bloccanti esistenti. Non elimina pubblicazioni, controlli qualità, filtri, eventi, CAN, observer o acquisizioni.

Ticket: TIM-01/TIM-02, VM-05, SCH-01/02, BUS-01/02/03/05. Restano invariati ISA, pacchetti, protocollo Flow, persistenza, pinout, priorità, frequenze e capacità. Non serve migrare programmi o impostazioni.

## Contratti da confermare

1. Nuova operazione HAL di tentativo immediato, utilizzabile solo da task: restituisce BUSY senza possesso oppure successo con possesso. Le API bloccanti attuali restano invariate.
2. Il bus distingue BUSY senza effetti da tutti gli errori normali. Nessun timestamp registrato, contatore, filtro, valore, evento, notifica o callback avanza in un tentativo fallito. Owner, epoch e mapping vengono nuovamente verificati prima del successo.
3. `publish` e `publish_bytes` conservano argomenti e PC sul BUSY. Nessun nuovo errore o timeout utente, doppia consegna o successo anticipato. Il percorso `IO_BUSY` delle periferiche non va riutilizzato impropriamente: ha deadline, risultati e cancellazioni diversi.
4. Solo il protothread interessato restituisce il turno. Stop, Pause, Delete e Swap restano efficaci senza pubblicazioni tardive. L'ordine nel singolo protothread è invariato; può cambiare l'interleaving tra protothread durante l'attesa: è il cambiamento di scheduling da approvare.
5. Un tentativo BUSY non deve essere presentato dal debug come istruzione completata. Conservare semantica di step, breakpoint, conteggio passaggi e watchpoint senza ricontare impropriamente i tentativi. Definire questo dettaglio prima dell'adozione; un eventuale bitset privato per 32 contesti deve essere azzerato nei percorsi di reset, Stop e Swap.

## File e risorse

- `hal/platform_services/include/hal_platform_services.h` e backend ESP32-S3, SIM e native: tentativo non bloccante.
- `middleware/internal_bus/include/internal_bus.h` e `internal_bus.c`: percorso di tentativo con corpo di pubblicazione condiviso.
- `app/interpreter/svc_bus.c`, `services.c`, `turn_loop.inc` e header privato solo se necessario: restituzione del turno, conservazione del PC e debug.
- Test e documenti pertinenti, senza modificare i prodotti generati direttamente.

Obiettivo: zero RAM statica aggiuntiva; tetto di 16 B solo per stato privato indispensabile, senza nuovi buffer o code. Stack: massimo +32 B per funzione. Codice: massimo +2 KiB. Cluster IRAM entro gli 8 KiB già ammessi; il normale R19 ne usa 5.599 B. Nessun nuovo task, heap, limite inferiore, modifica SDK, riduzione di stack o disattivazione di protezioni.

## Rischi e alternative

Il tentativo a timeout zero non eredita la priorità come una chiamata bloccante. Misurare quindi anche progresso del detentore System, latenza delle pubblicazioni e freschezza dei segnali: migliorare solo il timer non basta. Non aggiungere boost manuali di priorità senza ulteriore piano.

Altri rischi: starvation delle pubblicazioni sotto contesa continua, polling improduttivo, interleaving diverso, debug, argomenti obsoleti dopo Stop/Swap e altri lock prima o dopo il bus. Il tentativo non bloccante non elimina arresti globali flash/cache, sezioni critiche IRQ o callback sincrone già in esecuzione. Il beneficio va dimostrato, non promesso.

Alternative: accorciare ulteriormente i detentori del mutex; riqualificare l'indice delle sottoscrizioni preesistente (+1.024 B interni, già scartato su altri profili, non attivato qui); pubblicazione asincrona con coda e completamenti, più invasiva. Le due alternative locali senza stato nuovo già provate non hanno migliorato le misure.

## Prove e ripristino

Dopo approvazione: un candidato, build SDK con protezioni identiche, caricamento e confronto fisico di 60 secondi con bytecode originale, calcolo concorrente e due radio pronte. Conservare media, distribuzione, picchi, anticipi, throughput del concorrente, errori, archivio e stato finale. Provare anche le tre scritture se il primo confronto dà beneficio. Non promuovere un limite universale da una finestra breve e non allargare alcuna soglia.

Solo dopo beneficio: regressioni mirate Bus/VM/thread, argomenti int/float/bytes, permessi, FIFO/overflow/filtri/qualità, contesa, Stop/Pause/Delete/Swap e debug. Sulla scheda: VM-07, 32 protothread, segnali/debug, radio con ADC e digitale. Confrontare CPU e RAM con lo stesso carico e sonde dichiarate. Adottare solo con funzioni integre e beneficio verificato; altrimenti ripristinare.

Ripristino: flag candidato OFF e normale R19 congelato, BIN SHA-256 `e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501`. I sorgenti temporanei delle sonde sono ripristinati. La cache SDK mutabile contiene l’esperimento R4 non adottato: non caricarla alla cieca; riconfigurare esplicitamente `v1-candidate` prima di ricompilare.

## Autorizzazione ed esito

Conferma specifica ricevuta e registrata in APPROVAL.json. Implementazione, varianti e test rientrano nel piano; nessuna modifica alle soglie. R1/R2 scartate, R3/R4 non adottate. Il ripristino e le evidenze seguono il piano approvato. Nuovi cambi a Registry, task o priorità richiedono un piano specifico prima dell’implementazione; la sola fase osservata in IRQ non basta ad attribuire il ritardo.
