# Una scheda: prove radio e causa del watchdog —23dicembre2026

## Esito corrente

**Collaudo singola scheda non completato:** due casi combinati sono falliti e la loro correzione è ancora da qualificare. Nessun nuovo firmware caricato o sorgente funzionale modificato in questa campagna. Binario0cbf2494ddd55d1f20f37b538cfb8dd22efd51ce1e580d5e74276f1f0079b186, UID0x1c2904c21524, solaUSB nativa, senzaU77/carichi o sorgenti esterne. File e classificazioni puntuali in [manifest](evidence/2026-12-23-single-board-radio/manifest.json).

| Prova fisica | Risultato e limite |
|---|---|
| Identità/ELF/avvio | PASS, boot425 iniziale; le nuove letture confermano stessoELF |
| ADC1 USB, radioOFF | PASS60,018s,59stati e3catture da1000campioni/10kS/s; non accuratezza analogica |
| TCP autenticato con entrambe le radio accese | PASS60,004s,56stati, max dei due heap93,8044%; nessuna cattura in questa prova di controllo |
| ADC1 duranteTCP con entrambe accese | **FALLITO**:0x0301PWR_READING_FAILED, protezione isola e blocca riga2; prima cattura rifiutata0x0401. Non èADC2 e non è dimostrato un esaurimentoRAM |
| Recupero protezione | PASS tramite normaleSYSCALLrecover e controlliSafety, niente sblocco forzato/reset |
| Bluetooth da solo, MacGATT/autenticazione | PASS60,018s,56stati, maxheap93,1684%, boot invariato. Primo tentativo incompleto perché ilPIN non era stato comunicato prima: **non** classificato come difettoMCU; retry dopo comunicazionePIN riuscito |
| Bluetooth conWiFiSTA acceso | **FALLITO due volte**, boot425→426 e426→427;0x0d04watchdog del sottoservizioService, isolamento confermato. Secondo tentativo conPIN disponibile, quindi non attribuito soltanto all'interazione utente |
| Riproduzione diagnostica combinata | Singolo tentativo strumentato, stesso difetto boot427→428; schedulazione osservata come sotto, nonPASSfunzionale |
| ADC2 conWiFi/BLE accesi | PASS circoscritto:10richieste singole tutteERR_OK, nessun reboot; DMAADC2 rifiutataHAL_NOT_SUPPORTEDcome previsto |
| Timer1ms su0cbf | PASS screening60s:33785campioni, extra medio41,1566us, max354us,0anticipi e0oltre+1ms. Thread di calcolo originale attivo, nessuna misuraGPIO/garanziaworst-case |
| Recorder16segnali selezionati, indici0/15 attivi | PASS:50000pubblicazioni,43690record conservati, primoindice6310, ogni rete/valore/timestamp/cursore verificato e suffisso17record identico. Nessuna riduzione della capacità |
| VM/debug/caricamento USB |11casi specifici positivi prima di errore del vecchio helperPython(bytearray). Non suite completa; cleanup ordinario eIdle ripristinati |

## ADC1/ADC2 — controllo richiesto dall'utente

BSP `bsp/backbone/board.c`: riga2=PORT_A2/GPIO10=ADC1canale9. La cattura continua richiede unità1 e configuraADC_UNIT_1/ADC_CONV_SINGLE_UNIT_1. La prova fallita non coinvolgeADC2.

Prova aggiuntiva: riga10=UP3/GPIO17=ADC2canale6, input soltanto, nessuna sorgente di tensione nota. Dieci letture tramite i servizi VM conWiFiSTA eBLE entrambiREADY hanno restituito0. Questo non garantisce disponibilitàADC2 per ogni carico WiFi o precisione sul pin flottante. Il successivo tentativo di catturaDMA è stato correttamente rifiutato0x0f0a, senza forzare l'opzioneSDK.

FontiEspressif5.5.4: [oneshot](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/peripherals/adc_oneshot.html) documenta la condivisioneADC2/WiFi; [continuous](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/peripherals/adc_continuous.html) documenta l'instabilità e il mancato supporto ordinarioADC2DMA suS3. Non attribuire questi limiti all'INA226, che è un sensore esterno sul busI2C interno.

## Motivo del fallimento Bluetooth combinato

Il nome persistentePART_RUNTIME nel record non significa che si sia fermato il programma utente. Health registra il sottoservizioService con lo stesso identificativo e il log0x0d04,arg1=1 segnala il suo heartbeat oltre500ms.

**Priorità effettive della build:** ServiceCore0/priorità2; RuntimeCore1/priorità1; Comm,CAN,System e worker radio applicativi3; Safety5,I2C4. `SBB_RUNTIME_SERVICE_CORE=0`, CORE1_SERVICE_PREEMPT OFF. I valori vengono da manifest e sorgente, non dal nome del gruppo o da vecchie ipotesi.

Una cattura hardware senza patch al binario ha osservato Service **pronto nella ready-list di priorità2**, evento/coda in attesaNULL, ultimo heartbeat rispetto aSystem **501912us** prima. RuntimeCore1 era aggiornato **691us** prima diSystem. La base sana mostrava Service normalmente in attesa della coda, età3945us. L'evidenza sostiene starvation sotto le radio a priorità3; la conferma causale finale richiede un confronto di priorità. Non prova che ogni microsecondo dei501912sia stato inready-list.

Le pause debugger sono43ms all'armamento e47ms sulfault, sotto il guard150ms; due fallimenti precedenti senza debugger escludono che la sola strumentazione abbia creato il sintomo. Il watchpoint si è fermato prima dello store sul campo causa: valore letto0, poi archivio0x0d04/detail1 e isolamento confermato dopo la ripresa. Nessun dump di stack/payload/credenziali, solo metadatiRTOS ePC salvato. Watchpoint rimosso e core ripresi. Non usare questa cattura per attestare precisione dei timer o consumoCPU.

Proposta concreta: [DEC-RADIO-SERVICE-FAIRNESS](../docs/architecture/PROPOSED_RADIO_SERVICE_FAIRNESS_2026-12-23.md): Service2→3 sullo stessoCore0, pari agli altri servizi, ancora sottoSafety/I2C, stack/capacità/watchdog invariati. **Da approvare, non implementata.** Il limitePower/ADC1 resta un secondo caso da riprovare, non dichiarato risolto dalla proposta.

## Errori degli script, separati dai difetti firmware

Il primo recorder chiedeva uno snapshot mentre la VM era in esecuzione: rifiuto corretto, script interrotto e cleanup riuscito. Il secondo armava la registrazione dopoStart, ma Start risponde al termine del trialD16=5s: alcune pubblicazioni erano già avvenute; primoindice194 non è una prova di perdita del recorder. Nella prova finale, attesa iniziale10s, pausa esplicita e contatore0 verificato prima dell'armamento, quindi resume: tutte le50000pubblicazioni e il ring sono coerenti.

Il vecchio helper USB passava bytearray al protobuf nei casi negativi: errore host dopo11casi positivi, non fallimento della verifica sulla scheda. Un tentativo successivo era partito prima di rimuovere quel vecchio test: fallimento di precondizione, nessuna attestazione. Terminati ricezione incompleta e programma con normaliLoadEnd/Stop/Delete; niente reset forzato. Tutti i tentativi originali restano nelle evidenze; nessuno è convertito inPASS.

## Stato per riprendere

**Boot428, contatorecrash2, VMIdle,16righe isolate, radioOFF**, associazione conservata. Archivio generazione27/boot427, causa3332(0x0d04),part1, isolamento confermato,cleanup0. SHA dei17record a44e222ac7dd2b93a9b2365d926aafb27bd024a2e97fc2da9fdc100b57836788. OwnerUSB93, exec35734, resta aperto con keepalive/letture, ultimo comando28 concluso. Nessun altro test accodato e nessun watcher attivo. Non aprire un secondo client; non considerare l'adattatore della camera.

Nessun contatore/archivio/associazione cancellato per promuovere gli esiti, nessuna eFuse/chiave/nuovo flash. Non ripetere alla cieca il caso combinato: al terzo crash è previstaSafe. La normale politica recupera il contatore dopo60s di esecuzioneNORMAL: usarla e documentarla prima di nuovi confronti, senza azzeramento manuale.

Restano: esperimento architetturale approvato e relativo confronto; Power/ADC1 sotto radio; caricamento complesso/verificatore sotto pressione, cattura digitaleDMA con ammissione da studiare, riconnessioni/stress,OTA e collaudi elettrici/periferiche. Le proveOTAnegative/positive e il seguitoUSB sono preparati localmente ma non eseguiti: priorità data alla richiesta dell'utente di capire e risolvere la radio. CAN/matrice richiedono altro hardware. Non chiudereRAD-02/03/04 o dichiarare finiti i test singola scheda.
