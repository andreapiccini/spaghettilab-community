# DEC-CORE0-DISCOVERY-SCAN-20261219 — proposta da approvare

Stato: **APPROVATA; implementazione e prova fisica in corso**. Il 19 dicembre2026 l’utente conferma «Approvo l’esperimento» alla richiesta che cita questo piano e i suoi limiti. Priorità chiesta dall’utente: CPU Core0 su singola scheda; recupero dopo hotplug e qualifica multi-scheda rinviati. Decisione da richiedere prima di cambiare sincronizzazione/tempi di esecuzione (AGENTS.md).

## Problema e perimetro

CTX-01/2 (CPU), TOP-01 e TOP-03 (discovery, identità/prova topologia), CAN-01/04 (presenza e accesso remoto). Riferimenti: contesti_esecuzione, interno_4_ponte_can, dati_3_protocollo_can e backlog_e10_piu_schede nel manuale originale. Nessuna revisione delle decisioni normative D# o del protocollo proposta.

La misura fisica qualificata su A attribuisce core0 81,43%, core1 39,35%, CANapp57,02% della capacità di un core. È attribuzione a task, non misura interna della discovery e può comprendere ISR. Non promette un risparmio preciso. In topology_discovery_round i controlli stato e ammissioneGetInfo percorrono31slot prendendo/rilasciando il mutex per ciascuno; summary_round aggiunge una scansione analoga. I mutex sono FreeRTOS e gli slot vuoti non hanno lavoro utile. Con31slot vuoti e summary non saturato, queste tre scansioni eseguono93 coppie lock/unlock per giro (esclusi altri lock). Il giroCAN nominale resta1ms, o più frequente in presenza di frame.

## Esperimento minimo

Solo middleware/topology_discovery/topology_discovery.c; eventuale test mirato sotto test/topology_discovery dopo il primo risultato fisico. Nessuna modifica HAL, bridge, SDK, task o API pubblica.

Prima di ciascuna fase ottenere sotto il mutex esistente una maschera locale32bit degli slot remoti used. Eseguire il corpo originale soltanto sugli indici presenti, in ordine crescente, rileggendo sotto il lock originale tutte le condizioni operative. Nessun puntatore o stato di identità conservato oltre il lock. Usare used, non ready/present: mantenere anche slot LOST/detached per i percorsi che ne richiedono manutenzione. Nessuna rimozione di schede o servizioCAN quando inattivo.

Ricalcolare la maschera fra fasi che possono modificare la discovery, in particolare dopo topology_apply_can_round; per summary riusare il lock già presente nel conteggio pending se coerente. Non spostare callback, eventi o richieste sotto mutex; mantenere ordine e budget di una ammissione per giro. Se l’analisi mostra scrittori che rendono non valida la fotografia nello stesso giro, fermarsi e rivedere la proposta prima di implementare la variante interessata.

Obiettivo risorse: zero nuova RAM statica/heap/coda, maschere locali riutilizzabili; verificare delta stack compilato, massimo32byte aggiuntivi per frame coinvolto. Nessun cambio agli stack allocati. In caso di superamento fermarsi prima del caricamento.

Preservare31peer, tutti gli stati/UID/lifetime e controlli di compatibilità, perdite1s/3s, GetInfo500ms, retry100ms/3s, proof500ms/1s, pendingMax2, priorità, frequenze, watchdog, Safety10Hz e refreshVPORT. Nessun cambio a partizioni, boot, rollback, protocolli, formati o impostazioni; nessuna migrazione.

## Alternative e cosa si perde

DMA accelera trasferimenti di dati delle periferiche; questa proposta riduce decisioni e mutex software su tabelle di peer, non trasferimenti. Non è stato identificato un percorsoDMA per questi controlli. Hardware/driver e carico trasferimenti saranno valutati separatamente, senza modifiche qui. Rallentare il giroCAN o spegnereCAN senza peer potrebbe ridurre capacità o tempi: non fa parte della proposta. Un bitset persistente eviterebbe anche la scansione iniziale, ma imporrebbe coerenza su ogni mutazione e nuova risorsa: escluso da questo primo esperimento.

Nessuna funzione o prestazione viene intenzionalmente ridotta. Rischi: foto divenuta obsoleta, salto di manutenzione su slotLOST/detached, ordine di ammissione alterato, aumento della sezione critica per leggere31flag. Conservare rivalidazione, foto per fase e prove specifiche; non dichiarare esclusi i rischi dalla sola build.

## Misura fisica prima e dopo

1. Attendere assetto singola scheda. Identificare MAC/UID, verificare Hello, EMPTY/Idle,16righe isolate, versione, stato errore e ripristino disponibile. Se USB non risponde, nessun flash alla cieca; segnalare blocco.
2. Usare diagnostica task già approvata, con flagCANdiagnosticOFF. Nuova baseline sulla stessa scheda corrente,600s attivi e60s senzaFlow; non confrontare direttamente B con vecchia misura A.
3. BuildESP32-S3 del candidato, registrare sorgente/configurazione/hash, controllare immagine/IRAM, RAM e stack; protezioniSDK e flag identici alla baseline. Caricare secondo proceduraOTA già usata e conservare anche tentativi falliti.
4. Ripetere identico banco600s+60s: core0/core1, CANapp/Comm, CPUaggregata, RAMminima, reset/archivi/errori, tempi risposta e stato righe. Riportare differenza misurata, senza inventare percentuali della sola discovery. Segnare le variazioni di temperatura/caricoPC se note.
5. Mantenere come candidato soltanto se riduzioneCore0 >1punto senza nuove anomalie osservate; miglioramento piccolo va riconfermato prima di sceglierlo. Questo criterio è un filtro sperimentale, non una garanzia di tutte le funzioni. In assenza di beneficio o con regressione ripristinare l’immagine di riferimento salvata e verificarla.
6. Dopo beneficio fisico: test mirati (slot vuoti, nuovi peer, LOST/detached, sostituzione identità, cambio topologia/proof, ordine/budgetRPC) e controlli richiesti da CONTRIBUTING. La prova multi-scheda resta obbligatoria e aperta: nessun merge finale/main o chiusura ticket da un banco solo. Consolidamento e altre ottimizzazioni separati.

L’approvazione richiesta riguarda soltanto questo esperimento, build/caricamento/misura e ripristino, entro i limiti sopra. Non comprende fix recuperoUSB/CAN, SDK/watchdog, riduzione frequenze o nuove politiche di rete.


## Revisione del metodo di prova richiesta dall’utente

Il19 dicembre2026, quando il primo confronto lungo del candidato è già quasi concluso, l’utente chiede «fai un minuto» per accelerare le iterazioni. Per i tentativi successivi i confronti diventano60s per versione; il riscaldamento è dichiarato a parte e restano integri controlli di dati, reset/errori, criterio di beneficio e ripristino. Le prove lunghe sono rinviate al consolidamento dopo un miglioramento concreto. Non cambia la logica del firmware, nessuna nuova modifica architetturale è approvata. Il confronto600s già raccolto in questa campagna viene conservato, non ripetuto né presentato come misura da60s.
