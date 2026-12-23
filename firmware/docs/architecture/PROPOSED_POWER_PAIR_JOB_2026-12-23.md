# DEC-POWER-PAIR-JOB-20261223 — coppia INA226 nello stesso lavoro I²C

Stato: **approvata da Andrea23 dicembre 2026**, risposta «approvo i cambi per risolvere» dopo il piano specifico della coppia I²C. Implementazione sperimentale in corso; nessuna adozione senza confronto fisico. Raccordo PWR-01, SAF-01/04, HAL-01/02/05, RAD-02/03/04 e CTX-01. Letture: hal_bus.h, power.c, hal_bus_esp32s3.c, round_safety in contexts.c, safety_supervisor.c; test power/bus/safety/capture.

## Problema dimostrato e limite dell'attribuzione

Sul candidato e9f2c15b, boot429, il cambio Service2→3 permette due prove GATT con Wi-Fi attivo da60 s senza reset; ADC1+TCP+entrambe60 s passa. Dieci lettureADC2 passano ma una successiva verifica rivela riga10LOCKED. Non promuovere quel caso intero dal solo observed_pass. Log safety_trip0xf008/code0x0301: lettura INA226 non valida. Un breakpoint hardware readonly all'ingresso failure mostra chiamante power_on_completion:226, cioè il ramo **tempo coppia oltre PAIR_MAX_US=3000**; phaseCURRENT, pending0, configured1, failures0 prima dell'incremento. Nessuna riga/VM attiva nella cattura diagnostica: problema riproducibile anche senza ADC2. Non è un erroreSDKADC2 dimostrato, né un errore I²C/NACK dimostrato.

Tra le due letture ci sono due richieste separate, ritorni al taskSafety e altri lavori del bus. Il punto che consuma i3 ms non è stato ulteriormente separato fra attesaIRQ, SDK, bus e scheduling: non attribuire tutto alle code. La proposta elimina un passaggio software e l'interleaving tra le due letture; potrebbe non bastare contro preemption prolungata, da verificare prima di adottarla.

Debugger:20,22ms all'armamento,12,73 ms dopo il fault, breakpoint poi rimosso/core ripresi. Non benchmark. Il fault preso è successivo all'armamento e il ramo è verificato; la misura non quantifica il jitter naturale. reading.status è enum16bit: il campo32bit catturato include padding, usare solo i16bit bassi (0), non2182021120 come errore reale. Nessuna modifica firmware/chiavi/SDKcalls o bypass.

## Cambiamento proposto

Aggiungere un'operazioneHAL asincrona limitata a **due trasferimenti I²C consecutivi allo stesso indirizzo**, ammessa sulla coda/worker già esistenti: nessun nuovo task, core, priorità o coda. Non usare autoincrementi di registri non verificati: due normali TX/RX SDK, registri INA226 2 e4. Il worker non preleva un altro lavoro fra i due trasferimenti. Nessun blocco nel taskSafety o Runtime.

Descrittori, buffer e metadati temporali restano di proprietàPower e sono prestati fino all'unico completamento correlato, mantenuto sotto pressione della coda. Una prima lettura fallita termina il lavoro senza pubblicare dati parziali. Nessun retry nascosto, cancellazione o riuso anticipato. Trasferimenti/probe esistenti mantengono contratto e FIFO; il lavoro coppia occupa un solo posto, capacità4invariata. Solo busI²C; altri bus rifiutano questa API.

Il worker rileva timestamp di inizio prima della prima lettura e fine dopo la seconda: l'intervallo include entrambe le chiamateSDK e le preemption intermedie. **Conservare limite3000 µs**: coppia oltre limite resta errore, non pubblicabile. Power conserva timestamp fisici fino a ricezione del completamento; non spacciare la ricezione tardiva come misura nuova. reading_started diventa l'inizio effettivo della coppia, timestamp_us la sua fine. Restano controllo freschezza150 ms, refresh successivo al cambio tensione, verifica entro10 ms, due fallimenti/retry già approvati,10 Hz e isolamento automatico. Configurazione/calibrazione INA226 e conversione numerica invariate.

File previsti: hal/bus/include/hal_bus.h; backendESP32S3 eSIM; middleware/power/power.c e test pertinenti. Nuovo flag sperimentale default OFF per confronto: il profilo ordinario conserva il percorso attuale. Nessun formato persistente, wireFlow, capacitàADC/VM, sicurezza o chiave cambia. Nessuna migrazione; flagOFF/binarioe9ripristina il riferimento.

## Budget e rischi

Tetto aggiuntivo:64 B staticiPower,256Bheap complessivo massimo per maggiorazione dei descrittori delle code bus già previste,128Bstack per funzione coinvolta. Nessuna nuova riservaDMA/PSRAM/IRAM, nessun buffer acquisizione ridotto. Verificare linker, sizeof e watermark reali prima del flash. Se il tetto non basta, fermarsi e rivedere il piano. I2Cworker restaCore 0/prio4, Safety5.

Rischi: un lavoro coppia tiene il bus per due trasferimenti anziché uno; in erroreSDK ogni trasferimento conserva timeout50 ms, primo errore termina senza avviare il secondo. Non promettere latenza universale3 ms: il risultato viene scartato se troppo lento; Safety mantiene precedenza e fail-safe. Rivedere ritardo massimo dei gate/isolamento e tutte le durate di prestito, inizializzazione parziale, coda piena e completamento tardivo. Non allargare soglie per promuovere la prova.

Alternative: aumentare3 ms o150 ms maschera il problema e non è proposto; altri cambi di priorità/core ampliano il rischio timer; leggere ancora separatamente conserva il passaggio da eliminare. Se l'operazione coppia non migliora, scartarla e misurare il sottotratto restante, senza modificarne il contratto alla cieca.

## Verifica e ripristino

Congelaree9, una build/caricamento candidato. Controlli minimi prima e dopo: identità/immagine, righe isolate, radio spente, boot/crash/archivio.60 s fisici ADC1+TCP+entrambe e dieci misureADC2 con entrambe; rifiutoADC2DMA resta corretto. **Verificare state==0 e last_error==0 dopo Stop/Delete**, non solo mode0. Osservare assenza nuovi safety_trip oltre all'assenza reset. Radio GATT con Wi-Fi60 s, PIN comunicato prima; timer1 ms60 s e RAM con margine sotto95%. Conservare fallimenti e nessuna promozione integrale da uno screening.

Dopo beneficio: testbus/power/safety/capture inclusi errori prima/seconda lettura, coppia>3 ms, consegna tardiva senza falsa freschezza, refresh not_before, queuefull/retention, limiti/calibrazione e timestamp. Nessun debughalt durante i benchmark. Ripristinoe9 se regressione o nessun beneficio; normale recuperoSAF-04 solo se condizioni autorizzate soddisfatte. LED-OTA-01 resta successivo alla chiusura del punto radio/ADC. Nessunmain/tag/release/eFuse/erase.

## Esito screening implementazione approvata

Candidata5a666,boot430: ADC1+TCP+due radio60 s,ADC2dieciletture/rifiutoDMA con16 righe pulite,timer33502attese/mediaextra43,094µs,max563µs eBLE+WiFi60 s positivi.32 B statici,+16Bpayload per coda creata, massimo64B per4bus;0IRAM,catena bus+96B.7gruppi nativiON e7OFF passati;ASan/UBSan bloccati anche su mainvuoto separato, non verificati. Nonqualifica integrale odefaultadottato; [rapporto](../../tools/RADIO_SERVICE_POWER_PAIR_2026-12-23.md).
