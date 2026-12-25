> **Per la campagna corrente a singola scheda USB/rete:** usare la [checklist definitiva di 20 righe](SINGLE_BOARD_USB_NETWORK_CHECKLIST.md). Questa guida generale conserva tutti i criteri, ma non estende automaticamente il perimetro fissato dall’utente.

> **Bluetooth aggiornato:** [GATT+Wi-Fi+ADC sul firmware d241](BLE_ADC_AFTER_I2C_2026-12-24.md) PASS60s,3×15000campioni,Power0failure/0retry,boot457/crash0,16isolate/radioOFF,owner107chiuso. [Collaudi singola scheda ancora aperti](SINGLE_BOARD_REMAINING_2026-12-24.md). Questo esito supera il precedente setupBluetoothfallito;non chiude tutte lefunzioni.

> **Qualifiche aggiuntive24dicembre:** [esiti singola scheda](SINGLE_BOARD_FOLLOWUP_2026-12-24.md). 286catture/60s,3cancel, confini245984/245985/max262144,3riconnessioni logiche,VM+due radio60s,ADC2 eprogramma60104B positivi su4b09. OTA non valida rifiutata conHAL_IO invece delcodice atteso: [contratto da chiarire](../docs/backlog/OTA_INVALID_IMAGE_DIAGNOSTICS.md); ripristino normaleOTA eSDKPASS. Finale447/crash0/Idle/16isolate/radioOFF, owner102chiuso13. Restano qualifiche prolungate, grafo complesso/pressione e banco esterno; non tutti i256criteri chiusi. Prevale sui checkpoint storici sotto.

> **Nuova campagna singola scheda23dicembre:** [esiti e causa radio](SINGLE_BOARD_RADIO_2026-12-23.md). Timer/recorder/TCP/BLE singolo e10lettureADC2 positivi; ADC1+radio eGATTconWiFi falliti. DiagnosiServiceCore0/prio2 pronto ma oltre500ms; proposta2→3 da approvare. Boardboot428/crash2,radioOFF,owner93aperto. Questo stato prevale sul checkpoint precedente.

> Ultimo checkpoint funzionale22dicembre: [stato e ripresa](FUNCTIONAL_USB_2026-12-22.md).36controlli specificipositivi, USBnonrispondentedoporeset/Delete;owner81chiuso, recuperofisicorichiesto. Nessun nuovo flash/tag.

> Carico rappresentativo22dicembre: [risultati e decisione utente](REPRESENTATIVE_LOAD_2026-12-22.md). MargineCPU soddisfacente,media112µs/10msaccettata;picchi ePower restano registrati. Finale7adc,guardboot399. Nessuna qualifica universale.

> Checkpoint20dicembre: priorità ottimizzazione sospesa per scelta dell’utente dopo beneficio misurato; consolidamento e collaudi prima del freezev1. [Stato corrente e prove da completare](CPU_CONSOLIDATION_2026-12-20.md). I conteggi e le CPU del17dicembre sotto sono storici.

> Aggiornamento19dicembre2026: [ripresa corrente](RESUME_2026-12-19.md) e [prova10Hz](POWER_10HZ_BOARD_2026-12-19.md). Il testo sotto resta cronologia riferita alle proprie immagini.

# Collaudo delle funzioni del firmware

**Alla domanda «funzionano tutte le funzioni?» oggi la risposta è: non è ancora dimostrato.** Esistono implementazione e prove software, ma la qualificazione fisica è incompleta. La CPU a programma fermo è ancora troppo alta. Questo documento è la guida operativa unica per utente, developer e agente; gli esiti storici restano nelle prove collegate.

## Stato verificato al17 dicembre2026

Il riferimento è main `71a75b3`, app completa SHA256 `343f6ff347fc20cc31d76bdb07a21c279a6ba028945c77017451c93ef8d3673c`, versione locale0.0.0. Ultima verifica registrata: slot1, sequenza4, SDK VALID; ESP32-S3 UID/MAC `1c:29:04:c3:95:44`, sola USB, senza CH446Q/U77. Prima di ogni nuova campagna rileggere identità/versione/hash: questo è uno snapshot delle prove, non una lettura in tempo reale.

| Funzione o requisito | Cosa sappiamo sulla scheda | Cosa non è ancora dimostrato |
| --- | --- | --- |
| Avvio del firmware completo | Funzionamento continuativo600s e fase60s senza Flow verificati | Tutti i percorsi avvio/recovery e carico massimo |
| USB/Flow | Eco10KiB identica, Info/Status/righe e sessioni continuative verificati | Tutte le operazioni applicative, errori e distacco dati mantenendo alimentazione |
| Aggiornamento locale | Nuova versione, conferma durevole, rollback automatico e ripristino completo verificati | Ogni interruzione/power-loss e aggiornamento via CAN |
| Variante senza matrice | U77 assente riconosciuto; capacità matrice/riferimento bufferizzato false | Connessioni elettriche e DAC/opamp sulla variante con matrice |
| LED | Sequenze di avvio e blu/progresso OTA osservati dall’utente | Tutti i colori, assenza tremolio, corrente e requisito CPU |
| Sensori interni/scatola nera | Dati INA con qualità GOOD e archivio leggibile osservati | Accuratezza elettrica, tutti i guasti, recorder completo |
| CPU |68–74% sulla baseline con programma fermo | **Requisito idle<5% NON SUPERATO; ottimizzazione da concludere** |
| RAM | Buffer RMT alternativi TX/RX per ciascuna delle16righe applicati; worker OTA misurato4720/5120B e minimo stack libero1424B | Picchi globali, frammentazione/leak e stack di tutti i task sotto carico combinato |
| VM/programmi/debug/log/IO/CAN/radio/cattura/generatori/Safety elettrica | Prove software e/o osservazioni parziali documentate | **Qualificazione fisica completa ancora aperta**: vedere campagne sotto |

Il registro originale contiene106ticket e256criteri.52criteri sono stati classificati come prove fisiche originali:3superati (HAL-08/1, FW-01/1, FW-02/1),49non chiusi, inclusa la CPU che ha misure non conformi. **Non significa «3 funzioni su52»: molti ticket e funzioni contengono più criteri e prove comuni. Nessun ticket intero è dichiarato integralmente qualificato.** Anche i criteri originariamente verificati in simulazione vanno esercitati end-to-end sulla scheda per sostenere un’affermazione di funzionamento fisico.

Fonti degli esiti: [rapporto completo/OTA](FW_READBACK_MMAP_2026-12-17.md), [USB](HARDWARE_USB_2026-12-16.md), [variante](MATRIX_VARIANT.md), [CPU](CPU_ATTRIBUTION_2026-12-17.md), [CPU per core e margine](CPU_PER_CORE_2026-12-18.md), [audit originale](acceptance_audit.json), [stato ticket](../docs/backlog/STATUS.md). Non cancellare esiti negativi o promuovere osservazioni parziali a prove dell’intera funzione.

Aggiornamento18 dicembre: [prima prova fisica programmi viaUSB](PROGRAM_USB_2026-12-18.md). Load/Start/Stop/Delete osservati, stream temporizzato non supera i controlli; nessun ticket chiuso. Correzione Stop/Delete del client senza modifica MCU.

## Cosa si può fare con il banco attuale

| Assetto | Prove possibili | Occorre aggiungere |
| --- | --- | --- |
| Sola scheda e USB | Identità/avvio, Flow, programmi senza uscite attive, VM/scheduler, debug applicativo, log, archivio, CPU/RAM, OTA locale | Fixture software controllate e registrazione; backend diagnostico separato quando serve |
| Stessa scheda, rete/client compatibile | Wi-Fi e BLE reali | AP/client TCP e client BLE, configurazione/provisioning verificati |
| Misure elettriche e IO | Gate, VPORT, ADC, PWM, impulsi, catture, IRQ e protezioni | Multimetro, oscilloscopio/analizzatore, sorgenti note, sensori, carichi controllati, cablaggio confermato |
| CAN/dispositivi/OTA remoti | Rete, tunnel, topologia, quote corrente, aggiornamento remoto | Almeno una seconda scheda, bus terminato, alimentazioni e fixture specifiche |
| Funzioni matrice/DAC con opamp | Connessioni e percorso analogico dipendente dalla matrice | Scheda con CH446Q/U77 e circuito effettivamente montati |

Le funzioni assenti per variante devono risultare **non disponibili e correttamente rifiutate**, non «rotte» e non «superate fisicamente». Non disabilitare servizi condivisi in base all’assenza di chip diversi da U77. Il solo rilevamento U77 non prova cablaggio o correttezza della matrice.

## Ordine di lavoro per l’agente

1. Leggere questo piano, `CONTRIBUTING.md`, architettura e note di ripresa. Identificare immagine e banco; salvare backup verificato. Tenere un solo proprietario della porta. Nessun nuovo test è stato eseguito per creare questo documento.
2. **Priorità immediata: CPU e RAM sulla scheda completa** (T01/T02/T04), quindi funzioni USB-only T05/T06/T08/T17/T18/T20. I controlli host servono come regressione per modifiche mirate; non sostituiscono il collaudo fisico né devono diventare l’obiettivo del lavoro.
3. Concludere il confronto R2 già approvato: SDK Debug/Og e tutte le protezioni invariati, ottimizzazione PRIVATE dei soli componenti progetto. Ramo `firmware/compiler-optimization-proposal`, implementazione029680f e guida7959b97. Nessun candidato qualificato/installato alla data del documento. Le suite interrotte per pausa non sono prove complete; nessun avvio automatico residuo deve essere scambiato per autorizzazione a flashare. Usare nuove etichette per i tentativi e conservare i log precedenti.
4. Installare soltanto un candidato che abbia superato i gate software necessari. Confrontare sulla scheda lo stesso assetto, programma, frequenza, sottoscrizioni e durata della baseline:600s+60s senza Flow, risorse separate, OTA sana/conferma al riavvio, prova negativa/rollback, ripristino e60s finali secondo piano R2. Una misura con debugger non prova la latenza funzionale. Niente promozione senza miglioramento misurato e assenza di regressioni; CPU<5% resta aperta se non raggiunta.
5. Proseguire con le campagne fisiche, prima banco senza carichi, poi ingressi noti e generazione, infine alimentazione/protezioni con strumenti. UART di espansione e polarità VPORT_SEL restano da confermare: non inventare pin o polarità.
6. Eseguire rete/radio e stress combinato quando l’assetto è disponibile. Bloccare solo i casi dipendenti da hardware mancante e continuare quelli indipendenti. Non dichiarare completo il firmware mentre restano casi obbligatori senza esito.
7. Per ogni prova registrare precondizioni, azioni, valori misurati, risultato, hash/log e ripristino. Se fallisce: conservare tutto, riprodurre, correggere nel perimetro approvato e ripetere la prova interessata più le regressioni pertinenti. **Se la correzione cambia architettura, ownership, risorse, priorità, timing, contratti o protezioni: segnalare l’impatto, proporre un piano concreto e fermare quella modifica finché l’utente lo conferma.** Le approvazioni R2 e precedenti restano valide nel loro perimetro.

La pausa dell’implementazione non è revocata dalla richiesta di questa documentazione. Questo piano non avvia flash, carichi, reset o test automaticamente.

## Come registrare e decidere l’esito

Usare [piano operativo JSON](collaudo_funzioni_plan.json):26campagne,106ticket,256criteri originali e modello di verbale. Copiare un verbale per tentativo; non sovrascrivere quello fallito. Registrare UID/revisione/variante, commit, hash app/config, profilo, collegamenti/alimentazione, strumenti/range, azioni, valori con unità e timestamp, atteso/osservato, file di prova e hash, cleanup.

Stati da usare: **NON ESEGUITO**, **SUPERATO**, **FALLITO**, **BLOCCATO** (specificare cosa manca), **NON APPLICABILE ALLA VARIANTE** (con motivazione/capacità). Una nota PARZIALE riassume osservazioni, non equivale a SUPERATO. Ogni esito è legato all’immagine e all’assetto provati. Una nuova versione richiede revalidazione pertinente: i risultati vecchi non si trasferiscono automaticamente.

Una funzione è dichiarabile funzionante solo quando passano comportamento normale, errori/timeout, stop/ripristino e rilascio risorse, misura fisica pertinente e integrazione sotto carico. «Tutte le funzioni» richiede copertura di tutti i ticket applicabili, criteri originali e gate comuni; nessun fallimento o blocco obbligatorio può essere nascosto. I criteri in conflitto restano aperti fino alla decisione dell’utente. Il JSON è una traccia di copertura, non un esecutore automatico né una nuova certificazione.

## Campagne operative

Ogni campagna collega i ticket originali; i valori esatti non ripetuti qui restano nel backlog e nell’audit collegati dalla [matrice completa](COLLAUDO_COPERTURA.md). Le campagne sono un ordine operativo aggiuntivo: non sostituiscono né riducono i256criteri.

### T00 — Identità, immagine e infrastruttura

**Stato:** PARZIALE: identità/immagine e FND-03/2 verificati; restano gli altri criteri della campagna. **Ticket:** FND-01, FND-02, FND-03, FND-04, FND-05, FND-06, HAL-01, HAL-02, HAL-11, VM-00.

**Occorrente:** Repository, SDK5.5.4, binario completo e backup; non richiede carichi.

**Procedura:** Registrare commit, tag, hash app/config, UID e partizioni; verificare corrispondenza tra immagine installata e dichiarata. Separare controlli strutturali/generazione/build/CI dalle prove sulla scheda.

**Atteso:** Versione e hash identificabili; build riproducibile, interfacce e generati coerenti. CI verde non prova un binario scaricabile: FND-03/2 è ora provata sul run50231936341/d64ead1 con download e hash reali ([rapporto](CI_DOWNLOADABLE_ARTIFACTS_2026-12-18.md)); non dedurla dalla sola build. Il criterio FND-05/3 cita letteralmente0.1.0: un tag diverso va registrato come differenza, non cambiato nel requisito.

**Ripristino:** Nessuna riscrittura dello scheletro iniziale per riprodurre le vecchie fasi del progetto.

**Dettagli:** [ACCEPTANCE_FOUNDATION_HAL.md](ACCEPTANCE_FOUNDATION_HAL.md), [FINAL_VERIFICATION.md](FINAL_VERIFICATION.md).

### T01 — Avvio, modalità e riconoscimento hardware

**Stato:** PARZIALE: avvio/identità/capacità osservati; recovery completo aperto. **Ticket:** CTX-01, SYS-01, SYS-02, SYS-03, HLT-01.

**Occorrente:** Scheda completa, sola USB, senza programma utente e senza carichi.

**Procedura:** Leggere Info/Status, capacità, 16 righe, archivio crash; eseguire avvio normale, riavvio controllato e, in sessione dedicata con fallback, i casi di recovery del backlog. Confrontare prima/dopo.

**Atteso:** Nessun riavvio inatteso; modalità coerente, programma fermo, righe libere/isolate. U77 assente: capacità matrice e riferimento bufferizzato false, nessun errore per la variante senza matrice. Recovery e contatore crash vanno provati separatamente.

**Ripristino:** Lasciare firmware completo e programma fermo; preservare gli archivi invece di cancellarli per ottenere un esito.

**Dettagli:** [ACCEPTANCE_SYSTEM.md](ACCEPTANCE_SYSTEM.md), [MATRIX_VARIANT.md](MATRIX_VARIANT.md), [FW_READBACK_MMAP_2026-12-17.md](FW_READBACK_MMAP_2026-12-17.md).

### T02 — USB e protocollo Flow

**Stato:** PARZIALE: eco e comunicazione prolungata provate; contratto completo aperto. **Ticket:** HAL-08, COM-01, COM-02, COM-03, COM-04, COM-05, COM-06.

**Occorrente:** Sola USB; alimentazione indipendente confermata per il solo distacco dati senza spegnimento.

**Procedura:** Usare una sola sessione Flow: Info, Status, letture e sottoscrizioni; esercitare frammentazione, messaggi errati, timeout, duplicati e riconnessione. Eseguire eco10KiB nel profilo usb_echo separato. Per gli eventi disconnect/connect tenere la scheda alimentata.

**Atteso:** Eco10240 byte identici già provata. Risposte correlate, errori espliciti, nessuna doppia azione sui duplicati, nessun blocco e heartbeat conservato. Spegnere con la USB non dimostra i due eventi della coda a scheda alimentata.

**Ripristino:** Chiudere la porta e ripristinare board completo dopo usb_echo. Non confondere eco, console bench e Flow.

**Dettagli:** [FLOW_CLI.md](FLOW_CLI.md), [HARDWARE_USB_2026-12-16.md](HARDWARE_USB_2026-12-16.md), [USB_LINK_2026-12-16.md](USB_LINK_2026-12-16.md).

### T03 — Banco diagnostico, tempo, timer e watchdog

**Stato:** DA ESEGUIRE. **Ticket:** FND-07, HAL-03.

**Occorrente:** Profilo bench dedicato, console USB del bench; backup e percorso di ripristino prima dei test di reset.

**Procedura:** Controllare marker bench, help, hello→OK e pippo→ERR unknown; poi time, timer10, restart/reason e wdt_starve/reason. Non inviare comandi bench al firmware board/Flow.

**Atteso:** HAL-03: differenza1.000.000±1000µs; timer10:10.000±1µs; reset watchdog circa1s e motivo WATCHDOG, reset richiesto COMMAND. Misurare i valori sul dispositivo.

**Ripristino:** Ripristinare board completo, verificare Info/Status, righe e hash.

**Dettagli:** [BENCH_CONSOLE.md](BENCH_CONSOLE.md), [ACCEPTANCE_FOUNDATION_HAL.md](ACCEPTANCE_FOUNDATION_HAL.md).

### T04 — CPU, RAM, stack e confronto di ottimizzazione

**Stato:** NON SUPERATO per CPU; baseline ripristinata, core/RAM/stack/blocco massimo osservati a riposo; carico/leak aperti. **Ticket:** CTX-01, HLT-02.

**Occorrente:** Firmware completo; sola USB per baseline idle; poi assetti di carico previsti da T24. Nessun debugger durante misure dei tempi.

**Procedura:** Misurare baseline identica per600s e60s senza Flow; registrare CPU, heap interno libero/minimo/blocco massimo, PSRAM, stack per task, turni Runtime e salute. Confrontare Performance/Size solo progetto secondo R2. Ripetere dopo carico, stop e disconnessione.

**Atteso:** CTX-01/2 richiede almeno60s senza reset e CPU<5%: baseline68–74%, quindi criterio NON SUPERATO. Memoria permanente interna non aumentata; nessun esaurimento/frammentazione crescente, rilascio risorse e margini stack documentati. Worker4096B, budget aggiuntivo5120B, minimo residuo osservato>=512B; baseline4720B/1424B. Per altri task usare limiti originali, non inventare soglie.

**Ripristino:** Ripristinare candidato qualificato o baseline; nessun cambiamento a priorità, stack, buffer, soglie, watchdog o scadenze senza piano approvato.

**Dettagli:** [CPU_ATTRIBUTION_2026-12-17.md](CPU_ATTRIBUTION_2026-12-17.md), [RMT_MEMORY_2026-12-16.md](RMT_MEMORY_2026-12-16.md), [OTA_BOARD_GUIDE.md](OTA_BOARD_GUIDE.md). ConfrontoIdle1:baseline73,4950%,candidata74,0399%, nessun beneficio dimostrato; [esiti percore,RAM e contatore](CPU_EMPTY_SLOT_COPY_2026-12-18.md). Baseline343 ripristinata e verificata:core0≈98,92%,core1≈46,47%;RAMinterna libera23607B,blocco massimoSDK7680B; carico/frammentazione/leak non qualificati.

### T05 — Interprete e scheduler sulla scheda

**Stato:** PARZIALE: contatore e pubblicazioni interni osservati; precisione temporale non conforme nel test con scadenze ricostruite. Restano le altre istruzioni, attese e il confronto PC completo. [Esiti del18 dicembre](PROGRAM_USB_2026-12-18.md). **Ticket:** VM-01, VM-02, VM-03, VM-04, VM-05, VM-06, VM-07, SCH-01, SCH-02, SCH-03, SCH-04.

**Occorrente:** Programmi fixture senza uscite attive; Flow e traccia dei valori/orari.

**Procedura:** Eseguire istruzioni, salti/call/return, syscall, trap, attese tempo/topic/IO e timeout; Start/Pause/Resume/Stop; confrontare per10s la sequenza con la fixture di riferimento. Misurare turni con carico.

**Atteso:** Sequenze e errori secondo criteri originali; VM-07/2: tempi entro±1ms. Nessuna istruzione o attesa monopolizza Safety o gli altri contesti; ripresa e stop rilasciano le risorse.

**Ripristino:** Stop, verificare running=false e righe rilasciate.

**Dettagli:** [ACCEPTANCE_VM_SCHEDULER.md](ACCEPTANCE_VM_SCHEDULER.md).

### T06 — Caricamento, validazione e ciclo di vita dei programmi

**Stato:** PARZIALE: Load/Start/Stop/Delete osservati sulla baseline; restano pacchetti corrotti, interruzioni, cambio programma e rollback. [Esiti del18 dicembre](PROGRAM_USB_2026-12-18.md). **Ticket:** PRG-01, PRG-02, PRG-03, PRG-04, PRG-05.

**Occorrente:** Sola USB, fixture valide/corrotte, precedente programma noto, backup dei dati.

**Procedura:** Caricare pacchetto valido; provare CRC/versione/struttura/richieste risorse errate, interruzione trasferimento e start fallito. Provare cambio programma, rollback, eliminazione e riavvio con ultimo programma.

**Atteso:** Errori esatti del backlog; vecchio programma integro dopo fallimento e stato Idle dopo delete. PRG-01/2 resta IN CONFLITTO (70KB rispetto ai limiti64KiB codice/128KiB totali): registrare dimensioni effettive e chiedere decisione, non cambiare limiti né accettazione.

**Ripristino:** Stop e ripristino dello stato dati concordato; nessun factory reset implicito.

**Dettagli:** [ACCEPTANCE_PROGRAMS.md](ACCEPTANCE_PROGRAMS.md), [FLOW_CLI.md](FLOW_CLI.md).

### T07 — Memoria persistente, impostazioni e calibrazione

**Stato:** DA ESEGUIRE. **Ticket:** HAL-10, SET-01.

**Occorrente:** Backup verificato di flash/dati/calibrazione; area bench identificata e separata da dati reali.

**Procedura:** Provare KV, read/write partizione e retained con comandi e valori originali; impostazioni valide/errate, riavvio e interruzioni controllate. Confrontare calibrazione e layout prima/dopo OTA.

**Atteso:** Valori richiesti conservati, nessuna scrittura fuori area, errore su limiti e corruzione. KV0x11 torna42; retained abc; slot/fallback e reset sono criteri distinti dall’OTA applicativa.

**Ripristino:** Ripristinare soltanto dati di test concordati. Test factory-reset/power-loss in sessione dedicata dopo backup.

**Dettagli:** [ACCEPTANCE_FOUNDATION_HAL.md](ACCEPTANCE_FOUNDATION_HAL.md), [ACCEPTANCE_SYSTEM.md](ACCEPTANCE_SYSTEM.md).

### T08 — Bus interno, eventi e qualità dei valori

**Stato:** PARZIALE: pubblicazione del contatore e confronto recorder/Flow osservati; restano eventi, filtri, qualità e altri criteri del bus. [Esiti del18 dicembre](PROGRAM_USB_2026-12-18.md). **Ticket:** BUS-01, BUS-02, BUS-03, BUS-04, BUS-05.

**Occorrente:** Programma fixture sulla scheda; sorgenti interne e, per i casi fisici, fixture di ingresso.

**Procedura:** Pubblicare valori e sottoscrivere con filtri/rate diversi; verificare timestamp, qualità GOOD/STALE/ERROR, overflow e perdite, consegna IRQ e assenza di doppioni.

**Atteso:** Valori, ordine e qualità previsti dal backlog; overflow visibile, memoria limitata e nessun dato vecchio spacciato per fresco.

**Ripristino:** Rimuovere sottoscrizioni e fermare fixture; verificare recupero risorse.

**Dettagli:** [ACCEPTANCE_LOG_BUS.md](ACCEPTANCE_LOG_BUS.md).

### T09 — Righe, alimentazione e protezioni elettriche

**Stato:** DA ESEGUIRE. **Ticket:** PWR-01, SAF-01, SAF-02, SAF-03, SAF-04, ROW-01, ROW-02, ROW-03, ROW-04.

**Occorrente:** Schema/polarità verificati; multimetro, oscilloscopio e carico controllato, alimentazione limitata. Eseguire prima prove senza carico; niente corto improvvisato via sola USB del PC.

**Procedura:** Misurare VCC/GND/Hi-Z, gate P/N e cambio modo; VPORT3,3/5V e veto su stato incompatibile; confrontare corrente100mA; poi allarme/sovracorrente e recupero secondo fixture sicura.

**Atteso:** 5V/0V/flottante secondo assetto; mai P e N accesi insieme; VPORT3,3V misurato;100mA±2mA; isolamento circa1ms dall’allarme e SAF_SHORT_CIRCUIT. LED o Status da soli non provano che i gate abbiano isolato.

**Ripristino:** Hi-Z, VPORT disabilitato, carico scollegato e reset guasto secondo procedura; tracciare fronti elettrici e allarme.

**Dettagli:** [ACCEPTANCE_SAFETY_ROWS.md](ACCEPTANCE_SAFETY_ROWS.md), [SAFETY_ACCEPTANCE_EXAMPLES.md](SAFETY_ACCEPTANCE_EXAMPLES.md).

### T10 — Pin, tensione e autorizzazioni IO

**Stato:** DA ESEGUIRE. **Ticket:** HAL-04, IO-01, IO-02, MEAS-01.

**Occorrente:** Generatore/tensione nota e multimetro; pin ADC e range verificati, gate in Hi-Z.

**Procedura:** Provare input/output ammessi e vietati, riga occupata/in modo errato, perdita proprietario e stop; applicare livelli noti e confrontare tensione pubblicata.

**Atteso:** Nessun accesso non autorizzato;1,65V±30mV nella prova HAL,2V±30mV per IO e1,2V±30mV per misura. Livello digitale corretto; errori senza alterare altre righe.

**Ripristino:** Hi-Z e rimozione sorgente; verificare che stop/disconnect liberi le prenotazioni.

**Dettagli:** [ACCEPTANCE_IO_DEVICES.md](ACCEPTANCE_IO_DEVICES.md), [ACCEPTANCE_SIGNALS.md](ACCEPTANCE_SIGNALS.md).

### T11 — I2C, SPI, UART e dispositivi/driver

**Stato:** DA ESEGUIRE. **Ticket:** HAL-05, IO-03, DEV-01, DEV-02, DEV-03, DRV-01.

**Occorrente:** Sensore Qwiic/TMP102 reale, fixture SPI/UART, analizzatore logico; pin UART da chiarire prima dell’uso con SPI/console.

**Procedura:** Provare lettura sensore100volte, transazioni async e tempo di ritorno, indirizzo senza ACK, timeout/retry/disconnessione e riconnessione. Caricare driver bytecode con topologia corrispondente; osservare temperatura in Flow.

**Atteso:** Identificativo atteso sull’indirizzo originale; HAL_NO_ACK sul non presente; ritorno<50µs;100letture plausibili e temperatura a intervallo previsto; recovery senza loop incontrollati. INA interno vivo non prova il bus/sensore esterno.

**Ripristino:** Stop dispositivi, scollegare fixture, rilasciare bus; bloccare prove UART finché mappa/polarità non sono confermate.

**Dettagli:** [BENCH_BUS.md](BENCH_BUS.md), [FLOW_CLI.md](FLOW_CLI.md), [ACCEPTANCE_IO_DEVICES.md](ACCEPTANCE_IO_DEVICES.md).

### T12 — Impulsi e protocollo a un filo

**Stato:** DA ESEGUIRE. **Ticket:** HAL-06, IO-04.

**Occorrente:** Oscilloscopio/analizzatore e sensore1-wire reale compatibile.

**Procedura:** Inviare sequenza nota, leggere risposta1-wire e dati; provare timeout, canali saturi, rifiuto risorse e riuso dopo stop.

**Atteso:** 10impulsi a1kHz nel caso originale; presenza bassa60–240µs e dati validi. Conservare16descrittori,256TX/512RX e pool34304B: nessuna riduzione per far passare il banco.

**Ripristino:** Stop e rilascio canali; verificare nuovo invio/ricezione e margini memoria.

**Dettagli:** [ACCEPTANCE_IO_DEVICES.md](ACCEPTANCE_IO_DEVICES.md), [RMT_MEMORY_2026-12-16.md](RMT_MEMORY_2026-12-16.md).

### T13 — PWM, frequenza, fronti e riferimento

**Stato:** DA ESEGUIRE. **Ticket:** HAL-07, GEN-01, GEN-02, MEAS-02.

**Occorrente:** Oscilloscopio, generatore e filtro/multimetro; variante e percorso fisico del riferimento verificati.

**Procedura:** Provare PWM1kHz/50%,1MHz, cattura1kHz per10ms e riferimento filtrato; generazione10kHz/30%, misura frequenza1kHz. Richieste su funzionalità assenti devono fallire in modo esplicito.

**Atteso:** 1kHz±0,1%,200±2fronti, filtro1650mV±50mV,10kHz/30% misurati; GEN-01 richiede1V±50mV su riga4 dove il percorso è montato. Senza matrice/opamp quel percorso non è qualificabile come disponibile.

**Ripristino:** Disabilitare generatori, rilasciare righe e scollegare sorgenti.

**Dettagli:** [BENCH_DIAGNOSTICS.md](BENCH_DIAGNOSTICS.md), [ACCEPTANCE_SIGNALS.md](ACCEPTANCE_SIGNALS.md).

### T14 — Interrupt e gestione del sovraccarico

**Stato:** DA ESEGUIRE. **Ticket:** HAL-12, BUS-04.

**Occorrente:** Generatore fronti e oscilloscopio; pin/cablaggio di prova confermati.

**Procedura:** irq2 con evento singolo; misurare1000fronti e durata ISR. Dopo il comando, burst100kHz/1ms senza lettore, irq_stats, poi drenaggio senza nuovi impulsi.

**Atteso:** Evento network0x0012 con ora; persi>0 e64conservati; durata massimaISR<5µs misurata. Scollegare notifiche non equivale a deregistrare il GPIO IRQ.

**Ripristino:** Fermare generatore; se necessario riavviare per rimuovere registrazione IRQ, poi controllare stato.

**Dettagli:** [BENCH_DIAGNOSTICS.md](BENCH_DIAGNOSTICS.md).

### T15 — Acquisizione digitale/analogica e trigger

**Stato:** DA ESEGUIRE. **Ticket:** MEAS-03.

**Occorrente:** Sorgente1,2V, onda1kHz, oscilloscopio/analizzatore; ingressi isolati e firmware completo Flow.

**Procedura:** Provare walking-one16righe, acquisizione digitale1MS/s e analogica10kS/s su ADC1, trigger/pretrigger e trasferimento; annullamento/stop/disconnect, trigger assente, consumer lento e cache-pause in sessione diagnostica dedicata.

**Atteso:** Campioni e timestamp coerenti, rate/tensione misurati, nessun buco dichiarato successo; file solo dopo validazione completa. ADC analogico continuo supporta una rigaADC1(0..9); ADC2 non supportato deve rispondere errore previsto. Conservare262144campioni/512KiB.

**Ripristino:** Verificare DMA realmente fermo prima di riavviare una cattura; risorse liberate, righe Hi-Z.

**Dettagli:** [FLOW_CLI.md](FLOW_CLI.md), [SAMPLING_VALIDATION.md](../platform/esp32s3/SAMPLING_VALIDATION.md).

### T16 — LED e indicazioni di stato

**Stato:** PARZIALE: indicazioni e progresso OTA osservati; colori/budget/CPU aperti. **Ticket:** HAL-13, LED-01, LED-02.

**Occorrente:** Scheda e osservazione visiva; multimetro/amperometro per budget corrente.

**Procedura:** Provare16rossi, arcobaleno10s, colori di riga/modalità, errore/recovery e progresso OTA; tutti bianchi con tetto10%, misurando corrente.

**Atteso:** 16LEDcorretti, niente tremolio; carico<5% richiesto dalla rigaHAL-13/2 da misurare. Blu/progresso OTA osservati dall’utente, ma non chiudono tutta la funzione né il budget corrente.

**Ripristino:** Ripristinare luminosità e modalità iniziali; nessun carico LED permanente aggiunto.

**Dettagli:** [ACCEPTANCE_SAFETY_ROWS.md](ACCEPTANCE_SAFETY_ROWS.md), [OTA_BOARD_GUIDE.md](OTA_BOARD_GUIDE.md).

### T17 — Log, scatola nera e registrazione segnali

**Stato:** PARZIALE: archivio/integrità osservati; [1792record su tre segnali in60s reali](RECORDER60_USB_2026-12-18.md),contatore600valori consecutivi. [Buffer circolare/cursori/riuso100Hz verificati](RECORDER_RING_USB_2026-12-18.md); stress1kHz fallito e temporizzazione100Hz oltre1ms. Restano rollover32bit,leak,interruzioni e matrice guasti. [Prove precedenti](PROGRAM_USB_2026-12-18.md). **Ticket:** LOG-01, LOG-02, LOG-03, LOG-04.

**Occorrente:** Sola USB per log/archivio; sorgente segnale per registratore. Backup archivi.

**Procedura:** Leggere/scaricare archivio e hash; impostare livelli e filtri; registrare60s reali e rileggere dati; provare buffer pieno, stop, disconnessione e crash controllato in sessione dedicata.

**Atteso:** Integrità e ordine, nessuna perdita silenziosa, quote rispettate e dati recuperabili. Archivio515 del caso watchdog intenzionale è riferimento storico; ogni nuova generazione va spiegata, non cancellata.

**Ripristino:** Fermare recorder, ripristinare livelli e conservare archivi vecchi/nuovi separati.

**Dettagli:** [ACCEPTANCE_LOG_BUS.md](ACCEPTANCE_LOG_BUS.md), [FW_READBACK_MMAP_2026-12-17.md](FW_READBACK_MMAP_2026-12-17.md).

### T18 — Debug del programma

**Stato:** PARZIALE: Pause, breakpoint semplice, Step LOAD_L0, snapshot paginato, Resume e rifiuto snapshot in esecuzione osservati; restano condizioni/conteggi/limiti breakpoint, Step sulle attese, watch e altri percorsi. [Esiti del18 dicembre](PROGRAM_USB_2026-12-18.md). **Ticket:** DBG-01, DBG-02, DBG-03, DBG-04, DBG-05.

**Occorrente:** Sola USB, programma deterministico senza carichi elettrici.

**Procedura:** Breakpoint normale/condizionale/conteggio/solo-log, step/continue/pause, watchpoint e disconnessione di Flow; controllare effetti reali sulle variabili e sequenza.

**Atteso:** Stop esattamente sul punto atteso, nessuna pausa nei casi solo-log, ripresa corretta e pulizia debug su disconnect. Safety e supervisione restano attive.

**Ripristino:** Rimuovere tutti i breakpoint/watchpoint, stop e verifica delle righe; GDB non sostituisce queste funzioni applicative.

**Dettagli:** [ACCEPTANCE_DEBUG.md](ACCEPTANCE_DEBUG.md).

### T19 — CAN, rete, topologia e dispositivi remoti

**Registro corrente:** [misure manuali e prove fisiche del19dicembre](CAN_BENCH_LOG_2026-12-19.md), con tensioni delle due schede, esiti negativi CAN e prossime acquisizioni. Consultarlo prima di ripetere misure.

**Banco pogo magnetici (precisazione utente19dicembre):** una solaUSB al gateway, alimentazione condivisa fra schede unite e terminazioni automatiche prima/ultima. Mai chiedere dueUSB contemporanee mentre unite. Gestire la remota viaCAN; perUSB individuale concordare prima separazione delle schede. Primo inventario fisico mostra un solo nodo: rete/tunnel non ancora qualificati.

**Stato:** DA ESEGUIRE. **Ticket:** HAL-09, CAN-01, CAN-02, CAN-03, CAN-04, CAN-05, TOP-01, TOP-02, TOP-03, DEV-04, PWR-02.

**Occorrente:** Almeno2schede compatibili, bus CAN cablato e terminato, sensore suA/LEDsuB; strumentazione e alimentazioni per quote corrente.

**Procedura:** 1000frame su bus quieto, cavo assente, identità/collisioni/presenza/perdita; valori senza eco, tunnel Flow, apply/diff/persistenza topologia e comando remoto; esempio temperaturaA→LEDB; ripartizione corrente e perdita nodo.

**Atteso:** Contatori/dati originali, recupero dopo guasti, nessun blocco; quote e limiti misurati. Due processi simulati non provano CAN fisico o alimentazione fra schede.

**Ripristino:** Fermare applicazioni, rilasciare quote, verificare recovery di ogni scheda e cablaggio terminazioni.

**Dettagli:** [BENCH_CAN.md](BENCH_CAN.md), [ACCEPTANCE_CAN.md](ACCEPTANCE_CAN.md), [FLOW_CLI.md](FLOW_CLI.md).

### T20 — Aggiornamento locale e rollback

**Stato:** PROVATE le righe FW-01/1 e FW-02/1 sulla baseline; ulteriori guasti aperti. **Ticket:** FW-01, FW-02.

**Occorrente:** Sola USB, immagine sana confermata/fallback, backup verificato; nessun carico.

**Procedura:** Identità e journal prima; aggiornamento completo con versioni distinguibili,ACK/hash/Begin/End; osservare nuovo avvio, notifica e60s; riavvio caldo e SDK VALID. Solo dopo, fixture avvio bloccato nello slot inattivo, ritorno automatico e FW_BOOT_FAILED; ripristino completo e60s.

**Atteso:** Già provato nel rapporto corrente: End26,78–27,55s<30s, conferma durevole e rollback daTaskWDT. Non prova scadenza guard30s né ogni power-loss. Ogni candidato ottimizzato va ricollaudato; stessa porta USB attraverso reset OTA.

**Ripristino:** Ripristinare completo qualificato, hash effettivo, slot VALID, programma fermo e righe libere; preservare archivio watchdog.

**Dettagli:** [OTA_BOARD_GUIDE.md](OTA_BOARD_GUIDE.md), [FW_READBACK_MMAP_2026-12-17.md](FW_READBACK_MMAP_2026-12-17.md).

### T21 — Aggiornamento remoto via CAN

**Stato:** DA ESEGUIRE. **Ticket:** FW-03, FW-04.

**Occorrente:** Due schede CAN reali, fallback sano e backup per entrambe; prima superare T19/T20.

**Procedura:** Aggiornare destinatario dal master; controllare versione confermata sul destinatario. Provare perdita bus/chunk, immagine corrotta e recupero senza compromettere master né slot sano.

**Atteso:** Nuova versione reale sul destinatario e conferma SDK; nessun successo dedotto dal solo master. FW-04/2 resta aperta: OTA USB non la dimostra.

**Ripristino:** Ripristinare entrambe le immagini qualificate e topologia iniziale.

**Dettagli:** [ACCEPTANCE_FW_RADIO.md](ACCEPTANCE_FW_RADIO.md).

### T22 — Wi-Fi, trasporto Flow e convivenza ADC

**Stato:** DA ESEGUIRE. **Ticket:** RAD-01, RAD-02, RAD-04.

**Occorrente:** AP/rete di test e client Flow; nessun adattatore UART necessario per il trasporto, ma verificare provisioning/configurazione.

**Procedura:** Seguire sonda radio; collegare TCP Flow reale, autenticazione, framing/duplicati, disconnessione e riconnessione; traffico sostenuto con ADC1/ADC2 e supervisione; misurare CPU/RAM prima/durante/dopo disable.

**Atteso:** Stessi risultati applicativi autorizzati di USB, accessi non autenticati/replay rifiutati, recupero e risorse liberate. ADC2/radio secondo limiti reali, errori espliciti; non dichiarare supporto non misurato.

**Ripristino:** Disabilitare radio e rimuovere credenziali solo secondo assetto concordato; nessun segreto nei log pubblici.

**Dettagli:** [RADIO_TCP.md](RADIO_TCP.md), [ACCEPTANCE_FW_RADIO.md](ACCEPTANCE_FW_RADIO.md).

### T23 — Bluetooth, pairing e sicurezza

**Stato:** DA ESEGUIRE. **Ticket:** RAD-01, RAD-03, RAD-04.

**Occorrente:** Client BLE compatibile reale; profilo/configurazione e stato provisioning registrati.

**Procedura:** Scansione, pairing, connessione GATT, Flow, frammentazione/MTU, credenziali errate, replay, disconnessione e riconnessione. Ripetere con Wi-Fi attivo e acquisizione quando supportato.

**Atteso:** Pairing/protezioniSMP/GATT e rifiuto replay osservati sul link reale; latenza/carico/heap misurati e recupero dopo disable. Cifratura persistente/HMAC richiedono prova separata dello stato effettivo; niente scrittura eFuse automatica.

**Ripristino:** Chiudere link, verificare rilascio memoria e ripristinare configurazione; conservare pairing privato.

**Dettagli:** [RADIO_BLE.md](RADIO_BLE.md), [ACCEPTANCE_FW_RADIO.md](ACCEPTANCE_FW_RADIO.md).

### T24 — Stress combinato e durata reale

**Stato:** DA ESEGUIRE. **Ticket:** HLT-01, HLT-02, CTX-01, SCH-04, LOG-04.

**Occorrente:** Assetti fisici delle campagne già superate; massimo carico pubblicizzato, strumenti e fallback.

**Procedura:** Almeno1ora reale con programma, cattura, recorder, traffico USB/CAN/radio e LED secondo capacità; registrare60s reali di segnali. Misurare memoria/stack/CPU/deadline e ripetere start/stop/disconnect per rilevare perdite.

**Atteso:** Nessun reset inatteso, leak progressivo o perdita nascosta; Safety1ms/freschezza3ms e tempi originali misurati sotto carico, watchdog/heartbeat/Flow conservati. La CPU<5% idle è criterio distinto dal carico massimo.

**Ripristino:** Stop ordinato, radio/generatori spenti, righe Hi-Z; confrontare risorse finali con baseline.

**Dettagli:** [ACCEPTANCE_SYSTEM.md](ACCEPTANCE_SYSTEM.md), [IMPLEMENTATION_NOTES.md](../docs/architecture/IMPLEMENTATION_NOTES.md).

### T25 — Variante con matrice e funzioni dipendenti

**Stato:** NON DISPONIBILE sulla scheda attuale; comportamento di assenza osservato. **Ticket:** ROW-03, GEN-01.

**Occorrente:** Seconda scheda con CH446Q e U77 effettivamente montati, schema corretto e strumenti elettrici.

**Procedura:** Verificare rilevamentoU77→capacitàtrue, connessioni e disconnessioni reali, reti e conflitti, isolamento e percorso DAC/opamp/riferimento; poi assenzaU77 sulla variante attuale.

**Atteso:** Scheda senza matrice: avvio normale e funzioni dipendenti non esposte; richieste non supportate rifiutate. Scheda con matrice: continuità/isolamento e riferimento misurati; nessuna chiusura del collaudo matrice sulla scheda attuale.

**Ripristino:** Tutte connessioni aperte e gate isolati; mantenere distinti esiti per variante.

**Dettagli:** [MATRIX_VARIANT.md](MATRIX_VARIANT.md), [ACCEPTANCE_SAFETY_ROWS.md](ACCEPTANCE_SAFETY_ROWS.md).
## Gate trasversali e blocchi espliciti

- **Pin/polarità:** mappa UART/SPI/console sovrapposta e VPORT_SEL da chiarire prima delle prove interessate. Il profilo `bench` attuale usa la console USB; `board` usa USB per Flow. Sono immagini distinte: non sommare contemporaneamente i due protocolli sulla stessa porta.
- **CPU/RAM/realtime:** T04/T24, con carico simultaneo, memoria interna e PSRAM separate, stack per task, allarme→isolamento elettrico e turni misurati. Nessun aumento delle soglie per ottenere esiti positivi.
- **Persistenza/sicurezza:** T07/T22/T23, protezione dei dati e credenziali, stato HMAC/cifratura e assenza di chiavi in chiaro; nessuna modifica irreversibile eFuse/provisioning compresa automaticamente.
- **Rete/radio:** T19/T21/T22/T23; i test PC non provano il mezzo fisico.
- **Durata:** T17/T24, un’ora e60s sono tempo reale, non avanzamenti dell’orologio simulato.
- **CI:** FND-03/2 provata sul run50231936341/d64ead1,153SIM/38POSIX/1demo/board verdi e download/hash/formato reali verificati; la successivaCI50235451600/0f61b16 è anch'essa verde con154SIM(compresoResetFence),38POSIX/1demo/board e nuovi download/hash verificati. Le immaginiCI non sono flashate sulla scheda. [Rapporto](CI_DOWNLOADABLE_ARTIFACTS_2026-12-18.md).
- **PRG-01/2:** contraddizione70KB/64KiB codice/128KiB totali: chiedere decisione, conservando il requisito originale.
- **Variante:** T25 richiede una scheda con matrice; la corretta assenza sulla scheda attuale è un esito distinto.

Per le52righe fisiche originali con Dato/Quando/Atteso immutati usare [checklist originale](COLLAUDO_RIGHE_FISICHE.md). Lo storico precedente del piano, con checkpoint che si contraddicono se letti senza data, è conservato in [archivio](PHYSICAL_ACCEPTANCE_HISTORY_2026-12-17.md); non prevale su questa guida o sulle prove datate.


## Stato operativo successivo,18 dicembre2026

RecuperoUSB concluso:non serve il precedente distacco cavo. Baseline343,
archivio516/Safety50ms conservato;600,320s+60,023s senza debugger superati,
mediaCPUaggregata73,9203%,nessun nuovo guasto nella finestra. CPU<5% ancora
non conforme e diagnosi senza halt proposta,non approvata. Vedere
[prova ordinaria](POST_DEBUG_CONTINUITY_2026-12-18.md) e
[piano CPU](../docs/architecture/PROPOSED_CPU_DIAGNOSTIC_COUNTERS.md).

Checkpoint precedente,ora concluso:provaT17 distinta con50000valori nominali100Hz per riempire il
recorder e controllare cursori/riuso,senza risorse elettriche e senza modifiche
firmware. Un solo clientUSB di banco; non aprire seconda sessione o debugger
finché il controller non termina e il ripristino non è verificato. Il precedente
stress1kHz resta fallito; questa prova funzionale non lo sostituisce e non è
ancora dichiarata superata. Il rapporto finale aggiornerà soltanto gli esiti
realmente verificati,senza chiudere l'intero LOG-04 o modificare criteri.

## Esito successivo T17:buffer e cursori verificati

[Controller100Hz concluso](RECORDER_RING_USB_2026-12-18.md):43690record consecutivi6311..50000,buffer sovrascritto correttamente,cursori/errore futuro/riuso verificati. CleanupEMPTY/Idle1/righelibere/archivio516stabile. Non è più attivo il programma del checkpoint precedente. Fase302..4197µs,41161/43690oltre1ms:criterioRuntime ancora non conforme. Stress1kHz resta fallito; nessun interoLOG04 o ticket fisico chiuso.
