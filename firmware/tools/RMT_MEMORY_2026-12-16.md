# Recupero RAM RMT — DEC-MEM-RMT-20261216

**Follow-up successivo CPU240/USB30ms approvati:** il firmware completo supera600s/un solo Hello, ExitSafe,60s senza Flow, USB10KiB e nuovo avvio dopo ciclo fisico; lasciato inIdle senza programma e senza matrice. [Prove e limiti correnti](USB_LINK_2026-12-16.md). Le consegne diagnostiche e i blocchi descritti sotto sono checkpoint storici; non chiudono comunque carichi/criteri fisici ancora aperti.

Variante per-riga da 16 KiB approvata esplicitamente dall’utente il 16 dicembre 2026 dopo la spiegazione. [Piano e limiti](../docs/architecture/PROPOSED_RMT_MEMORY.md). Il pool RX condiviso da 24 KiB resta non approvato.

## Modifica

`platform/esp32s3/hal_pulse_esp32s3.c`: i due array privati di ogni PulseJob diventano membri alternativi di una union. Ogni riga mantiene il proprio spazio; nessun pool fra righe. Una riga può eseguire TX oppure RX, come prima. PREPARING, QUEUED, RUNNING, FINISHING e NOTICE continuano a impedire un nuovo lavoro fino al rilascio del backend e alla consegna del completamento.

Restano invariati 16 descrittori, 256 elementi TX, 512 word RX, limiti hardware e ammissione, stack, task, core, priorità, code, timeout, protocolli, formati persistenti e protezioni. Risparmio teorico: 16 × 1024 = 16384 byte. La misura ELF conferma 16384 byte recuperati; l’avvio fisico non è ancora accettato.

## Evidenze attuali

- Nuovo gruppo `pulse_hal`: sette casi compilano il vero backend con SDK e avanzamento task modellati. Passano layout/capacità, snapshot TX massimo e successiva RX massima sulla stessa riga, indipendenza fra righe, coda completamenti piena, cancellazione e cleanup canale/encoder incompleta, timeout/IRQ tardiva e fallimenti di setup/Safety. Non è una prova di tempistica ISR o elettrica.
- Gli stessi casi eseguiti sul sorgente precedente falliscono soltanto sul controllo che i due array occupino lo stesso spazio; gli altri sei casi passano. Il sorgente precedente è conservato nella campagna locale, non reinserito in produzione.
- Confrontati 917 file di codice, configurazione e test fra sorgente di consegna e workspace di verifica, senza differenze; escluso soltanto il metadato di provenienza generato `.dsdl-inputs`.
- Suite normale completa: 149/149 gruppi superati, 397.48 secondi; ASan/UBSan: 149/149, 533.62 secondi. Suite nativa normale: 38/38 gruppi superati, 201.11 secondi. Suite nativa ASan/UBSan: 38/38, 202.94 secondi. Non attribuire a questa modifica gli esiti delle campagne precedenti.

[Evidenze software e revisione del sorgente](evidence/2026-12-16-rmt-memory/review.json).

## Prossimi controlli e criteri aperti

Suite software complete superate. Compilano board, bench, demo e usb_echo con ESP-IDF 5.5.4; controlli IRAM Alert/sampler su board/demo, checksum e hash interni delle quattro immagini e trasferimento dell’immagine board effettiva in SIM normale/sanitizzata superati. Il simbolo jobs RMT nel board ELF passa da 50688 a 34304 byte: recupero esatto di 16384 byte. Restano avvio fisico e letture heap/stack. Sulla scheda disponibile sono collegati solo USB e nessun carico/sensore: le prove elettriche RMT, crossbar, misura e RF restano aperte. Non cancellare NVS/calibrazione o contatori di riavvio per nascondere il problema. Se il risparmio è insufficiente, registrare il risultato e fermarsi prima di modificare altre risorse.

## Tentativo sulla scheda e recupero pendente

Scritta e verificata soltanto l’applicazione a 0x20000: immagine board di 1438480 byte, SHA256 `3d7c7fca22322602a1e4ef06a2f51b9385a57d0f628b4a5fa62a08b51a4485d4`. NVS, calibrazione, partizioni, OTA data ed eFuse non toccate da questa scrittura.

Il controllo preliminare aveva rilevato bootloader non identici fra i profili, pur avendo sdkconfig, partizioni e OTA data identici. La sequenza shell è proseguita al flash applicativo dopo l’asserzione fallita: errore di orchestrazione registrato, senza attribuire la mancata risposta a quella differenza. L’ulteriore tentativo di allineare il bootloader board non è riuscito a connettersi e non ha scritto il bootloader. I passaggi dipendenti successivi sono verificati separatamente.

Flow non risponde al primo Hello, sia con linee di controllo disattivate sia con client standard. Caricatore seriale con default_reset/usb_reset non riceve dati e JTAG fallisce leggendo il descrittore USB. Serve scollegare USB per cinque secondi e ricollegare; richiesto all’utente. Non affermare che Runtime ora parta, che il firmware sia stabile, che il problema sia ancora mancanza di RAM o che il bootloader sia la causa: occorre recuperare accesso e misurare.

Al termine di quel tentativo l’ultima applicazione scritta era board, non usb_echo; il successivo ripristino è descritto sotto. [Evidenza e limiti del tentativo](evidence/2026-12-16-rmt-memory/physical-attempt.json). Nessun nuovo criterio fisico è chiuso. Se emergesse la necessità di un’altra modifica alle risorse, fermarsi e richiedere un nuovo piano.

## Esito successivo al ricollegamento USB

Il riavvio fisico richiesto all’utente ha recuperato JTAG. L’immagine invariata crea tutti e cinque i contesti, compreso Runtime sul core1 con stack richiesto16384 byte. Letture pure dei metadati SDK: RAM interna/8bit libera totale19235 byte su più heap, blocco massimo7780 byte (include RTC), PSRAM libera105412 byte. È uno snapshot, non margine certificato sotto tutti i carichi né misura di stack high-water.

Il primo Hello veniva perso perché testo di avvio USB rimasto in coda precedeva il pacchetto Info: cattura grezza conservata localmente. Leggendo attivamente quei byte prima della richiesta, senza cambiare parser o timeout, Info risponde: hardware noto, matrice assente, riferimento bufferizzato assente; stato Safe per i riavvii precedenti, programma fermo e tutte le righe libere. Nessuna cancellazione dei contatori o ExitSafe è stata eseguita.

La prova successiva senza debugger registra31 campioni in circa60 secondi, ma richiede nuovi Hello dopo quattro perdite di sessione. I contatori e la generazione della scatola nera cambiano: sono veri riavvii, non soltanto disconnessioni USB. Il flusso grezzo contiene il messaggio SDK «system (CPU 0)» fra i task che non alimentano il watchdog. Non dichiarare questa prova stabile. Le ipotesi relative al monitor SOF USB non sono dimostrate come causa dei reset.

Il tentativo di fermarsi direttamente sul watchdog non riproduce il guasto mentre il debugger è collegato. È stato quindi arrestato manualmente: il relativo snapshot non è una cattura del watchdog. Mostra System registrato al watchdog con priorità2 e stato health non in arresto, ma non distingue da solo blocco e starvation. Non aumentare priorità, code o scadenze senza un piano approvato.

## Consegna della scheda

Ripristinati e verificati via JTAG bootloader e applicazione usb_echo; NVS, calibrazione, partizioni, OTA data ed eFuse preservati. La prima verifica inviava erroneamente10KiB in un unico burst a una diagnostica stop-and-wait con capacità256: si è fermata correttamente dopo256 byte, esito conservato. Dopo reset, la prova corretta a blocchi64 byte conferma10240 byte identici entro5 secondi, in0.15934 secondi, seguiti da5 secondi senza dati inattesi. [Prova di consegna](evidence/2026-12-16-rmt-memory/restored-echo.json).

**Stato corrente:** recupero RAM implementato e verificato; Runtime ora creato. Avvio completo e continuità non accettati per il watchdog System. Installata la diagnostica usb_echo, non il firmware completo. La diagnosi della causa deve continuare; nessun ulteriore cambiamento architetturale è autorizzato dalla conferma del solo piano memoria.

Nota sulla persistenza: «preservati» significa che il programmatore non ha cancellato o sovrascritto NVS/calibrazione; il firmware aggiorna normalmente contatori di avvio e cronologia diagnostica durante le prove. Non si attesta identità byte-per-byte della NVS prima/dopo.

## Diagnosi successiva OPEN-10

La [CI del sorgente3a77605](https://github.com/andreapiccini/spaghettilab-community/actions/runs/49823071818) è superata:149/149 cooperativi,38/38 nativi e1/1 watchdog demo, job board ESP-IDF5.5.4 e3 casi di trasferimento dell’immagine effettiva. Non sono presenti artefatti scaricabili; FND-03/2 resta aperto. L’immagine CI ha SHA diverso dalla build fisica locale: non confonderle.

Due arresti reali sul primo ingresso in task_wdt_isr mostrano System READY a priorità2. Al primo il suo battito è vecchio di circa1s; al secondo è preemptato nel controllo salute prima del feed, nonostante abbia già aggiornato il battito. Il primo comando tentato per congelare il watchdog non esiste nel tool; il target è rimasto fermo sul vero ISR ed è stato recuperato senza reset. La lettura Python non è supportata da questo GDB: i TCB sono stati poi letti con indirizzi RAM verificati e comandi supportati, qualificando i simboli statici per file. I tentativi falliti sono conservati e non spacciati per prove riuscite.

Nello snapshot a28.4s, idle core0 circa0.022%, System circa0.165%, Safety più bus_i2c0 circa76.3% del tempo contabilizzato. I contatori comprendono ISR attribuite al task interrotto: dimostrano saturazione, non il costo esclusivo di ogni funzione. [Dati e limiti](evidence/2026-12-16-system-wdt/system-starvation.json).

La CPU configurata è160MHz. Il [piano DEC-CPU-240-20261216](../docs/architecture/PROPOSED_CPU_CLOCK.md) propone una prova a240MHz con le stesse priorità/core/scadenze/protezioni; è NON APPROVATO e NON IMPLEMENTATO. Non sono stati modificati firmware o SDK durante la diagnosi.

Dopo l’ulteriore cattura, ripristinata nuovamente usb_echo160MHz e chiuso OpenOCD:10240 byte identici in0.16037s entro5s, poi5s senza dati inattesi. [Ultima consegna verificata](evidence/2026-12-16-system-wdt/delivery-echo.json).
