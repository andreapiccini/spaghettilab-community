> **Rettifica23dicembre2026:** `TOPIC_MEMORY_USED` è il massimo fra occupazione heap interno e PSRAM. Nel fallimento simultaneo95,65562% il log3331 riporta `arg1=0`: è **RAM interna**, non PSRAM. La precedente attribuzione e la stima13,43KiB PSRAM sotto sono errate e conservate come cronologia. Con pool interno239911B il deficit nominale per la sola soglia è circa1573B, senza margine di carico. Il recupero recorder resta valido, ma non risolve da solo questo limite. Nessuna qualifica radio simultanea da quei risultati.

> Stato successivo: [tabelle PSRAM, firmwareae01/boot422](RAM_TABLES_PSRAM_2026-12-23.md). Il checkpointa866 sotto è storico.

# Recupero RAM radio — 23 dicembre 2026

## Stato di ripresa verificato

SchedaUID0x1c2904c21524 nativaUSB, singola senza carichi. BINa866916498d3ac664bd5c657dff8d2c592632553c568713376c2dc96d089dac3, ELFfbb7dca5414266cc0c5ef2ce47fdff9dc20e9809d3f4476de2b8dc657b74e000. Boot418 dopo un resetdebug mirato per recupero, crashcounter0, Standby/VMferma/16righe isolate, entrambe radioOFF e pairingpreservato. UltimoUSBowner86(exec94243), comando1finalcheck completato; non aprire un secondo client seriale. Riferimento precedente R4protetto7118b94congelato. Nessunpush/tag/merge/eFuse/erase in questa sessione.

Immagine ancora sperimentale: flag defaultOFF RECORDER_INDEX_STORAGE,COMPACT_BOOKKEEPING,SAMPLER_FIFO_PSRAM attivi sulbanco; vecchio recordercompact10B, RegistrybitmapPSRAM, RMTpool, Powerretry, lead32/22funzioniIRAM/pulseidlewait restano attivi. SDKidenticoR4: mallocDEFAULT0, WiFiIRAMoptOFF, NimBLEhostEXTERNAL. ControllerBTinflash rimastoOFF. Osservatoristart privati ancoraON; non usarecacheSDK alla cieca.

## Modifiche approvate e prove

- Recorder9B: selezione1B invece network16bit;43690record e12Bwire invariati. Fisico60s:1195record con3segnali597/299/299, rawvalori/ordine, suffissoesatto e riusoPASS. Harnesscleanup fallito perché ilcrashcounter1preesistente si è azzerato dopo60sNormal comeprevisto damode_manager.c; testoriginaleconservato e followupreadonly conferma boot415/archivioinvariati/counter0. Nessuna riscrittura dell'evidenza fallita.
- MetadatiSubscription32B eCANRate24B+bitmap: capacità/precisione/lockidentici; recuperoteorico2048+2016BPSRAM. Physicalrecorder3s/60record, cursore e riusoPASS. Coldheapmisurato203740BPSRAM contro199516Bfaseprecedente, differenza4224B comprensiva storia/arrotondamenti e non quota causale esatta.
- FIFO8192campioni16KiBPSRAMstartup-owned: copie fuoriguard, prenotazioneconsumer eStop che attende finecopia. Producerunico, nessunnuovotask/stack/bufferDMA, capacità/rate immutati. hal_sampler_read frame1056→1072B (+16B), stackconfig invariata. FisicoADC10kS/s:1000,1000,10000,1000campioni PASS; wrap FIFO e riuso inclusi, non accuratezza elettrica.
- HostASan/UBSan: recorder(inclusa nuova prova16networkIDalti e tutti icursori/wrap),internal_bus,CANbridge3/3PASS. ActualESPsourceconSDKfake:ADC/GPIO PASS con nuova provaFIFOwrap10000campioni eStopduranteletturariservata, completamentounico. Prima buildharness fallita perdoppiSIMsymbol introdottidalnuovoallocator: corretto soltanto stubtest per non tirareSIMHAL; logoriginaleconservato. Sono regressioni host, non proveRF/elettriche.

Contabilitàproposte implementate: recorder+43690BPSRAM, metadati+4064BPSRAM, FIFO-16384BPSRAM/+circa16KiBinterni. Saldo strutturale+31370BPSRAM (30.63KiB) e circa16KiBinterni. Dopo rebootprimaRF: interneordinarie74615B (72.87KiB),PSRAM187352B (182.96KiB),RTC7788Bseparati. Confronti cold/warm non intercambiabili.768KiBbufferutente,512KiBcapture,43690record e64KiBlog nonridotti.

## Problemi ancora aperti: non dichiarare consolidato

Timerfisico1ms60s:34379misure, mediaextra44.0095us,min7us,max20565us;0anticipi,1oltre+1ms. Picco a+5.034745s: possibile attivitàflash/trial è ipotesi, non causa dimostrata. `criterion_passed=false` conservato. Media comparabile ai precedenti43–44us, nessuna conclusione causale sul picco da una sola prova; picchi~21ms erano già documentati storicamente.

WiFi+BLE insieme FALLITO: WiFiSTA pronto, avvioBLE poiUSBtimeout (ancheStop/unsubscribe/Hello senza risposta). ObserverBLE: step1nvsOK e nimble_port_init non tornata, DMAprima22407B,max21504B. Heapmetadata alblocco: interneordinarie599B, PSRAM168380B. Non confondere con vecchioR4ESP_ERR_NO_MEM restituito: qui initnoncompleta e la comunicazione si blocca. Nessunadichiarazione dati simultanei o margine sufficiente. Owner84terminato/porta chiusa; un readonlyowner85fallito; conservati metadati poi un resetdebugmirato con OpenOCDserialspecifico, nessunflash/eFuse. Owner86verifica boot418/VMIdle/radioOFF. Non ripetere entrambe su questa variante prima di nuovo recuperoRAM.

WiFi/BLE dati60s separati eranoPASS sul precedente7118b94, non trasferire quellaqualifica automaticamente ad a866: nuoveprovesingole e sottocarico da ripetere dopo risoluzione. CANmulti-board, digitaledDMA/carico completo e releasev1 restanoaperti.

## Prossimo piano, da confermare

PROPOSED_RAM_TABLES_PSRAM_2026-12-23.md: altre tabelleRegistry/Discovery task-only,15104Bnominali meno puntatori, circa14.7KiBinterni trasferibili aPSRAM. Nessuna implementazione diquestonuovopiano. Preservare lock/metadaticritici interni; inizializzazionetransazionale e startup-owned; verificarelatenze, IRQassenti e preinit. Controllerflash escluso: poco spazioOTA e rischiprestazioni.

Piani/approvazione precedente: docs/architecture/RADIO_RAM_AUDIT_2026-12-23.md. Evidenze pubbliche tools/evidence/2026-12-23-radio-ram-recovery/. Segreti solo in work/v1-radio-home-2026-12-23/private, mai inGit. ComunicazioneClaude CODEX-079; soloCodex carica.
