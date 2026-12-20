# Consolidamento CPU — 20 dicembre 2026

**PAUSA RICHIESTA DALL’UTENTE prima del nuovo caricamento. Sulla scheda resta Performance con diagnosticaON; OFF non costruito/caricato, regressioni sanitizzate interrotte, native complete/quattroSDK ancora da fare. Nessuna attività in background. [Ripresa esatta](RESUME_2026-12-20.md).**

## Decisione dell’utente e versione candidata

L’utente ferma ulteriori esperimenti di ottimizzazione e chiede consolidamento, caricamento della versione aggiornata e ripresa dei collaudi domani prima del freeze v1. Nessun tag o rilascio integrale autorizzato da questa consegna. Si conserva il beneficio dimostrato e si rimandano nuove ottimizzazioni al backlog.

La candidata usa Performance (-O2 PRIVATE solo progetto), SDK5.5.4 Debug-Og con wrapper dei task e assertion level2, 240MHz. Non cambia core, priorità, stack, buffer, frequenze, protezioni o API. Restano acquisizioni Power10Hz ed eccezione post-VPORT approvate, ottimizzazioni Core0 e attesa RuntimeR2 massima2ms solo a riposo. Copie di slot remoti vuoti evitate sotto lo stesso lock; sei variabili locali BoardMode inizializzate prima del getter senza cambiare stati/errori. [Piano compatibile copie](../docs/architecture/LOCAL_CORE1_REMOTE_COPY_GUARD_2026-12-20.md), [inizializzazioni locali](../docs/architecture/LOCAL_MODE_SNAPSHOT_INIT_2026-12-20.md), [compilazione già approvata](../docs/architecture/COMPILER_SECOND_PASS_2026-12-20.md).

**Candidata di collaudo, non qualifica completa del profilo compilatore o release.** Il default generico CMake resta sdk-default finché non terminano i gate fisici del piano R2, inclusi stack, stabilità e rollback sulla nuova versione. Per ricostruire la candidata scegliere esplicitamente `-DSBB_FIRMWARE_OPTIMIZATION=performance` e tutti i sei flag diagnostici OFF. Non confondere una ricompilazione senza questa opzione con il firmware installato.

La CI manuale accetta ora il parametro `compiler_profile=performance`: verifica il codice progettoO2 e l’immagine board con SDK protetto, senza cambiare il default delle CI ordinarie. I profili bench/demo e sanitizzatori sono attestati separatamente dalle verifiche locali.

## Benefici misurati sulla MCU

Banco B UID30962499065124, una sola scheda USB, nessuna periferica, rete CAN o carico elettrico; U77/CH446 assente normalmente. Screening60s per segmento, stesse sonde e programma, integrità e cleanup verificati.

| Confronto compilatore, stesso codice funzionale | Riferimento progetto-Og | Performance progetto-O2 |
|---|---:|---:|
| Core0 occupato a riposo |44,2849%|38,9548%|
| Core1 occupato a riposo |27,7926%|25,1614%|
| Core0 occupato col programma di calcolo |57,4630%|52,5744%|
| Core1 occupato col programma di calcolo |99,7691%|99,7038%|
| Iterazioni utili/s nel medesimo intervallo CPU |50053,57|60740,76|

**+21,3515% di lavoro utile**, non CPU risparmiata da un programma limitato a velocità fissa. Il programma sfrutta intenzionalmente Core1. Le percentuali per-core sono del firmware con diagnostica ON; non attribuirle al prodotto OFF. I record del contatore sono ritagliati sullo stesso intervallo CPU (601 record/campagna), non sull’intero setup da65s. Il programma non usa risorse elettriche e non è un test display/motore o VM-07.

Immagini ON del confronto: Og `e34742c3568aade9fe6424a4628517bf394df6319c0662fe113116c0a6413b14`, Performance `2ed072fb4b1632e4819e1a202c8c812e4e9eeaad03fec021d684a6b8e13464ac`. Ogni boot è registrato; nessun reset nei segmenti validi. Zero errori Power. RAM statica totale invariata. L’audit dei frame compilati non sostituisce le misure fisiche dello stack; l’inlining può aumentare un frame senza aumentare della stessa quantità il picco della catena di chiamate.

Prima del confronto compilatore, la sola guardia delle copie remote ha mostrato nello screening ON Core0 45,1153→43,5593%, Core1 29,3420→27,4266%; verifica OFF aggregata35,6452→34,9677%. Non sommare questi delta a quelli di altre immagini/coorti.

## Tentativi e limiti conservati

Il primo profilo era privo della sequenza di arming WARNING→INFO e non attivava R2: fallimento del controller conservato, non prova del firmware R2. Il primo carico con attribuzione per-task rigorosa fallisce; i successivi hanno scope dichiarato solo per-core e throughput. Gli errori diagnostici owner3/F08 dettaglio1 restano archiviati: **attribuzione per-task sotto saturazione non qualificata**. I produttori e i controlli non sono stati allargati né cambiati. Percentuali per-core e Power hanno osservatori separati validi. Non promuovere i tempi lordi di fase a CPU esclusiva.

Size è stata compilata e controllata, ma non misurata sulla scheda e non selezionata; SDK Size non è applicato. Lo stop agli esperimenti evita nuovi confronti. Nessun tentativo RegistryIdle, FlowEpoch, batching lock o driver-idle precedentemente scartato viene reintrodotto.

[Evidenze screening, raw lossless, tentativi e controller](evidence/2026-12-20-cpu-second-pass/README.md). [Gate del consolidamento e firmware installato](evidence/2026-12-20-cpu-consolidation/README.md).

## Alla ripresa: consolidamento, poi collaudi prima del freeze

1. Completare prima i gate software/SDK e il caricamentoOFF descritti nella ripresa. Identificare scheda, sorgenti, profilo e hash effettivamente installato; leggere il verbale finale prima di aprire la USB. Un solo proprietario della porta. Non rilanciare controller storici con hash/UID/path vecchi.
2. Completare i gate del compilatore sulla nuova immagine: picchi heap/stack (workerOTA4096B con almeno512B liberi nel percorso provato), stabilità prolungata, avvio senza Flow, aggiornamento sano/conferma durevole e rollback negativo/ripristino. Le precedenti prove di altre immagini rimangono storiche.
3. Programmi/Flow: Load/Start/Stop/Delete, debug, errori e recupero; riprovare VM-07 ±1ms con fase temporale indipendente, senza rilassare il criterio. Le prove del programma di calcolo non lo chiudono.
4. Seguono collaudi fisici di IO/sensori, corrente/tensione, gate e protezioni, CAN multi-scheda/hotplug e aggiornamento remoto, radio e carico combinato secondo [piano](COLLAUDO_FUNZIONI.md). Iniziare dai casi USB-only indipendenti; mantenere bloccati solo quelli che richiedono attrezzatura assente. Variante con matrice richiede hardware presente; verificare capacità assenti corrette su questa scheda.
5. Risolvere esplicitamente PRG-01 e gli altri conflitti applicabili; CI del commit pubblicato e criteri di release. Nessun freeze v1 finché i gate obbligatori sono aperti; un rilascio preliminare con limitazioni richiede decisione esplicita, non cancellazione dei criteri.

I106ticket/256criteri originali rimangono integri. Le49righe fisiche originali non chiuse non vengono promosse sulla base dell’ottimizzazione o dei test host. CPU<5% resta non dimostrata; l’utente decide di rinviare ulteriori ottimizzazioni, non di riscrivere il requisito. Clock160MHz/adattivo, applicativi suCore0, DMA sotto carico e ulteriori riduzioni di lavoro restano backlog, senza approvazione implicita.
