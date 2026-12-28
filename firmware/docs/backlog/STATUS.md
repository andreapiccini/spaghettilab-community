> **Timer28dicembre:** [stato e prove](../../tools/TIMER_WIFI_AND_OUTLIERS_2026-12-28.md), obiettivo utente medio/max sotto10µs ancora aperto. Wi-Fi ripristinato senza modifica firmware; nuovi confini Meter non adottati. Non riapre né estende la checklist fissa.

Aggiornamento timer/Wi-Fi28 dicembre: [ripresa ed esiti R50](../../tools/TIMER_RESUME_2026-12-28.md). Target10µs ancora aperto; nessuna promozione produzione.

> Nuova esigenza pianificata: [FW-TIM-US-01 — delayMicroseconds](DELAY_MICROSECONDS.md), obiettivo massimo 100 ns di errore su 1 µs, fattibilità da verificare. Separata dal timer corrente e dalla checklist USB/rete fissa; nessuna implementazione o prestazione già dichiarata.

> **Timing100µs ancora aperto.** Correzione locale con0B RAM/IRAM aggiunti: due minuti fisici,70276attese,extra27,526µs medio,max283µs,2,235%oltre100µs. Nessuna soglia/frequenza/capacità cambiata; criterio tutte≤100µs ancora aperto. [Diagnosi e confronti](../../tools/TIMER_CLOCK_CAUSE_2026-12-25.md).

> **Ultimo confronto publish:** cinque varianti fisiche da60s scartate, nessuna nuova modifica di produzione. Riferimento1bb4 conservato; obiettivo extra100us ancora aperto. [Esiti e ripresa](../../tools/PUBLISH_CONTINUATION_TRIALS_2026-12-25.md).

> **Follow-up100µs: APERTO, consolidamento completato.** [Ticket circoscritto](TIMER_100US_FOLLOWUP.md), [prove](../../tools/TIMER_100US_FOLLOWUP_2026-12-25.md).1bb4 confermato37,254µsmedio/max322;24Bstatici, getterepoch/hintProgramManager, esperimenti ulteriori scartati. Qualifica20/20 storica separata e CANinpausa.

> **Stato corrente — qualifica USB/rete chiusa20/20:** candidato `06263594…` consolidato, Bluetoothdati e ora continua superati; ultimo boot 533, nessunprogramma,16righeisolate,radioOFF. Preset `v1-candidate` allineata ai flag realmente provati. [Rapporto finale](../../tools/SINGLE_BOARD_FIXED_QUALIFICATION_2026-12-25.md). I NEXT sottostanti sono cronologia e non riaprono il perimetro fisso. Nessun tagV1 o qualifica elettrica/cluster implicita.

> **Qualifica a singola scheda USB/rete:** [checklist unica di 20 righe](../../tools/SINGLE_BOARD_USB_NETWORK_CHECKLIST.md), 19 PASS e SB-20 timer ancora bloccante. Non altera i 106 ticket/256 criteri né li dichiara tutti qualificati.

> **Aggiornamento DEC-VM-BUS-RETRY:** piano approvato, quattro varianti e confronti fisici da60s completati,15controlli fisici bus e6gruppi host passati. Nessuna variante adottata: R4 media44,258µs contro41,397µs del riferimento; due finestre da un minuto senza extra>1ms non eliminano la possibilità di picchi rari. Sonda R3: IRQ puntuale,1164µs fino aREADY, task Runtime/faseRegistry; causa esclusiva ancora da attribuire. Codice ripristinato e patch conservata. Scheda R19/boot529/crash0,16righe isolate,nessun programma,radioOFF,USBchiusa. [Rapporto e ripresa](../../tools/VM_BUS_RETRY_2026-12-25.md).

> **Diagnosi picchi timer:** [risultati](../../tools/TIMER_OUTLIER_DIAG_2026-12-25.md), [piano da approvare](../architecture/PROPOSED_VM_BUS_RETRY_2026-12-25.md). Misurata attesa bus nella VM durante controlloqualità System/Core0; tentativi compatibili senza beneficio, scartati. R19ripristinato/boot522/crash0/Idle,USBchiusa. TIM-01/TIM-02 ancoraaperti; nessuna chiusura generale o modifica funzionale adottata.

> **Collaudi R19 aggiuntivi:** [rapporto aggiornato](../../tools/SINGLE_BOARD_R19_FOLLOWUP_2026-12-25.md): GATT, debug/sessioni, VM07 e persistenza su due spegnimenti positivi; overflow eventi verificato per ordine/scarto/timeout. Picchi timer e criteri non osservati restano aperti. Finale boot512/crash0/Idle/16isolate/radioOFF; USB chiusa. Nessuna chiusura indistinta dei106ticket/256criteri.

> **Checkpoint 25 dicembre:** [stato e ripresa](../../tools/RESUME_2026-12-25.md), [prove](../../tools/DIGITAL_CAPTURE_2026-12-25.md). Profilo `v1-candidate`, Wi-Fi priorità 3, PSRAM 80 MHz e hint Runtime righe. Prevale sui NEXT storici; leggere i criteri temporali e di riconnessione ancora aperti. Nessun tag/release e nessuna chiusura indistinta dei criteri originali.

> **Esito USB/rete:** [rapporto finale](../../tools/USB_NETWORK_QUALIFICATION_2026-12-24.md). Recorder1ora/VM17/segnali15/debug11/impostazioni17/rollover timestamp/recupero/persistenzaPASS nei casi documentati. **Terzo ciclo radio+ADC FALLITO**, PWR_READING_FAILED: FW-RAD-FRESH-01 aperto, nessuna correzione applicata. Finaleboot461/crash0/Idle/16isolate/radioOFF; owner112chiuso. Leggere questo checkpoint prima degli stati storici sotto.

> **Campagna USB/rete successiva:** [stato e risultati](../../tools/USB_NETWORK_QUALIFICATION_2026-12-24.md). Recorder3600s, VM, segnali, debug, impostazioni, cicli radio e persistenza: leggere gli esiti effettivi nel rapporto; nessun PASS anticipato o nuova chiusura integrale dei ticket. Prevale sui riferimenti agli owner precedenti per questa campagna.

> **Bluetooth aggiornato:** [GATT+Wi-Fi+ADC sul firmware d241](../../tools/BLE_ADC_AFTER_I2C_2026-12-24.md) PASS60s,3×15000campioni,Power0failure/0retry,boot457/crash0,16isolate/radioOFF,owner107chiuso. [Collaudi singola scheda ancora aperti](../../tools/SINGLE_BOARD_REMAINING_2026-12-24.md). Questo esito supera il precedente setupBluetoothfallito;non chiude tutte lefunzioni.

> **Esito qualificaPower:** [rapporto finale](../../tools/I2C_PAIR_URGENT_HOUR_2026-12-24.md):SUPERATA per questo carico,3604.6s/719catture;Power[0, 0],guardiaTrue,rollbackFalse. Owner106porta chiusa; questo esito prevale sullo statoIN CORSO storico sotto.

> **Checkpoint I2C aggiornato:** [ripresa24dicembre](../../tools/RESUME_2026-12-24.md) e [misure](../../tools/I2C_STAGE_DIAGNOSIS_2026-12-24.md). Correzione circoscritta d2419a10,provebrevi Powerzero/timer/TCP positive; ora IN CORSO,non PASS; GATTda riprovare conMacsbloccato. Prevale sui checkpoint storici sotto.

> **Esito ora I2C6:** [rapporto finale](../../tools/INTERNAL_I2C_HOUR_2026-12-24.md): NON SUPERATA / INCOMPLETA, nessuna adozione della priorità6, 456.4s/92catture. GuardiaTrue,rollbacknecessarioTrue; owner105chiuso. Questo esito prevale sullo statoIN CORSO sotto.

> **PrioritàI2C6 approvata:** [screening e ora in corso](../../tools/INTERNAL_I2C_PRIORITY_2026-12-24.md). F3c7/boot449,119catture/60s senzaSafety_trip;11errori singoli recuperati. Timer47,394usmedio eTCP/GATT+ADC60s positivi. Nessuna soglia/altro task modificati. Ora IN CORSO, nessunPASS anticipato; owner105, non usare vecchi checkpoint come stato attuale.

> **DiagnosiPower corrente:** [misure e stato](../../tools/POWER_FAULT_DIAGNOSIS_2026-12-24.md). Timeoutcoppia3373us, una failure precedente, dato141254us ancora fresco; riprodotto67catture/33,5s. Diagnostica568cf installata, normaleRecovery/guard448-crash0/16isolate/radioOFF. Correzionepriorità4→6 proposta ma NONimplementata; richiede conferma delpiano. Nessuna soglia allargata né nuovaqualificaoraPASS.

> **Qualifiche aggiuntive24dicembre:** [esiti singola scheda](../../tools/SINGLE_BOARD_FOLLOWUP_2026-12-24.md). 286catture/60s,3cancel, confini245984/245985/max262144,3riconnessioni logiche,VM+due radio60s,ADC2 eprogramma60104B positivi su4b09. OTA non valida rifiutata conHAL_IO invece delcodice atteso: [contratto da chiarire](OTA_INVALID_IMAGE_DIAGNOSTICS.md); ripristino normaleOTA eSDKPASS. Finale447/crash0/Idle/16isolate/radioOFF, owner102chiuso13. Restano qualifiche prolungate, grafo complesso/pressione e banco esterno; non tutti i256criteri chiusi. Prevale sui checkpoint storici sotto.

> **Checkpoint digitale24dicembre:** [4b09 e provePSRAM](../../tools/DIGITAL_PSRAM_2026-12-24.md). Due radioREADY+TCP+3×15000campioni a10k/100k/1MHz60sPASS, minimi conservativi11443B interni/111652BPSRAM; nessun nuovo pool, slot8/8. Fallback262000/1MHz conradioOFF,ADC/digitale,timer eOTAuscitaPASS. Ultimo443/crash0/VMferma/16isolate/radioOFF, owner101chiuso21. FlagdefaultOFF e restantiqualifiche aperte; autorizzata la prosecuzione autonoma su singola scheda. Prevale sulle proposte/stati storici sotto.

> **Indagine digitale/PSRAM24dicembre:** [piano proposto](../architecture/PROPOSED_DIGITAL_CAPTURE_PSRAM_WORKSPACE_2026-12-24.md). GDMA esterno supportato sulS3; proposta di prestito di una coda disgiunta dell’arena cattura512KiB già allocata, evitando un nuovo pool32KiB. Massimo pubblico/fallback, FIFO, frequenze e soglia95% da conservare. Impatto su ownership/APIHAL: **da approvare, non implementato/non provato**. Un solo collegamentoFlow accettato dall’utente.

> **Follow-up 24 dicembre:** [Bluetooth GATT + ADC con Wi-Fi acceso](../../tools/BLE_ADC_COEXISTENCE_2026-12-24.md) PASS60s,3×15000campioni, minimi conservativi10511B interni/125004BPSRAM. Non trafficoTCP/GATT simultaneo: controlloFlowunico. [Simultaneità e DMA digitale](RADIO_SIMULTANEOUS_DATA.md) aperti, piano da approvare; nessun codice modificato. USBvecchiohandle fallito, riapertura senzareset recupera437/crash0/archivio invariato; radioOFF,16isolate,owner98chiuso2.

> **Checkpoint 24 dicembre:** [cache Flow e RAM radio/ADC](../../tools/FLOW_REPLY_CACHE_RAM_2026-12-24.md). Recuperati 4992 B interni, cache in PSRAM verificata e 8/8 slot persistenti. Immagine 682e installata; TCP + BLE READY + tre catture ADC da 15000 campioni/60s PASS, minimi conservativi 9403 B interni/115144 B PSRAM. Timer medio extra 43,997 µs, massimo 342 µs; OTA in uscita PASS. Ultimo boot 437/crash0, radio OFF/VM ferma/16 righe isolate; owner95 chiuso13. Flag default OFF, screening e non qualifica v1. Prevale sui checkpoint storici sotto.

> **Checkpoint di pausa23dicembre:** [LED e RAM misurata](../../tools/LED_OTA_RAM_2026-12-23.md). Installato52eb/ultimo boot433, LED confermati senza lampi, radio+ADC15000×3 PASS, minimo ordinario conservativo5159B/PSRAM120116B. CacheFlow682e compila e39test nativi passano ma **non caricata/non adottata**: pausa utente prima dei test fisici. Owner93chiuso58, niente lavoro in background; nonmain/tag/release. Prevale sui NEXT storici.

> **Checkpoint corrente23dicembre:** [Service/radio e coppiaINA226](../../tools/RADIO_SERVICE_POWER_PAIR_2026-12-23.md). Candidata5a666,boot430/crash0: TCP+ADC1+due radio60s,ADC2oneshot/rifiutoDMA con cleanup completo,BLE+WiFi60s e timer60s passati. PairV/I mantiene3ms/freschezza150ms; defaultOFF. ASan/UBSan bloccati anche su mainvuoto, non qualificati. LED: nuovo piano da approvare; nessunmain/tag/release. Prevale sui checkpoint storici sotto.

> Aggiunta richiesta23dicembre: [LED-OTA-01](OTA_LED_PROGRESS.md), barra blu stabile con passo successivo pulsante; da implementare **dopo Bluetooth/ADC**, non ancora modificata.

> **Nuova campagna singola scheda23dicembre:** [esiti e causa radio](../../tools/SINGLE_BOARD_RADIO_2026-12-23.md). Timer/recorder/TCP/BLE singolo e10lettureADC2 positivi; ADC1+radio eGATTconWiFi falliti. DiagnosiServiceCore0/prio2 pronto ma oltre500ms; proposta2→3 da approvare. Boardboot428/crash2,radioOFF,owner93aperto. Questo stato prevale sul checkpoint precedente.

> Nuovo requisito futuro23dicembre: [FW-PROF-01..04 — profili risorse progetto](RESOURCE_PROFILES.md), gemelli di Flow F77/FLOW-PROF-01..03. Senza radio/Wi-Fi/BLE/entrambi e budget riutilizzabili da VM/periferiche. Supporto parziale verificato staticamente; contratti/architettura da approvare, nessun codice implementato.

> **Checkpoint finale23dicembre:** [radio/RAM](../../tools/RADIO_FLOW_FRAMES_2026-12-23.md), [ripresa](../../tools/RESUME_2026-12-23.md). Immagine0cbf/boot424, radioOFF. Frame PSRAM:9504B interni recuperati; due radio READY60s PASS, max heap93,7073%. Non ancora traffico/acquisizioni simultanei o qualifica completa. Corretto il vecchio95,66%: pool interno, non PSRAM.

> **Rettifica23dicembre2026:** `TOPIC_MEMORY_USED` è il massimo fra occupazione heap interno e PSRAM. Nel fallimento simultaneo95,65562% il log3331 riporta `arg1=0`: è **RAM interna**, non PSRAM. La precedente attribuzione e la stima13,43KiB PSRAM sotto sono errate e conservate come cronologia. Con pool interno239911B il deficit nominale per la sola soglia è circa1573B, senza margine di carico. Il recupero recorder resta valido, ma non risolve da solo questo limite. Nessuna qualifica radio simultanea da quei risultati.

> Checkpoint23dicembre aggiornato: [tabelle PSRAM e prove](../../tools/RAM_TABLES_PSRAM_2026-12-23.md). Firmwareae01/boot422, radioOFF. Recuperati15096B interni; entrambi avviano ma sogliaPSRAM95.66% impedisce qualifica simultanea. Timer34399attese,media40.15us,max351us. Prevale sulle cronologie precedenti.

> Checkpoint23dicembre: [RAM/radio](../../tools/RADIO_RAM_RECOVERY_2026-12-23.md). Recuperi a capacità invariata implementati; radioinsieme ancora FALLITA per esaurimento interno, timer media44us con1picco20.6ms. Nessuna accettazione integrale/tagchiuso.

> Ultimo checkpoint funzionale22dicembre: [stato e ripresa](../../tools/FUNCTIONAL_USB_2026-12-22.md).36controlli specificipositivi, USBnonrispondentedoporeset/Delete;owner81chiuso, recuperofisicorichiesto. Nessun nuovo flash/tag.

> Aggiornamento RAM/CPU del 22 dicembre: [checkpoint corrente](RAM_CPU_CONSOLIDATION_2026-12-22.md). Prevale sui checkpoint storici sotto: timer/VM07/32/ADC superati, finale7adc installato; CPU sotto carico e qualifica v1 restano aperte.

# Stato corrente dei ticket

## Checkpoint finale22dicembre — riferimento410a ripristinato, boot383

**Stato verificato:** BIN410a7e7ec7536b3fcd3ded87710dc7f83989fbe08f1dfffac12e87436a21c59a,
SDKconfermato, boot383,10s guardiareadonly completata; Idle/programma rimosso,
16righe isolate, INFO, crashcounter0, archivio23/364 invariato. Nessun debugger
attivo. USBsession78 unicoowner, ultimo comando74completo; prossimo75 solo dopo
ricontrollo stato. Nessun altro dispositivo toccato. Nessunpush/main/tag/CI nuova.

Il migliore timing resta69914attese1ms in2×60s,extra medio38,975513µs,
max722µs,0anticipi/oltre+1ms,3640oltre100µs. Valorestorico della stessa immagine,
non rimisurato nella guardiafinale. Picco21ms delprecedente7036 ancoraaperto.

Diagnosi12fasi1kHz:1012,5giri/s, Registry253µs trascorsi, CPUstrumentata95,26%
Core1. Bsolo fa79,49% e17,4µs, maconobserverOFF peggiora iltimer:16B63,07µs
(2oltre+1ms),32B47,64µs (5oltre+1ms). **B NONselezionato, ripristinatoOFF**.
Il CPU79,49 vale solo16B strumentato, NONil410a corrente oidle. Tempi perfase
includono lock/IRQ/checkpoint, non CPU pura. Tretest Registry/commands/remote
ASan/UBSan passati; CANmulti/periferiche e tutte lefunzioni nonqualificati.

RequisitoFlow F75/FLOW-TIME-01 registrato nelvault e in
`docs/backlog/FLOW_TIMER_QUALITY.md`: visibilità extra, stima/misura/garanzia,
validità eunità; nessunavviso autorizza degradofunzioni o nuove tolleranze.
Prossimeipotesi annotate, nonimplementate: debuginattivo senza scansioni,
attese variabili come secondadiagnosi distinta, attribuzione picchi e RAM/DMA.
Nessun servizio attivo diradato. Non avviare campagne o caricare immagini alla
cieca. **CacheSDKmutable contiene9795/32B scartato**: nonflasharla; usareproof
congelata410a o ricompilare esplicitamente profilo corretto. Piani e dati in
 tools/TIMING_RESULTS_2026-12-22.md e tools/evidence/2026-12-22-registry-empty-recheck.
Questo checkpoint prevale sulle cronologie precedenti.


## Requisito aggiuntivo Flow —22dicembre2026

[FLOW-TIME-01: qualità dei timer](FLOW_TIMER_QUALITY.md) registrato su richiesta
dell'utente, anche nel vaultFlow06_backlog e comeF75 nelcatalogo. Contratto da
concordare; non implementato e non modifica i106ticket/256criteri originali.
Il requisito impone visibilità dei ritardi, non autorizza a degradare funzioni.


## Checkpoint autonomo — USB da recuperare, 22 dicembre

La variante operand-cache ef5ea4/ELF334129 è compilata e supera14gruppi ASan/UBSan,
2nativi,2default piùwatchpointsOFF. +256Bstatici,+24Btesto,0IRAM/frame; defaultOFF.
Non adottata: upload77,94s poiHelloUSBtimeout,SDKbootnonconfermato; nessuntestfisico
eseguito sul candidato. DebugUSB selettivo autorizzatoLIBUSB_ERROR_IO,nessunhalt/
reset; una riapertura seriale autorizzata ancoraHello timeout. Portechiuse,nessun
altroflash. **Immagine corrente non verificata**: e10/boot341 è l'ultimo riferimento
confermato PRIMA dell'upload; ora candidato o rollback da identificare.
Al rientro scollegare/ricollegareUSB; prima UID/status/boot/archivio/hashreadonly,
poi riprendere prove60s o ripristinoesattoe10. Nessun altro dispositivo toccato.

Watchpoints:prima3/4gruppiaggiuntivi,stesso errore con cacheOFF; il driverSIM non
eseguiva il nuovoCONTEXT_SERVICE e scattava correttamente il watchdog. Cattura
pulita,falliva nuova registrazione dopoHello. Corretto SOLOil driver del test,
eseguevero worker;14/14poi passati,nessun prodotto/protezione modificato.
[Prove operand cache e recuperoUSB](../../tools/evidence/2026-12-22-r2-operand-cache/README.md).
La prova sostenuta precedente e10resta26566attese,media+173,24µs,max+885µs,
zero anticipi/oltre+1ms;obiettivo100µsancoraaperto. Nessuntag/main/criteriochiuso.


## Stato aggiornato — 22 dicembre, boot341

Riferimento sperimentale corrente **e10acd / ELFe3564f**, confermato dal SDK,
programma fermo,16righe isolate,INFO e archivio22/boot311 conservati. USB mantenuta
in sessione71. I valori/OTA «in corso» sotto sono cronologia, superati da questo stato.
OrdinaryIRQ15b6 e polling-only f219 **scartati**: picchi concorrenti rispettivamente
8105 e8059µs aggiuntivi. Polling da solo riproduce il peggioramento; causa fisica
non dimostrata. Flag entrambiOFF nel riferimento, nessuna adozione.
Prova sostenuta aggiuntiva e10:26566attese1ms in60s, media+173,24µs,max+885µs,
zero anticipi/oltre+1ms.21256oltre100µs: obiettivo più stretto ancora aperto.
Nessun reset/drop/countercrash nuovo; cleanup completo. Metodo distinto dai
conteggi fissi precedenti; nessuna garanzia universale o criterio originale chiuso.
Nessunmain/tag/nuovaCI. Vedere tools/evidence/2026-12-22-r2-sustained-delay,
2026-12-22-r2-ordinary-irq-preempt e2026-12-22-r2-instruction-irq-poll-only.


Aggiornamento 22 dicembre: riferimento sperimentale Vport Comm hint e10acd,
SDKboot337 dopo reset e due60s /4500campioni senza anticipi o oltre+1ms.
Compute+5%circa controcc2f,singolo mediana188/184µs,VM07originale600/600,
32/32contesti,risorseMCU5928B e prefissi verificati. Non è garanzia sotto100µs
o collaudo elettrico Vport. Indice e IRAM scartati per nuovi picchi; fonte e dati
conservati. Consolidamento default152/160,ottoTCP negati poi8/8 passati;
10gruppi R2 ASan/UBSan e2nativi sul nuovo hint passati. Prossimo piano ordinary
IRQ preempt scritto prima del codice,non implementato al checkpoint. DefaultOFF,
nessunmain/tag/nuovaCI o criteriooriginale chiuso. Vedere
[stato timing](TIMING_CONSOLIDATION.md).

Aggiornamento21dicembre2026:sonda publish approvata e provata,6ASanUBSan/3nativi/3OFF eSDKON/OFF passati,164Bstrutture/BSS+160B,testo+1272B,zeroIRAM. Worst1511µs:1201RowManager/310checkpoint,1001µs acquisizione mutex da+62a+1063 nella stessa finestra;Ready+1399/VM+112. Nessuna publish sovrapposta,le sue fasi NON quantificate. Detentore/CPUesclusiva non identificati. Nuova sonda proprietario/rilascio proposta,non approvata. Riferimento25d53/SDKboot292,60s+funzionali/INFO/righeisolate,archivio invariato eUSBchiusa. Nessun criteriooriginale/main/tag o nuova CI chiuso. [Prove](../../tools/evidence/2026-12-21-r2-publish-cost/README.md) · [Piano](../architecture/PROPOSED_R2_ROW_LOCK_OWNER_TRACE_2026-12-21.md).

Aggiornamento21dicembre2026:continuazioneR2 provata fisicamente8/16,entrambe escluse. Q8concorrente5/1000+8/200+0/50oltre+1ms,VM07originale30/600,max1299µs. Q16singolo1/1000,max1644µs,concorrente4/1000+4/200+0/50;VM07originale0/600,max698µs.4gruppi ASan/UBSan perquantum,2OFF eSDK/audit passati,0Bstatici/stack/IRAM,+28Btesto. Riferimento25d53 identificato boot289,conferma dedotta da rebootconrollbackSDK,notifica non ricevuta;60s+funzionali/INFO/righeisolate,archivio invariato eUSBchiusa. RecuperoUSB intermittente registrato separatamente. Nuova sonda publish proposta,non approvata. Nessun criteriooriginale/tag o nuova CI chiuso. [Prove](../../tools/evidence/2026-12-21-r2-continuation/README.md) · [Piano](../architecture/PROPOSED_R2_PUBLISH_COST_TRACE_2026-12-21.md).

Aggiornamento21dicembre2026: TIMING-R2-CONT-01 approvato («si!»),implementato/defaultOFF;4gruppi ASan/UBSan,2OFF,SDKON/OFF e audit passati,0Bstatici/stack/IRAM,+28Btesto controQ8. ON13e328f0 trasferito,Hello postriavvio timeout,confermaSDK non osservata;seconda sola lettura fallita,USBchiusa. Immagine corrente da identificare,25d53 NON ripristinata dopo upload. Richiesto ricollegamentoUSB5s;prove fisiche60s/VM07/32contesti/watermark e ripristino restano da fare. Nessuna nuova precisione,criterio/tag o CI attestati. [Stato e ripresa](../../tools/evidence/2026-12-21-r2-continuation/README.md).

Aggiornamento21dicembre2026: finestra critica R2 approvata e verificata (256B statici,zero nuova IRAM);929µs extra,526 nel frammento di altro contesto,396 syscall annidate,maxpublish289µs. Q8 già previsto dal piano passa relativo0/1250oltre+1ms ma fallisce VM07originale432/600,max2479µs; Q16control0/600,max684µs. Q8 escluso. Nuova continuazione prioritaria proposta,non approvata/implementata. Riferimento25d53 esatto/SDKboot278,60s+funzionali e USBchiusa. Nessun criterio originale/tag o nuova CI chiuso. [Prove](../../tools/evidence/2026-12-21-r2-critical-window/README.md) · [Confronto](../../tools/evidence/2026-12-21-r2-quantum8/README.md) · [Piano](../architecture/PROPOSED_R2_DEADLINE_CONTINUATION_2026-12-21.md).


Aggiornamento21dicembre2026: sonda syscallR2 esplicitamente approvata e implementata/defaultOFF. ON/OFFSDK,audit64Bstatici/256BIRAMfisica,4gruppiASan/UBSan+2pthread+2OFF passati. Due catture18s con1000recordvalidi ciascuna,causa inconclusiva: fuori syscallIRQ,timerPT0 nonmarcatoarmato,Ready→VM887/989µs; nessuna modifica scheduling o criteriochiuso. Nuova finestracritica proposta da approvare. Riferimento esatto25d53/SDKboot273,60s+funzionali/INFO/righeisolate e USBchiusa. [Prove](../../tools/evidence/2026-12-21-r2-syscall-context/README.md).


Aggiornamento21dicembre2026: workerR2 4KiB approvato e avviato; falso watchdog atomico corretto(stamp prima dell’ora),uscitaSafe esplicita,archivio conservato.60s core1/core0 e32contesti fisici riusciti,stackworker3188/3172B liberi. Timing concorrente ancora fallito:3superamenti sucore1,1sucore0(max+1271µs sul1ms),nessun anticipo; nessuna adozione. Sonda syscall proposta da approvare; ipotesi active/pending ritirata senza flash. Riferimento esatto25d53/SDKboot270,60s+funzionali/INFO/righeisolate e USBchiusa verificati. [Prove](../../tools/evidence/2026-12-21-runtime-r2-worker4k/README.md).

Aggiornamento21dicembre2026: backlog aggiuntivo FLOW-REC-01..09 per riconnessione Flow/configurazione/artefatto attivo/manifesto versionato/descrittori/ripresa osservazioni/associazione progetto e download opzionali. Verificato supportoInfo/Boards/TopologyDiff/Status e limiti del codice7ddf4ee; GET piano applicato e manifesto non presenti nei percorsi esaminati. FonteFlow copiata conprovenienza; nessuna implementazione o nuovo contratto approvato.106ticket/256criteri originali invariati; lavoroR2 prosegue separatamente. [Ticket](FLOW_RECONNECTION.md).

Aggiornamento21dicembre2026: DEC-RUNTIME-EXECUTOR-WORKER-R2 approvata esplicitamente «Si approva procedi.». Primo incremento implementato/defaultOFF, non ancora caricato: risveglio diretto/IRQ,frammenti e budgetD10/debug,worker privato con supervisione,telemetria copiata,guardia modalità coerente.12gruppiASan/UBSan+debugbudget,12OFFnormali e2pthread mirati passati; gateMCUfinali e tempi fisici pendenti. Nessuna migrazione completa dei servizi o criterio chiuso. [Stato](../../docs/architecture/RUNTIME_R2_IMPLEMENTATION.md).

Aggiornamento21dicembre2026: utente chiarisce10%nonlimitefisso,considera1%=10µs su1ms e autorizza valutare lavoro di sistema sulcore0 se migliora. PropostaDEC-RUNTIME-EXECUTOR-WORKER-R2 pronta da confermare:VM unica core1/workerprivato,completamenti correlati,nuovoarbitraggio,protezioni conservate,budgetstatico4KiB/heap12KiB sperimentali e prove60s. Nessuna implementazione/migrazione o precisione attestata. Riferimento25d53boot237/USBchiusa invariato. [Piano](../../docs/architecture/PROPOSED_RUNTIME_EXECUTOR_WORKER_R2_2026-12-21.md).

Aggiornamento21dicembre2026: nuovo bersaglio richiesto10%su1ms=100µs,senzaanticipi(1000–1100µs). Non ottenuto/garantito:mediane attuali221–277µs,oltreoutlier. Registrato percorso di progettazione con ownershipVM unica,servizi preservati e scelta tra manutenzione a passi e worker dopo attribuzione. Nessuna nuova implementazione/politica autorizzata dal solo obiettivo,sonda/pianoR2 da confermare. Requisiti originali invariati;25d53 confermato boot237/USBchiusa. [Progetto](../../docs/architecture/DEADLINE_100US_DESIGN_TARGET.md).

Aggiornamento21dicembre2026: Burst16screenboot234(3/1000,1/200,0/50oltre+1ms) migliora64/8 ma non risolve il concorrente. Singolo1000passa; VM07originale600/600max767µs su16boot236. Diagnosi1196µs Ready→VM,attribuzione ulteriore aperta. Riferimento25d53 esatto ripristinato/SDKboot237,60s+funzionali/StopDelete/16righeisolate/INFO;sessione34eUSBchiuse. Sondaammissione proposta NONapprovata. Tutti defaultOFF,nessun criterio originale chiuso. [Prove](../../tools/evidence/2026-12-21-deadline-burst/README.md).

Aggiornamento21dicembre2026: Burst64 b1d98b39 confermato boot229,60s fisici: singolo1000/1000 entro+1ms(max877µs), concorrente fallito15/1000,19/200,1/50oltre+1ms. Nessun anticipo; lifecycle/isolamento/livelli ripristinati. Burst16 build8f9bfd88 valida, upload interrotto al chunk1744 per perditaUSB prima di conferma; nessuna misura16. Sessione31/porta chiuse; recuperoUSB richiesto,25d53NONripristinata. Tutti defaultOFF,nessun criterio originale chiuso. [Prove](../../tools/evidence/2026-12-21-deadline-burst/README.md).

Aggiornamento21dicembre2026: dff642ddboot224,snapshotrigheapprovato:singolo1ms1000OFF+1000ONpassati(max981/859µs),VM07originale600/600entro±1ms,max968µs. Tre attese1/10/100+calcolo FALLITE29/1000,26/200,1/50,max1652/1574/1025µs;PauseResumeStopDeletepassati. SondaReady→VM1246µs. Burst7crediti approvato e implementato defaultOFF,candidato corretto b1d98b39 NON caricato:HelloUSBtimeoutprimaBegin,nessunchunk. Prima catena stack+80B invalidata,helperinline+16Bentro64,limiti/SDKinvariati. Solo preflightsoftware/SDK,nessuna nuova provaMCUBurst;ultimo dff224,25d53NONripristinata a fine sessione,sessione29/portachiuse,ricollegamento5s richiesto. Nessun criterio originale chiuso. [Prove](../../tools/evidence/2026-12-21-row-admission/README.md),[ripresa](../../tools/RESUME_2026-12-20.md).

Aggiornamento21dicembre2026: specializzazione localeVM diR1 defaultOFF,051ef91fboot216:37050,70iter/s,+9,13%controR1B,ancora−14,63%contro25d53; nonCPU per-core. Scadenza assoluta relativa nota4/1000riprese oltre1ms,max+1411µs; lettura prima del syscall in anticipo ma tratto successivo non osservato,causa aperta.9gruppi normaliON+9ASan/UBSanON passati.25d53 ripristinata/confermata boot217,60s+funzionali,USB/sessione28chiuse. SondaDEC-DEADLINE-OUTLIER-TRACE-20261221 proposta,NON approvata/implementata. Nessun criterio originale chiuso. [Prove](../../tools/evidence/2026-12-21-deadline-vm-specialized/README.md).

21dicembre: R1 timer/core1+punti sicuri approvata/implementata/provata,defaultOFF.1000campioni per richiesta/condizione; carico mediana261µs per1µs,1329µs perwait_ms1. Outlierwait_us1000=2283µs,calcolo−21,77%;nessuna garanzia generale1ms. VM07breve100/100entro±1ms,max750µs,non600. Priorità utente ora1ms,µs futuri; nessuna tolleranza allargata/criterio chiuso.25d53 ripristinata boot210,60s+funzionali passati,USB chiusa. [Prove](../../tools/evidence/2026-12-21-deadline-r1/README.md).

21dicembre: utente richiede gestore unico timer/scadenze. AnalisiC1: separareVM e manutenzione richiede nuovi contratti concorrenti. Preparata varianteR1 con GPTimerCore1 e precedenza a punti sicuri,Runtime unico proprietario; da confermare perché differisce dalla separazione discussa. Nessun codice operativo/test fisico nuovo;25d53 resta ultimo riferimento verificato. [Piano](../architecture/PROPOSED_DEADLINE_TIMER_PRIORITY_R1_2026-12-21.md).

21dicembre: diagnostica post-scheduler conclusa suB,stesso boot204/60sOFF+60sON;29finestre/2813giri senza perdite,costo incrementale−0,6718% lavoro utile. Righe118µs/registro77/programma71/misure70 dopo scheduler:tempi trascorsi,nonCPU esclusiva.1ms aperto,errori per-taskCPU conservati.25d53 ripristinata/confermata boot205,60s+funzionali passati,USB chiusa. Nessun criterio originale chiuso. [Prove](../../tools/evidence/2026-12-21-post-scheduler-results/README.md).

21dicembre: dopo conferma ricollegamento, Flow ancoraHello timeout; JTAG fallisce descrittoreUSB, ROM chip_id con richiesta usb_reset non riceve dati. Nessuna nuova misura o scrittura flash/eFuse. Stato non identificato,ripristino25d53 pendente,porte chiuse; richiestiLED e collegamentoUSB. [Esiti](../../tools/evidence/2026-12-20-post-scheduler-profile/recovery-2026-12-21.json).

DEC-VM-POST-SCHEDULER-PROFILE approvata, build+OTA diagnostica confermate;384B statici/6700B testo,SDK/IRAM/frame passati. Confronto incompleto per errore lettoreMac corretto e successivo timeoutUSB; porta chiusa,ricollegamento richiesto. Diagnostica ancora installata,ripristino25d53 da fare. Nessun nuovo criterio chiuso. [Checkpoint](../../tools/evidence/2026-12-20-post-scheduler-profile/README.md).

DEC-VM-REGISTRY-EMPTY-TIMING conclusa: banco+7,44% lavoro utile, VM07 1/100oltre,max1116µs; ordinario solo registro+2,84%,14/100oltre,max1431µs. Requisito1ms invariato/non superato. Esperimenti archiviati, sorgenti operativi ripristinati;25d53 confermata boot196,60s+funzionali passati,USB chiusa. Nessun criterio originale chiuso. [Prove](../../tools/evidence/2026-12-20-vm-registry-results/README.md). Diagnosi post-scheduler proposta, non approvata.

DEC-VM-REGISTRY-EMPTY-TIMING approvata: candidato1c00c8f3 preparato,9gruppi normali+9sanitizzati eSDK/IRAM/config/budget passati;8B aggiuntivi/96B complessivi,frame registro invariati. NON CARICATO:HelloUSB e unica verifica read-only falliti prima di azioni, porta chiusa; ricollegamento richiesto. Codice ordinario ripristinato, candidato/test archiviati. Nessun beneficio o criterio originale attestato. [Checkpoint](../../tools/evidence/2026-12-20-vm-registry-preflight/README.md).

DEC-VM-WAKE-LATENCY-DIAG approvata/conclusa: stessa immagine/boot,60sOFF+60sON; costo osservazione−1,8391% lavoro utile,+0,6452puntiCPUaggregata.59intervalli validi,56deadline già passate prima della coda; coda6–39µs,manutenzione precedente175–717µs. Sonda/R2 archiviata e codice operativo ripristinato; restano decoder eIDlog append-only.25d53 ripristinata/confermata,boot190; nessuna tolleranza o criterio originale modificato. [Prove](../../tools/evidence/2026-12-20-vm-wake-diag/README.md) · [Nuovo esperimento registro da approvare](../architecture/PROPOSED_VM_REGISTRY_EMPTY_TIMING_2026-12-20.md).

DEC-VM-TIMED-WAKE-R2 approvata e provata:100/100entro1ms,max954µs; poi9/600oltre,max1308µs sullo stesso programma. Calcolo utile−19,38%; non promossa, codice ordinario e25d53 ripristinati. Diagnosi bytecode: ritardo prevalentemente precedente al primo time_now; anche timer-only sul riferimento7/100oltre,max1787µs. Nessuna tolleranza o criterio originale modificato. [Prove](../../tools/evidence/2026-12-20-vm-timed-r2/README.md) · [Diagnostica mirata da approvare](../architecture/PROPOSED_VM_WAKE_LATENCY_DIAGNOSTIC_2026-12-20.md).

DEC-VM-TIMED-WAKE approvata e R1 provata:100/100ordinati ma1oltre±1000µs,max1005µs; calcolo utile−45,71% sul riferimentoOFF fresco. Non promossa: codice ordinario e25d53 ripristinati; nessuna tolleranza introdotta. [Prove](../../tools/evidence/2026-12-20-vm-timed-r1/README.md) · [R2 da approvare](../architecture/PROPOSED_VM_TIMED_WAKE_R2_2026-12-20.md).

Collaudi v1:157gruppi normali/157ASanUBSan+38nativi per profilo e quattroSDKPerformanceOFF completati;CI50669698419 riuscita su0010634.25d53OFF caricato e confermato,60sCPUaggregata30,1613%,programma reale10s e cleanup superati. Risorse4728/5120B,stackworker1456B liberi. VM-07 NON SUPERATO:100valori ordinati ma16fuori±1ms/max1551µs; ancheSDKdefault51fuori/max1976µs. CorrezioneDEC-VM-TIMED-WAKE-20261220 proposta, non approvata/implementata. Nessun criterio originale chiuso o tag creato. [Piano](../architecture/PROPOSED_VM_TIMED_WAKE_2026-12-20.md) · [Evidenze](../../tools/evidence/2026-12-20-v1-checkpoint/README.md).

Pausa20dicembre richiesta dall’utente prima del consolidamento/caricamentoOFF. Sulla scheda resta Performance-O2 progetto/SDKDebugOg protetto con sondeON, hash2ed072fb4b16; USB rilasciata e nessun job attivo. ScreeningON Core0 44,2849→38,9548%, Core1 27,7926→25,1614%, lavoro utile+21,3515%.157gruppi normaliO2 passati (8di rete ripetuti con accesso loopback sugli stessi eseguibili); ASan/UBSan interrotta, native complete/quattroSDK/OFF/CI da fare. Nessun criterio originale chiuso. [Ripresa](../../tools/RESUME_2026-12-20.md).

Core 1 R2 mantenuta nel banco vuoto: prodotto senza diagnostica 35,6452% aggregato contro il riferimento fresco 41,8710%, −6,2258 punti. Misura separata con diagnostica: Core 0 45,5497→43,1526%, Core 1 38,1095→27,4858%. Passati 156 gruppi per profilo normale/sanitizzato, 38 scenari nativi per profilo, comandi fisici FREE/cattura invalida e 8 casi decoder. Due prove native obsolete adeguate alla revisione 10 Hz; fallimenti e diagnosi conservati. RAM statica totale invariata, tutte le sei sonde disattivate e porta rilasciata. [Rapporto](../../tools/CORE1_IDLE_HINT_BOARD_2026-12-20.md). Nessun criterio originale chiuso; CPU <5%, rete, applicativi e collaudi fisici restano aperti.

Core1 integrazioneR1 scartata: OFFcandidato42,2903% aggregato controOFF2716fresco41,8710%, stato sicuro e ripristino confermati; nessuna regressione nuova dichiarata dopo fallimento consumo. R2 esplicitamente approvata e in compilazione: suggerimento Runtime invalidato da eventi, massimo8B nuovi e attesa2ms invariata. [Rapporto](../../tools/CORE1_IDLE_INTEGRATION_R1_REJECTED_2026-12-20.md). Nessun criterio originale chiuso.

Aggiornamento Core1R4:60s+60s fisici stesso binario/boot153: Core0 46,0690→43,6781%, Core1 37,3032→27,3595%, giri505,01→334,84/s con attesa1000→2000µs effettiva. Filtro consumo passato, solo banco vuoto: nessuna attesa2ms produttiva selezionata senza audit pending/deadline. OFF2716 ripristinato con conferma avvio, Idle/16righe isolate e porta libera; nessun nuovo benchmark OFF. [Rapporto](../../tools/CORE1_IDLE_WAIT_BOARD_2026-12-19.md). Nessun criterio originale chiuso.

Aggiornamento Core1 attese19dicembre2026: conteggio fisico originale99,6228% timeout (29584) e112wake. Tentativo R3 non entra nei2ms per guard su stopped inizializzato0 anche senza programmi; validatore ferma la prova, nessun beneficio attestato. R4 corretto compilato/audit passato ma non caricato: USB read-only in timeout, recupero fisico richiesto. [Rapporto](../../tools/CORE1_IDLE_WAIT_BOARD_2026-12-19.md). Nessun criterio originale chiuso.

Aggiornamento19dicembre2026: Core1 FlowEpoch e RegistryIdle scartati dopo confronti fisici60+60s nello stesso binario/boot. Registry Core0 46,2753→46,2444%, Core1 37,0953→36,2317%, giri501,20→772,34/s; beneficio sotto il filtro predefinito. Nessuna modifica Core1 selezionata, logiche ripristinate; ID F08D/F08E riservati. Timeout OTA conservato, successiva conferma avvio osservata. Prodotto OFF2716 ripristinato con conferma avvio, Idle/16righe isolate e USB libera; nessun nuovo benchmark OFF. [Rapporto](../../tools/CORE1_REGISTRY_IDLE_REJECTED_2026-12-19.md). Nessun criterio originale chiuso.

GiroCore1: sonda delle12fasi qualificata nello stesso boot (+0,0844/+0,1982punti), circa501giri/s. Maschere tabelle remote scartate: giri713/s eCore1+1,1095punti, benché ilregistro passi248→126µs/giro. Sorgente ripristinato; ritornoOTA alla sonda non confermato, USB in timeout anche in sola lettura, richiesto ricollegamento prima di altri flash.160MHz eclock adattivo registrati come task futuri rinviati. Nessun criterio originale chiuso. [Sonda](../../tools/CORE1_PHASE_BOARD_2026-12-19.md) · [Tentativo e recupero](../../tools/CORE1_REMOTE_EMPTY_REJECTED_2026-12-19.md).

GiroComm/CAN: Core0ON52,71→44,13%,Core1ON37,97→36,01%; driveridle eprimo tentativoCore1 scartati. Conferma ordinariaOFF2716e7ea CPUaggregata44,7419→41,9677%, RAMstatica invariata,13gruppi normali/13sanitizzati+6concorrenti passati. Nessuna chiusura di criteri originali, readbackSDK/rete/worstcase/nuovaCI aperti. [Rapporto](../../tools/CPU_PASS_BOARD_2026-12-19.md).

GuardiaTunnel vuoto approvata e mantenuta dopo provaOFF: CPUaggregata45,97→44,74%, memoria/frame invariati, regressioniTunnel/Flow+threadssanitizzati passate. USBrecuperata, nuovaOTA37bc confermata; nessuna nuova attestazione percoreOFF o criterio originale chiuso. [Rapporto](../../tools/CORE0_TUNNEL_OFF_BOARD_2026-12-19.md).

CLOCK-PEER-DIRTY scartato: Core0−0,95punti e media−0,32 sotto il filtro; RXOFF3c601cb1 ripristinato e confermato, tre filefunzionali revertiti. UltimaCPUaggregata qualificata della variante mantenuta45,97%; nessuna nuova attestazione percoreOFF o criterio originale chiuso. [Rapporto](../../tools/CORE0_CLOCK_PEER_DIRTY_REJECTED_2026-12-19.md).

RX: confronto stessaimmagine/boot98 Core0 56,64→51,66%, Core1 39,23→38,00%, giriRuntime quasi invariati. Conferma defaultOFF CPUaggregata49,26→45,97%, RAM/frame invariati e regressioni75normali/75sanitizzate+can_threads passate. Variante481261f/OFF3c601cb1 mantenuta sullaB; nessuna qualifica integrale o criterio originale chiuso. [Rapporto](../../tools/CORE0_RX_BOARD_2026-12-19.md).

SondaCAN R3 qualificata nel confronto stessaimmagine/boot93: attiva−ferma−0,0511/−0,0031punti,48B ON/0B OFF e tabellalog originale ripristinata. Tempi trascorsi, non CPU pura. [Rapporto](../../tools/CORE0_PHASE_BOARD_2026-12-19.md). Nuovo riferimento diagnosticoattivo55,8984/38,1264%; nessuna ottimizzazione funzionale o criterio originale chiuso.

SondaCAN R2 respinta: Core0 −2,09punti, Core1 +1,36 oltre il filtro;0aa ripristinato. [Rapporto](../../tools/CORE0_PHASE_R2_REJECTED_2026-12-19.md). R3 pianificata: confronto intrinseco nello stesso binario, senza qualificare retroattivamenteR1/R2. Nessun criterio originale chiuso.

SondaCAN R1 respinta per costoCore1 +2,73punti; dati completi ma osservatore non qualificato. Riferimento0aa ripristinato, controprova60s 56,83/37,67%. [Rapporto](../../tools/CORE0_PHASE_R1_REJECTED_2026-12-19.md). R2 ridotta pianificata; nessun criterio originale chiuso.

TUNNEL-COPY scartato: −0,28puntiCore0 e+0,32Core1, filtro non superato; riferimentoON0aa08206 ripristinato. [Rapporto](../../tools/CORE0_TUNNEL_REJECTED_2026-12-19.md). Prossimo passo: diagnostica campionata interna, nessun criterio originale chiuso.

SETTINGS-SCAN scartato: Core0 57,58% eCore1 38,07%. RiferimentoON0aa08206 ripristinato e controprova60s 56,75/37,59%. Nessuna impostazione modificata dalla prova funzionale, non eseguita perché manca beneficio. [Rapporto](../../tools/CORE0_SETTINGS_REJECTED_2026-12-19.md). Nessun criterio originale chiuso.

TOPOLOGY-IDLE scartato: −0,13puntiCore0 e+0,31Core1, filtro non superato; riferimentoON0aa08206 ripristinato. [Rapporto](../../tools/CORE0_TOPOLOGY_REJECTED_2026-12-19.md). Nessun criterio originale chiuso.

RX vuoto scartato: miglioramentoCore0 maCore1 oltre filtro; riferimentoON0aa08206 ripristinato e controprova60s 56,78/37,49%. Nessun criterio originale chiuso. [Rapporto](../../tools/CORE0_RX_REJECTED_2026-12-19.md).

Aggiornamento19dicembre2026: quarto esperimentoCore0, sourced02116b. Scansione delle richieste con callback fuori lock e rivalidazione perindice: Core0 58,84→56,90%, Core1 37,30→37,67%; statica0B e frame96B invariato. Screening60s e74casi normali/74sanitizzati più can_threads passati, compresa cancellazione/riuso rientrante. DiagnosticoON0aa08206, confermaOTA osservata, readback finale rinviato. Delega temporanea CPU/RAM fino al rientro dell’utente; nessun criterio originale chiuso. [Rapporto](../../tools/CORE0_PENDING_BOARD_2026-12-19.md).

Aggiornamento19dicembre2026: terzo esperimento approvatoCore0, source72c0e9b. Screening60s: Core0 62,19→58,84%, Core1 38,07→37,30%; statica e stack invariati.73casi normali/73sanitizzati e can_threads sanitizzato passati. Installato diagnosticoON3f28a774; confermaOTA osservata, readback finale e costo pieno carico rinviati. Nessun criterio originale chiuso. [Rapporto](../../tools/CORE0_SIGNAL_BOARD_2026-12-19.md).


Aggiornamento19dicembre2026: secondo esperimento approvatoCore0, sourcef7a2bab. Screening60s: Core0 65,48→62,19%, Core1 41,83→38,07%; RAMstatica invariata, stack+16B.57casi clock normali e57sanitizzati passati. DiagnosticoON9db31c9a nel banco, confermaOTA osservata e readback finale rinviato. Nessun criterio originale chiuso; obiettivo operativo50%, requisitoCPU<5%, rete/clock fisico e consolidamento restano aperti. [Rapporto](../../tools/CORE0_CLOCK_BOARD_2026-12-19.md).


Aggiornamento19dicembre2026: primo esperimentoCore0 approvato misurato suB,82,06→65,42%; Core1 40,22→41,77%, RAMstatica invariata. CandidatoOFF164bb209 esatto/SDK VALID e60s finali stabili;71casi unitari/2concorrenti sanitizzati passati. Nessun criterio originale chiuso: CPU<5%, rete multi-scheda, nuovaCI e consolidamento restano aperti. Da ora prove rapide60s, riferimento riusato e consolidamento lungo separato. [Rapporto](../../tools/CORE0_DISCOVERY_BOARD_2026-12-19.md).

Generato da `tools/acceptance_audit.json` con `tools/render_ticket_status.py`.
Le specifiche e gli hash originali sono conservati nello snapshot del manuale;
le annotazioni successive nel Vault non ne sostituiscono il testo.

**106 ticket / 256 righe originali**: 201 righe con prove software, di build o storiche; 3 riga fisica e 2 di CI superate; 49 fisiche e 0 di CI ancora aperte; 1 conflitto di requisito.

Ticket con accettazione integrale provata: **0**. Anche quando tutte le righe specifiche hanno prove software, valgono ancora
i criteri comuni e le verifiche fisiche applicabili. Non leggere questa tabella
come elenco di ticket chiusi. Il checkpoint storico 102/106 è superato.

[Guida di sviluppo](../../CONTRIBUTING.md) · [Architettura](../architecture/README.md) · [Prove finali](../../tools/FINAL_VERIFICATION.md) · [Piano fisico](../../tools/PHYSICAL_ACCEPTANCE.md)

CoppiaB–C riconosciuta e TX/RX fisici osservati nella primafase; B sola ritenta senzaACK. Ricongiungimento interrompeUSB, confronto finale incompleto. Ripristino79ab riletto esatto/SDKVALID e60s stabili; segnalazioneSDKtasknotfound ancora presente, precedente gatecleanOTA fallito conservato. Nessun criterio originale chiuso. [ConfrontoB–C](../../tools/CAN_TRANSITION_BOARD_2026-12-19.md).

Diagnostica CAN approvata e misurata fisicamente: banco2schede/unaUSB,0TXok/0RX, erroribit e nessun accesso remoto. Ripristino gateway79ab viaOTA verificato60s, archivio516 invariato. Causa aperta; non è qualificazione di rete o CPU sotto carico. [ProvaCAN](../../tools/CAN_DIAGNOSTIC_BOARD_2026-12-19.md).

Diagnostica approvata, implementata e qualificata sulla scheda: core0 81,43%, core1 39,35%;224B statici, nessun incremento oltre1punto osservato, ripristinoOFF79ab esatto SDKVALID. Banco senza peer; rete reale e consolidamento ancora aperti. Nessun criterio originale chiuso. [CPU per attività](../../tools/CPU_TASKS_BOARD_2026-12-19.md).

Prova fisica19dicembre: CPU complessiva73,90→61,25% (−12,65punti, −17,12% del carico).600s+60s senzaFlow per entrambe, nessun reset; nessun dato aggiornato per core/task. Tempi10Hz/150ms e refreshVPORT approvati. Flag diagnosticoOFF; suite normale156/156, sanitizzata interrotta su istruzione utente, native e qualifica finale rinviate. FonteD1 numerica da consolidare prima della versione definitiva; snapshot originale e106ticket invariati. [Prova10Hz](../../tools/POWER_10HZ_BOARD_2026-12-19.md) · [Ripresa](../../tools/RESUME_2026-12-19.md).

R1 CPU senza halt: software superato e dati fisici integri,ma osservatore respinto per aumentoCPU+1,279punti;anche EndOTA di ripristino fallito. Baseline343 recuperata tramiteSDK e verificata,seq14/archivio516. R2 proposta,non approvata. [RapportoCPU](../../tools/CPU_PROFILE_BOARD_2026-12-18.md) · [Ripresa corrente](../../tools/RESUME_2026-12-18.md).

## Cronologia delle verifiche precedenti

Le prove si riferiscono alla campagna del 16 dicembre 2026. La versione è stata
poi salvata localmente in `2b00657` e preparata per il repository community.
Per la pubblicazione vedere [PUBLISHING.md](../../PUBLISHING.md).
Un push da solo non chiude la CI: servono gli esiti e tutti i criteri richiesti.

Aggiornamento CPU240 + USB30ms approvati: CI150/38/1,600s continui, uscita Safe,60s senza Flow, USB10KiB e riavvio fisico superati. CTX-01/2 non soddisfatto: CPU70–76%, requisito sotto5%. Nessuna nuova riga originale chiusa; HAL-08/1 revalidata. [Prove e ripresa](../../tools/USB_LINK_2026-12-16.md).

Collaudo OTA successivo: watchdog System dopo7 pezzi confermati; FW-01/FW-02 restano aperti, rollback negativo non eseguito. [Rapporto](../../tools/OTA_BOARD_2026-12-16.md). [Revisione priorità approvata; candidato in verifica](../architecture/PROPOSED_SYSTEM_FAIRNESS.md).

Rilettura HAL map approvata: software/CI, risorse, OTA sana con riavvio confermato, rollback automatico e ripristino superati. [Rapporto](../../tools/FW_READBACK_MMAP_2026-12-17.md), [piano](../architecture/PROPOSED_FW_READBACK_MMAP.md), [ripresa](../../tools/RESUME_2026-12-17.md). FW-01/1 e FW-02/1 provate fisicamente;49 righe fisiche ancora aperte, nessun ticket intero dichiarato completo.

FND-03/2 verificata sul commitd64ead1/run50231936341:sim153/38/1 eboard verdi,binario e rapporto realmente scaricati,hash e formato verificati. [Prova CI](../../tools/CI_DOWNLOADABLE_ARTIFACTS_2026-12-18.md). Nessuna nuova prova fisica o ticket intero chiuso.

## Riepilogo

La prova USB HAL-08/1 è successiva alla campagna software: vedere
[report sulla scheda senza crossbar](../../tools/HARDWARE_USB_2026-12-16.md).

| Ticket | Obiettivo | Righe | SW/build/storiche | Banco superato | Banco aperto | CI superata | CI aperta | Conflitti |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| [FND-01](#fnd-01) | Creare le cartelle e i moduli vuoti | 4 | 4 | 0 | 0 | 0 | 0 | 0 |
| [FND-04](#fnd-04) | Configurare la build al PC e per la scheda | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [FND-05](#fnd-05) | Stampare la versione dal tag git all'avvio | 3 | 2 | 0 | 1 | 0 | 0 | 0 |
| [FND-06](#fnd-06) | Bloccare gli include dell'SDK sopra la HAL | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [FND-07](#fnd-07) | Preparare il banco di prova sulla scheda | 3 | 1 | 0 | 2 | 0 | 0 | 0 |
| [FND-02](#fnd-02) | Generare le definizioni condivise con Flow | 5 | 5 | 0 | 0 | 0 | 0 | 0 |
| [FND-03](#fnd-03) | Far girare build e test a ogni modifica | 2 | 0 | 0 | 0 | 2 | 0 | 0 |
| [HAL-01](#hal-01) | Scrivere le interfacce della HAL | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [HAL-02](#hal-02) | Realizzare la piattaforma simulata al PC | 5 | 5 | 0 | 0 | 0 | 0 | 0 |
| [HAL-03](#hal-03) | Realizzare tempo, watchdog e riavvio sul micro | 4 | 0 | 0 | 4 | 0 | 0 | 0 |
| [CTX-01](#ctx-01) | Avviare i contesti all'accensione | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [HAL-08](#hal-08) | Realizzare la comunicazione USB | 2 | 0 | 1 | 1 | 0 | 0 | 0 |
| [HAL-10](#hal-10) | Realizzare la memoria persistente e gli slot | 4 | 0 | 0 | 4 | 0 | 0 | 0 |
| [HAL-11](#hal-11) | Scrivere le tabelle del BSP Backbone | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [HAL-04](#hal-04) | Realizzare pin e analogico | 3 | 0 | 0 | 3 | 0 | 0 | 0 |
| [HAL-05](#hal-05) | Realizzare il bus I2C, SPI e UART senza bloccare | 3 | 0 | 0 | 3 | 0 | 0 | 0 |
| [HAL-06](#hal-06) | Realizzare l'invio e la ricezione di impulsi | 3 | 1 | 0 | 2 | 0 | 0 | 0 |
| [HAL-07](#hal-07) | Realizzare PWM e cattura dei fronti | 4 | 0 | 0 | 4 | 0 | 0 | 0 |
| [HAL-09](#hal-09) | Realizzare la comunicazione CAN | 2 | 0 | 0 | 2 | 0 | 0 | 0 |
| [HAL-12](#hal-12) | Registrare gli interrupt con la parte immediata | 3 | 0 | 0 | 3 | 0 | 0 | 0 |
| [HAL-13](#hal-13) | Realizzare la catena di LED | 2 | 0 | 0 | 2 | 0 | 0 | 0 |
| [LOG-01](#log-01) | Scrivere il log minimo | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [BUS-01](#bus-01) | Dichiarare e pubblicare un valore | 5 | 5 | 0 | 0 | 0 | 0 | 0 |
| [BUS-02](#bus-02) | Consegnare gli eventi con le code degli iscritti | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [BUS-03](#bus-03) | Applicare i filtri per iscritto | 4 | 4 | 0 | 0 | 0 | 0 | 0 |
| [BUS-04](#bus-04) | Smistare gli eventi degli interrupt | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [BUS-05](#bus-05) | Calcolare la qualità dei valori | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [VM-00](#vm-00) | Scrivere l'assembler dei pacchetti di prova | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [VM-01](#vm-01) | Preparare contesto e codice del protothread | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [VM-02](#vm-02) | Eseguire le istruzioni locali | 6 | 6 | 0 | 0 | 0 | 0 | 0 |
| [VM-03](#vm-03) | Eseguire un turno | 5 | 5 | 0 | 0 | 0 | 0 | 0 |
| [VM-04](#vm-04) | Eseguire salti, chiamate e ritorni | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [VM-05](#vm-05) | Chiamare i servizi con SYSCALL | 4 | 4 | 0 | 0 | 0 | 0 | 0 |
| [VM-06](#vm-06) | Gestire le trap | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [SCH-01](#sch-01) | Fare il giro dello scheduler | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [SCH-02](#sch-02) | Risvegliare per tempo e per topic | 4 | 4 | 0 | 0 | 0 | 0 | 0 |
| [SCH-03](#sch-03) | Aspettare un'operazione con timeout | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [SCH-04](#sch-04) | Eseguire avvia, ferma, pausa e misurare il giro | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [VM-07](#vm-07) | Preparare i programmi di prova e il gemello | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [COM-01](#com-01) | Codificare i messaggi con Protocol Buffers e COBS | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [COM-02](#com-02) | Ricevere e smistare i messaggi di Flow | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [COM-03](#com-03) | Inviare risposte e notifiche con priorità | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [COM-04](#com-04) | Ricomporre i messaggi grandi e ricordare le risposte | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [COM-05](#com-05) | Gestire collegamento e scollegamento di Flow | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [COM-06](#com-06) | Collegare il bus interno a Flow | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [PRG-01](#prg-01) | Ricevere un pacchetto nello slot nuovo | 3 | 2 | 0 | 0 | 0 | 0 | 1 |
| [PRG-02](#prg-02) | Verificare il pacchetto | 5 | 5 | 0 | 0 | 0 | 0 | 0 |
| [PRG-03](#prg-03) | Scambiare programma, provarlo e tornare indietro | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [PRG-04](#prg-04) | Eliminare il programma e andare in Idle | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [PRG-05](#prg-05) | Riavviare l'ultimo programma all'accensione | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [PWR-01](#pwr-01) | Misurare tensione e corrente ogni millisecondo | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [SAF-01](#saf-01) | Valutare le soglie nel ciclo di sicurezza | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [SAF-03](#saf-03) | Permettere o vietare un cambio di riga | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [ROW-01](#row-01) | Pilotare i gate delle righe in modo sicuro | 2 | 0 | 0 | 2 | 0 | 0 | 0 |
| [ROW-02](#row-02) | Cambiare il modo di una riga | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [ROW-03](#row-03) | Gestire reti di righe e matrice | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [ROW-04](#row-04) | Scegliere e abilitare VPORT | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [LED-01](#led-01) | Colorare i LED delle righe | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [SAF-02](#saf-02) | Intervenire su corto e sovracorrente | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [SAF-04](#saf-04) | Ripartire dopo un intervento e impostare il limite utente | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [LED-02](#led-02) | Mostrare la modalità con i LED | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [IO-01](#io-01) | Controllare risorse e righe prima di ogni accesso | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [IO-02](#io-02) | Leggere e scrivere pin e tensioni | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [IO-03](#io-03) | Fare una transazione su bus | 5 | 4 | 0 | 1 | 0 | 0 | 0 |
| [IO-04](#io-04) | Inviare e ricevere sequenze di impulsi | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [DEV-01](#dev-01) | Costruire il registro dei dispositivi locali | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [DEV-02](#dev-02) | Mandare comandi ai dispositivi | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [DEV-03](#dev-03) | Gestire stato e ritentativi dei dispositivi | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [DRV-01](#drv-01) | Far girare il primo driver I2C in bytecode | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [MEAS-01](#meas-01) | Misurare livello e tensione su una riga | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [MEAS-02](#meas-02) | Misurare in continuo, fronti e frequenza | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [MEAS-03](#meas-03) | Catturare con trigger e mandare a Flow | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [GEN-01](#gen-01) | Generare una tensione di riferimento | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [GEN-02](#gen-02) | Generare un'onda quadra | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [SET-01](#set-01) | Leggere e scrivere le impostazioni | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [SYS-01](#sys-01) | Scegliere la modalità all'avvio | 3 | 3 | 0 | 0 | 0 | 0 | 0 |
| [SYS-02](#sys-02) | Controllare l'hardware all'avvio | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [HLT-01](#hlt-01) | Sorvegliare le parti e fare un riavvio pulito | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [SYS-03](#sys-03) | Entrare in modalità sicura dopo crash ripetuti | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [HLT-02](#hlt-02) | Controllare memoria e carico | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [LOG-02](#log-02) | Tenere la scatola nera | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [LOG-03](#log-03) | Mandare i log a Flow e scegliere i livelli | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [LOG-04](#log-04) | Registrare i segnali | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [DBG-01](#dbg-01) | Mettere e togliere breakpoint | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [DBG-02](#dbg-02) | Valutare condizione, conteggio e solo-log | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [DBG-03](#dbg-03) | Fare passo, continua e pausa | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [DBG-04](#dbg-04) | Usare i watchpoint | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [DBG-05](#dbg-05) | Pulire il debug quando Flow si scollega | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [CAN-01](#can-01) | Avviare Cyphal con identità e presenza | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [CAN-02](#can-02) | Pubblicare i segnali su CAN | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [CAN-03](#can-03) | Ricevere i segnali da altre schede | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [TOP-01](#top-01) | Tenere l'elenco delle schede | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [TOP-02](#top-02) | Applicare e salvare la topologia | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [TOP-03](#top-03) | Confrontare topologia e rete reale | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [DEV-04](#dev-04) | Usare dispositivi su altre schede | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [CAN-04](#can-04) | Inoltrare i messaggi di Flow a un'altra scheda | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [PWR-02](#pwr-02) | Dividere la corrente tra più schede | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [CAN-05](#can-05) | Provare l'esempio temperatura su A, LED su B | 2 | 2 | 0 | 0 | 0 | 0 | 0 |
| [FW-01](#fw-01) | Ricevere il firmware via USB | 3 | 2 | 1 | 0 | 0 | 0 | 0 |
| [FW-02](#fw-02) | Confermare o tornare indietro al primo avvio | 1 | 0 | 1 | 0 | 0 | 0 | 0 |
| [FW-03](#fw-03) | Aggiornare un'altra scheda dal master | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [FW-04](#fw-04) | Aggiornarsi via CAN dalla scheda destinataria | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| [RAD-01](#rad-01) | Studiare la HAL radio | 1 | 0 | 0 | 1 | 0 | 0 | 0 |
| [RAD-02](#rad-02) | Collegare Flow via Wi-Fi | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [RAD-03](#rad-03) | Collegare Flow via Bluetooth | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| [RAD-04](#rad-04) | Abbinare i dispositivi e bloccare i messaggi ripetuti | 1 | 1 | 0 | 0 | 0 | 0 | 0 |

## Dettaglio delle righe

I risultati sotto sono classificazioni delle prove esistenti, non nuove
esecuzioni. Per asserzioni, limiti, motivazioni e hash rivedere la matrice JSON.

### FND-01

Creare le cartelle e i moduli vuoti

[Specifica originale](../architecture/reference/12_backlog/backlog_e0_fondamenta.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_historical_source_pass` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_historical_source_pass` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `software_historical_source_pass` | Revisione storica/build o criterio aperto: vedi matrice |
| 4 | `software_historical_source_pass` | Revisione storica/build o criterio aperto: vedi matrice |

### FND-04

Configurare la build al PC e per la scheda

[Specifica originale](../architecture/reference/12_backlog/backlog_e0_fondamenta.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_historical_build_pass` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SDK_build_pass` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `software_build_contract_pass` | Revisione storica/build o criterio aperto: vedi matrice |

### FND-05

Stampare la versione dal tag git all'avvio

[Specifica originale](../architecture/reference/12_backlog/backlog_e0_fondamenta.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_build_contract_pass` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_build_contract_pass` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### FND-06

Bloccare gli include dell'SDK sopra la HAL

[Specifica originale](../architecture/reference/12_backlog/backlog_e0_fondamenta.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_build_contract_pass` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_build_contract_pass` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `software_build_contract_pass` | Revisione storica/build o criterio aperto: vedi matrice |

### FND-07

Preparare il banco di prova sulla scheda

[Specifica originale](../architecture/reference/12_backlog/backlog_e0_fondamenta.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `software_SDK_binary_pass` | Revisione storica/build o criterio aperto: vedi matrice |

### FND-02

Generare le definizioni condivise con Flow

[Specifica originale](../architecture/reference/12_backlog/backlog_e0_fondamenta.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_python_pass` | [`tools/gen/test_gen.py`](../../tools/gen/test_gen.py) — `test_every_catalogue_entry_matches_generated_name_code_and_severity` |
| 2 | `software_python_pass` | [`tools/gen/test_gen.py`](../../tools/gen/test_gen.py) — `test_duplicate_error_code` |
| 3 | `software_python_pass` | [`tools/gen/test_gen.py`](../../tools/gen/test_gen.py) — `test_published_service_changed` |
| 4 | `software_python_pass` | [`tools/gen/test_gen.py`](../../tools/gen/test_gen.py) — `test_decision_constant_cites_id` |
| 5 | `software_python_pass` | [`tools/gen/test_gen.py`](../../tools/gen/test_gen.py) — `test_default_outside_range` |

### FND-03

Far girare build e test a ogni modifica

[Specifica originale](../architecture/reference/12_backlog/backlog_e0_fondamenta.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `hosted_CI_expected_test_failure_pass` | [`tools/evidence/2026-12-16-ci/negative-control.json`](../../tools/evidence/2026-12-16-ci/negative-control.json) — `push:sim red;intentional test name and assertion line7 visible;148 other tests pass` |
| 2 | `hosted_CI_downloadable_artifact_pass` | [`tools/evidence/2026-12-18-ci-download/qualified-summary.json`](../../tools/evidence/2026-12-18-ci-download/qualified-summary.json) — `push:sim153/38/1andboardgreen;actualZIPdownloadsanddigests;bin1439744Bhashmatchesreport;SDKformatrechecked` |

### HAL-01

Scrivere le interfacce della HAL

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/hal_headers/test_hal_headers.c`](../../test/hal_headers/test_hal_headers.c) — `test_headers_compile` |
| 2 | `software_build_contract_pass` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-02

Realizzare la piattaforma simulata al PC

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/platform_sim/test_platform_sim.c`](../../test/platform_sim/test_platform_sim.c) — `test_time_advances` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/platform_sim/test_platform_sim.c`](../../test/platform_sim/test_platform_sim.c) — `test_i2c_device_read` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/platform_sim/test_platform_sim.c`](../../test/platform_sim/test_platform_sim.c) — `test_i2c_no_ack` |
| 4 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/platform_sim/test_platform_sim.c`](../../test/platform_sim/test_platform_sim.c) — `test_kv_survives_restart` |
| 5 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/platform_sim/test_platform_sim.c`](../../test/platform_sim/test_platform_sim.c) — `test_timer_ticks` |

### HAL-03

Realizzare tempo, watchdog e riavvio sul micro

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 4 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### CTX-01

Avviare i contesti all'accensione

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/entry/test_entry.c`](../../test/entry/test_entry.c) — `test_safety_receives_timer` |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-08

Realizzare la comunicazione USB

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `physical_USB_pass` | [`tools/evidence/2026-12-16-usb/physical-echo.json`](../../tools/evidence/2026-12-16-usb/physical-echo.json) — `10240bytes exact echo;40blocks;5s deadline` |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-10

Realizzare la memoria persistente e gli slot

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 4 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-11

Scrivere le tabelle del BSP Backbone

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/bsp_backbone/test_bsp_backbone.c`](../../test/bsp_backbone/test_bsp_backbone.c) — `test_rows_and_names` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/bsp_backbone/test_bsp_backbone.c`](../../test/bsp_backbone/test_bsp_backbone.c) — `test_all_row_fields_match_authoritative_hardware_map` |
| 3 | `software_source_and_binary_pass` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-04

Realizzare pin e analogico

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-05

Realizzare il bus I2C, SPI e UART senza bloccare

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-06

Realizzare l'invio e la ricezione di impulsi

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/pulse_symbols/test_pulse_symbols.c`](../../test/pulse_symbols/test_pulse_symbols.c) — `test_long_item_split` |
| 3 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-07

Realizzare PWM e cattura dei fronti

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 4 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-09

Realizzare la comunicazione CAN

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-12

Registrare gli interrupt con la parte immediata

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 3 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### HAL-13

Realizzare la catena di LED

[Specifica originale](../architecture/reference/12_backlog/backlog_e1_hal_bsp.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `pending_physical_hardware` | Revisione storica/build o criterio aperto: vedi matrice |

### LOG-01

Scrivere il log minimo

[Specifica originale](../architecture/reference/12_backlog/backlog_e2_bus_interno.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/diagnostics/test_diagnostics.c`](../../test/diagnostics/test_diagnostics.c) — `test_debug_filtered_at_info` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/diagnostics/test_diagnostics.c`](../../test/diagnostics/test_diagnostics.c) — `test_full_ring_overwrites_oldest` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/diagnostics/test_diagnostics.c`](../../test/diagnostics/test_diagnostics.c) — `test_thousand_records_in_time_order` |

### BUS-01

Dichiarare e pubblicare un valore

[Specifica originale](../architecture/reference/12_backlog/backlog_e2_bus_interno.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_owner_publishes` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_not_owner_refused` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_unknown_topic` |
| 4 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_changed_once` |
| 5 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_table_full` |

### BUS-02

Consegnare gli eventi con le code degli iscritti

[Specifica originale](../architecture/reference/12_backlog/backlog_e2_bus_interno.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_event_reaches_every_queue` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_full_queue_drops_oldest` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_events_in_order` |

### BUS-03

Applicare i filtri per iscritto

[Specifica originale](../architecture/reference/12_backlog/backlog_e2_bus_interno.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_deadband` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_max_rate` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_threshold` |
| 4 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_threshold` |

### BUS-04

Smistare gli eventi degli interrupt

[Specifica originale](../architecture/reference/12_backlog/backlog_e2_bus_interno.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_dispatch_irq_keeps_order_and_time` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_dispatch_irq_empty` |

### BUS-05

Calcolare la qualità dei valori

[Specifica originale](../architecture/reference/12_backlog/backlog_e2_bus_interno.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_quality_stale_then_good` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/internal_bus/test_internal_bus.c`](../../test/internal_bus/test_internal_bus.c) — `test_quality_stale_then_good` |

### VM-00

Scrivere l'assembler dei pacchetti di prova

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`tools/asm/test_asm.py`](../../tools/asm/test_asm.py) — `test_halt_package` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`tools/asm/test_asm.py`](../../tools/asm/test_asm.py) — `test_unknown_label_reports_line` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`tools/asm/test_asm.py`](../../tools/asm/test_asm.py) — `test_roundtrip_counter` |

### VM-01

Preparare contesto e codice del protothread

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_three_protothreads` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_too_many_protothreads` |

### VM-02

Eseguire le istruzioni locali

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_ops_local.c`](../../test/interpreter/test_ops_local.c) — `test_mod_7_3` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_ops_local.c`](../../test/interpreter/test_ops_local.c) — `test_f2i_1_5` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_ops_local.c`](../../test/interpreter/test_ops_local.c) — `test_load_l_16_out_of_bounds` |
| 4 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_ops_local.c`](../../test/interpreter/test_ops_local.c) — `test_dup_on_full_stack` |
| 5 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_ops_local.c`](../../test/interpreter/test_ops_local.c) — `test_add_wraps` |
| 6 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_ops_local.c`](../../test/interpreter/test_ops_local.c) — `test_f2i_minus_1_7` |

### VM-03

Eseguire un turno

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_turn_instruction_budget` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_turn_yield` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_turn_traps` |
| 4 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_turn_traps` |
| 5 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_turn_error_is_isolated` |

### VM-04

Eseguire salti, chiamate e ritorni

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_exact_jnz_counter_reaches_ten` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_call_nesting` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_ret_without_caller` |

### VM-05

Chiamare i servizi con SYSCALL

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_services.c`](../../test/interpreter/test_services.c) — `test_time_now` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_services.c`](../../test/interpreter/test_services.c) — `test_unknown_service` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_services.c`](../../test/interpreter/test_services.c) — `test_wait_ms` |
| 4 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_services.c`](../../test/interpreter/test_services.c) — `test_publish_not_declared` |

### VM-06

Gestire le trap

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_exact_pt2_division_trap_reports_full_position_and_isolates_healthy_pt` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/interpreter/test_interpreter.c`](../../test/interpreter/test_interpreter.c) — `test_exact_pt2_division_trap_reports_full_position_and_isolates_healthy_pt` |

### SCH-01

Fare il giro dello scheduler

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/scheduler/test_scheduler.c`](../../test/scheduler/test_scheduler.c) — `test_fairness_and_infinite_loop` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/scheduler/test_scheduler.c`](../../test/scheduler/test_scheduler.c) — `test_fairness_and_infinite_loop` |

### SCH-02

Risvegliare per tempo e per topic

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/scheduler/test_scheduler.c`](../../test/scheduler/test_scheduler.c) — `test_time_boundary_and_wrap` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/scheduler/test_scheduler.c`](../../test/scheduler/test_scheduler.c) — `test_time_boundary_and_wrap` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/scheduler/test_scheduler.c`](../../test/scheduler/test_scheduler.c) — `test_exact_topic400_event_at_20ms_resumes_waiter` |
| 4 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/scheduler/test_scheduler.c`](../../test/scheduler/test_scheduler.c) — `test_exact_topic400_timeout_at_50ms_not_before` |

### SCH-03

Aspettare un'operazione con timeout

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/scheduler/test_scheduler.c`](../../test/scheduler/test_scheduler.c) — `test_operations_and_late_completion` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/scheduler/test_scheduler.c`](../../test/scheduler/test_scheduler.c) — `test_operations_and_late_completion` |

### SCH-04

Eseguire avvia, ferma, pausa e misurare il giro

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/scheduler/test_scheduler.c`](../../test/scheduler/test_scheduler.c) — `test_stop_at_turn_boundary_and_slow_round_log` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/scheduler/test_scheduler.c`](../../test/scheduler/test_scheduler.c) — `test_stop_at_turn_boundary_and_slow_round_log` |

### VM-07

Preparare i programmi di prova e il gemello

[Specifica originale](../architecture/reference/12_backlog/backlog_e3_interprete_scheduler.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`tools/compare_runs.py`](../../tools/compare_runs.py) — `twin_loop_and_counter` |
| 2 | `pending_physical_board` | [`tools/compare_runs.py`](../../tools/compare_runs.py) |

### COM-01

Codificare i messaggi con Protocol Buffers e COBS

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/message_codec/test_message_codec.c`](../../test/message_codec/test_message_codec.c) — `test_every_message_and_oneof_variant` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/message_codec/test_message_codec.c`](../../test/message_codec/test_message_codec.c) — `test_bitflips_and_truncations_are_rejected` |

### COM-02

Ricevere e smistare i messaggi di Flow

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/flow_channel/test_flow_channel.c`](../../test/flow_channel/test_flow_channel.c) — `test_hello_info_and_split_stream` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/flow_channel/test_flow_channel.c`](../../test/flow_channel/test_flow_channel.c) — `test_bad_packet_and_overflow_resynchronize` |

### COM-03

Inviare risposte e notifiche con priorità

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/flow_channel/test_flow_channel.c`](../../test/flow_channel/test_flow_channel.c) — `test_full_notification_queue_delivers_reply_and_drops_exactly_one` |

### COM-04

Ricomporre i messaggi grandi e ricordare le risposte

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/flow_channel/test_flow_channel.c`](../../test/flow_channel/test_flow_channel.c) — `test_chunks_missing_crc_and_repeated_ack` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/flow_channel/test_flow_channel.c`](../../test/flow_channel/test_flow_channel.c) — `test_handler_duplicate_and_remote_target` |

### COM-05

Gestire collegamento e scollegamento di Flow

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/flow_channel/test_flow_channel.c`](../../test/flow_channel/test_flow_channel.c) — `test_ping_and_link_timeout` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/flow_channel/test_flow_channel.c`](../../test/flow_channel/test_flow_channel.c) — `test_ping_and_link_timeout` |

### COM-06

Collegare il bus interno a Flow

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/flow_channel/test_flow_channel.c`](../../test/flow_channel/test_flow_channel.c) — `test_values_batches_events_and_unsubscribe` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/flow_channel/test_flow_channel.c`](../../test/flow_channel/test_flow_channel.c) — `test_subscription_limit_and_owned_write` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/flow_channel/test_flow_channel.c`](../../test/flow_channel/test_flow_channel.c) — `test_values_batches_events_and_unsubscribe` |

### PRG-01

Ricevere un pacchetto nello slot nuovo

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_verified_inactive_slot_keeps_old_program_running` |
| 2 | `conflicting_authoritative_requirements` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_digest_failure_and_size_boundary` |
| 3 | `software_SIM_pass` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_old_program_runs_during_receive_and_disconnect` |

### PRG-02

Verificare il pacchetto

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass` | [`test/program_manager/test_verify.c`](../../test/program_manager/test_verify.c) — `test_bad_codes_jumps_and_indexes` |
| 2 | `software_SIM_pass` | [`test/program_manager/test_verify.c`](../../test/program_manager/test_verify.c) — `test_header_versions_crc_and_overlapping_sections` |
| 3 | `software_SIM_pass` | [`test/program_manager/test_verify.c`](../../test/program_manager/test_verify.c) — `test_stack_underflow_overflow_and_types` |
| 4 | `software_SIM_pass` | [`test/program_manager/test_verify.c`](../../test/program_manager/test_verify.c) — `test_valid_packages_and_repeated_scratch_release` |
| 5 | `software_SIM_pass` | [`test/program_manager/test_verify.c`](../../test/program_manager/test_verify.c) — `test_global_conflict_and_resource_permissions` |

### PRG-03

Scambiare programma, provarlo e tornare indietro

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_complete_upload_trial_commit_and_boot` |
| 2 | `software_SIM_pass` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_bad_new_program_rolls_back_old` |
| 3 | `software_SIM_pass` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_swap_stops_old_before_binding_and_starting_only_new_contexts` |

### PRG-04

Eliminare il programma e andare in Idle

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_stop_resume_delete_and_reboot` |
| 2 | `software_SIM_pass` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_stop_resume_delete_and_reboot` |

### PRG-05

Riavviare l'ultimo programma all'accensione

[Specifica originale](../architecture/reference/12_backlog/backlog_e4_canale_caricatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_complete_upload_trial_commit_and_boot` |
| 2 | `software_SIM_pass` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_corrupt_saved_slot_does_not_boot` |

### PWR-01

**Aggiornamento fisico23dicembre, candidata5a666 sperimentale:** [Service/PowerPair e prove](../../tools/RADIO_SERVICE_POWER_PAIR_2026-12-23.md): TCP+ADC1+BOTH60s,ADC2dieciletture/rifiutoDMA con tutte le righe pulite,BLE+WiFi60s positivi; limiti eASan nonverificati nel rapporto. Non chiude criteri integrali o stabilità.

Misurare tensione e corrente ogni millisecondo

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/safety_supervisor/test_safety_supervisor.c`](../../test/safety_supervisor/test_safety_supervisor.c) — `test_disconnected_sensor_reports_read_failure_and_informs_safety` |

### SAF-01

Valutare le soglie nel ciclo di sicurezza

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/safety_supervisor/test_safety_supervisor.c`](../../test/safety_supervisor/test_safety_supervisor.c) — `test_exact_350ma_warns_at_5ms_and_trips_by_12ms` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/safety_supervisor/test_safety_supervisor.c`](../../test/safety_supervisor/test_safety_supervisor.c) — `test_exact_350ma_warns_at_5ms_and_trips_by_12ms` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/safety_supervisor/test_safety_supervisor.c`](../../test/safety_supervisor/test_safety_supervisor.c) — `test_warning_and_short_pulse` |

### SAF-03

Permettere o vietare un cambio di riga

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/safety_supervisor/test_safety_supervisor.c`](../../test/safety_supervisor/test_safety_supervisor.c) — `test_tripped_forbids_enable_but_allows_isolation` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/safety_supervisor/test_safety_supervisor.c`](../../test/safety_supervisor/test_safety_supervisor.c) — `test_queued_request_rechecks_lock` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/safety_supervisor/test_safety_supervisor.c`](../../test/safety_supervisor/test_safety_supervisor.c) — `test_gate_request_copy_and_completion` |

### ROW-01

Pilotare i gate delle righe in modo sicuro

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |

### ROW-02

Cambiare il modo di una riga

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/row_manager/test_row_manager.c`](../../test/row_manager/test_row_manager.c) — `test_power_confirmation_event_and_settling` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/row_manager/test_row_manager.c`](../../test/row_manager/test_row_manager.c) — `test_wrong_voltage_returns_to_hiz_and_fault` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/row_manager/test_row_manager.c`](../../test/row_manager/test_row_manager.c) — `test_fault_callback_is_runtime_deferred_and_locks` |

### ROW-03

Gestire reti di righe e matrice

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/row_manager/test_row_manager.c`](../../test/row_manager/test_row_manager.c) — `test_net_connection_excludes_other_drivers_and_detaches` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/row_manager/test_row_manager.c`](../../test/row_manager/test_row_manager.c) — `test_net_connection_excludes_other_drivers_and_detaches` |

### ROW-04

Scegliere e abilitare VPORT

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/row_manager/test_row_manager.c`](../../test/row_manager/test_row_manager.c) — `test_vport_refuses_connected_row_and_detach_cancels_switch` |

### LED-01

Colorare i LED delle righe

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/led_manager/test_led_manager.c`](../../test/led_manager/test_led_manager.c) — `test_fault_blinks_without_changing_other_rows` |
| 2 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |

### SAF-02

Intervenire su corto e sovracorrente

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/row_manager/test_row_manager.c`](../../test/row_manager/test_row_manager.c) — `test_fault_callback_is_runtime_deferred_and_locks` |

### SAF-04

Ripartire dopo un intervento e impostare il limite utente

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/safety_supervisor/test_safety_supervisor.c`](../../test/safety_supervisor/test_safety_supervisor.c) — `test_recovery_limit_flow_override_and_window_expiry` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/safety_supervisor/test_safety_supervisor.c`](../../test/safety_supervisor/test_safety_supervisor.c) — `test_recovery_limit_flow_override_and_window_expiry` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/safety_supervisor/test_safety_supervisor.c`](../../test/safety_supervisor/test_safety_supervisor.c) — `test_limit_hardware_then_comm_persistence_and_validation` |

### LED-02

Mostrare la modalità con i LED

[Specifica originale](../architecture/reference/12_backlog/backlog_e5_righe_sicurezza.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/led_manager/test_led_manager.c`](../../test/led_manager/test_led_manager.c) — `test_idle_wave_is_spatial_and_repeats_after_four_seconds` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/led_manager/test_led_manager.c`](../../test/led_manager/test_led_manager.c) — `test_update_progress_boundaries_and_boot_dark` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/led_manager/test_led_manager.c`](../../test/led_manager/test_led_manager.c) — `test_safe_breath_and_recovery_solid_red` |

### IO-01

Controllare risorse e righe prima di ogni accesso

[Specifica originale](../architecture/reference/12_backlog/backlog_e6_io_dispositivi.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/io_access/test_io_access.c`](../../test/io_access/test_io_access.c) — `test_row_permissions_and_current_state` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/io_access/test_io_access.c`](../../test/io_access/test_io_access.c) — `test_bus_fifo_across_addresses` |

### IO-02

Leggere e scrivere pin e tensioni

[Specifica originale](../architecture/reference/12_backlog/backlog_e6_io_dispositivi.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/io_access/test_io_access.c`](../../test/io_access/test_io_access.c) — `test_pin_reads_voltage_and_power_write_refused` |

### IO-03

Fare una transazione su bus

[Specifica originale](../architecture/reference/12_backlog/backlog_e6_io_dispositivi.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/io_runtime/test_io_runtime.c`](../../test/io_runtime/test_io_runtime.c) — `test_fifo_syscall_retry_preserves_arguments_and_one_status` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/io_runtime/test_io_runtime.c`](../../test/io_runtime/test_io_runtime.c) — `test_fifo_syscall_retry_preserves_arguments_and_one_status` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/io_access/test_io_access.c`](../../test/io_access/test_io_access.c) — `test_no_ack_deadline_and_completion_backpressure` |
| 4 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/io_runtime/test_io_runtime.c`](../../test/io_runtime/test_io_runtime.c) — `test_fifo_syscall_retry_preserves_arguments_and_one_status` |
| 5 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |

### IO-04

Inviare e ricevere sequenze di impulsi

[Specifica originale](../architecture/reference/12_backlog/backlog_e6_io_dispositivi.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/io_access/test_io_access.c`](../../test/io_access/test_io_access.c) — `test_pulse_limit_permissions_and_receive_fixture` |
| 2 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |

### DEV-01

Costruire il registro dei dispositivi locali

[Specifica originale](../architecture/reference/12_backlog/backlog_e6_io_dispositivi.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_two_local_devices_start_separate_driver_instances` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/device_registry/test_device_registry.c`](../../test/device_registry/test_device_registry.c) — `test_local_remote_and_unknown_ids` |

### DEV-02

Mandare comandi ai dispositivi

[Specifica originale](../architecture/reference/12_backlog/backlog_e6_io_dispositivi.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_led_on_command_executes_bytecode_and_sets_only_declared_output` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_led_on_command_executes_bytecode_and_sets_only_declared_output` |

### DEV-03

Gestire stato e ritentativi dei dispositivi

[Specifica originale](../architecture/reference/12_backlog/backlog_e6_io_dispositivi.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/device_registry/test_device_registry.c`](../../test/device_registry/test_device_registry.c) — `test_three_errors_then_good_value_recovers_and_emits_exact_payload` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/device_registry/test_device_registry.c`](../../test/device_registry/test_device_registry.c) — `test_three_errors_then_good_value_recovers_and_emits_exact_payload` |

### DRV-01

Far girare il primo driver I2C in bytecode

[Specifica originale](../architecture/reference/12_backlog/backlog_e6_io_dispositivi.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/system/test_tmp102.c`](../../test/system/test_tmp102.c) — `test_temperature_conversion_application_and_unplug` |

### MEAS-01

Misurare livello e tensione su una riga

[Specifica originale](../architecture/reference/12_backlog/backlog_e7_misura_generatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/meter/test_meter.c`](../../test/meter/test_meter.c) — `test_busy_ownership_and_cancel` |

### MEAS-02

Misurare in continuo, fronti e frequenza

[Specifica originale](../architecture/reference/12_backlog/backlog_e7_misura_generatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/meter/test_meter.c`](../../test/meter/test_meter.c) — `test_continuous_cadence_pause_stop_and_invalid_owner` |

### MEAS-03

Catturare con trigger e mandare a Flow

[Specifica originale](../architecture/reference/12_backlog/backlog_e7_misura_generatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/capture_flow/test_capture_flow.c`](../../test/capture_flow/test_capture_flow.c) — `test_rising_edge_twenty_percent_and_busy` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/capture_flow/test_capture_flow.c`](../../test/capture_flow/test_capture_flow.c) — `test_rising_edge_twenty_percent_and_busy` |

### GEN-01

Generare una tensione di riferimento

[Specifica originale](../architecture/reference/12_backlog/backlog_e7_misura_generatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/generator/test_generator.c`](../../test/generator/test_generator.c) — `test_all_net_loads_and_backfeed_are_checked` |

### GEN-02

Generare un'onda quadra

[Specifica originale](../architecture/reference/12_backlog/backlog_e7_misura_generatore.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_measurement` | Revisione storica/build o criterio aperto: vedi matrice |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/generator/test_generator.c`](../../test/generator/test_generator.c) — `test_square_limits_modes_and_output_unchanged_on_failure` |

### SET-01

Leggere e scrivere le impostazioni

[Specifica originale](../architecture/reference/12_backlog/backlog_e8_sistema.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/settings_flow/test_settings_flow.c`](../../test/settings_flow/test_settings_flow.c) — `test_read_default_write_live_led_and_reject_calibration` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/settings_flow/test_settings_flow.c`](../../test/settings_flow/test_settings_flow.c) — `test_read_default_write_live_led_and_reject_calibration` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/settings_flow/test_settings_flow.c`](../../test/settings_flow/test_settings_flow.c) — `test_factory_preserves_all_calibration_stops_vm_and_erases_packages` |

### SYS-01

Scegliere la modalità all'avvio

[Specifica originale](../architecture/reference/12_backlog/backlog_e8_sistema.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/mode_manager/test_mode_manager.c`](../../test/mode_manager/test_mode_manager.c) — `test_empty_boot_publishes_idle_and_logs_transition` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_complete_upload_trial_commit_and_boot` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/mode_manager/test_mode_manager.c`](../../test/mode_manager/test_mode_manager.c) — `test_all_canonical_transitions_and_self_loops` |

### SYS-02

Controllare l'hardware all'avvio

[Specifica originale](../architecture/reference/12_backlog/backlog_e8_sistema.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/startup_check/test_startup_check.c`](../../test/startup_check/test_startup_check.c) — `test_missing_each_chip_is_logged_and_has_no_runtime` |

### HLT-01

Sorvegliare le parti e fare un riavvio pulito

[Specifica originale](../architecture/reference/12_backlog/backlog_e8_sistema.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/health_supervisor/test_health_supervisor.c`](../../test/health_supervisor/test_health_supervisor.c) — `test_registration_and_exact_timeout_boundary` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/health_supervisor/test_health_supervisor.c`](../../test/health_supervisor/test_health_supervisor.c) — `test_one_hour_alive_has_no_restart_or_hardware_expiry` |

### SYS-03

Entrare in modalità sicura dopo crash ripetuti

[Specifica originale](../architecture/reference/12_backlog/backlog_e8_sistema.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/crash_policy/test_crash_policy.c`](../../test/crash_policy/test_crash_policy.c) — `test_three_real_reboots_latch_safe_and_clean_boot_does_not_clear` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/program_manager/test_program_manager.c`](../../test/program_manager/test_program_manager.c) — `test_three_crashes_exit_safe_to_standby_without_executing_saved_program` |

### HLT-02

Controllare memoria e carico

[Specifica originale](../architecture/reference/12_backlog/backlog_e8_sistema.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/resources/test_resources.c`](../../test/resources/test_resources.c) — `test_internal_pressure_is_not_hidden_by_free_psram` |

### LOG-02

Tenere la scatola nera

[Specifica originale](../architecture/reference/12_backlog/backlog_e8_sistema.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/black_box_flow/test_black_box_flow.c`](../../test/black_box_flow/test_black_box_flow.c) — `test_all_two_hundred_fit_pages_and_legacy_returns_latest` |

### LOG-03

Mandare i log a Flow e scegliere i livelli

[Specifica originale](../architecture/reference/12_backlog/backlog_e8_sistema.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/log_flow/test_log_flow.c`](../../test/log_flow/test_log_flow.c) — `test_levels_commit_then_apply_reject_partial_or_failed_changes` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/log_flow/test_log_flow.c`](../../test/log_flow/test_log_flow.c) — `test_slow_reader_counts_refused_records_and_reports_final_loss_only` |

### LOG-04

Registrare i segnali

[Specifica originale](../architecture/reference/12_backlog/backlog_e8_sistema.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/recorder/test_recorder.c`](../../test/recorder/test_recorder.c) — `test_three_topics_for_sixty_seconds_keep_time_topic_and_raw_values` |

### DBG-01

Mettere e togliere breakpoint

[Specifica originale](../architecture/reference/12_backlog/backlog_e9_debug.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/debug_control/test_debug_control.c`](../../test/debug_control/test_debug_control.c) — `test_positions_are_chapter_local_instruction_starts` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/debug_cost/test_debug_cost.c`](../../test/debug_cost/test_debug_cost.c) — `main --measure` |

### DBG-02

Valutare condizione, conteggio e solo-log

[Specifica originale](../architecture/reference/12_backlog/backlog_e9_debug.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/debug_control/test_debug_control.c`](../../test/debug_control/test_debug_control.c) — `test_only_true_conditions_count_and_third_true_visit_stops` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/debug_control/test_debug_control.c`](../../test/debug_control/test_debug_control.c) — `test_only_true_conditions_count_and_third_true_visit_stops` |

### DBG-03

Fare passo, continua e pausa

[Specifica originale](../architecture/reference/12_backlog/backlog_e9_debug.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/debug_control/test_debug_control.c`](../../test/debug_control/test_debug_control.c) — `test_third_pt_step_moves_one_byte_and_other_two_keep_running` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/debug_control/test_debug_control.c`](../../test/debug_control/test_debug_control.c) — `test_third_pt_step_moves_one_byte_and_other_two_keep_running` |

### DBG-04

Usare i watchpoint

[Specifica originale](../architecture/reference/12_backlog/backlog_e9_debug.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/watchpoints/test_watchpoints.c`](../../test/watchpoints/test_watchpoints.c) — `test_signal_31_starts_an_unsolicited_analog_capture_with_saved_parameters` |

### DBG-05

Pulire il debug quando Flow si scollega

[Specifica originale](../architecture/reference/12_backlog/backlog_e9_debug.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/debug_control/test_debug_control.c`](../../test/debug_control/test_debug_control.c) — `test_disconnect_releases_only_debug_pauses_and_stale_commands` |

### CAN-01

Avviare Cyphal con identità e presenza

[Specifica originale](../architecture/reference/12_backlog/backlog_e10_piu_schede.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_bridge/test_collision_processes.py`](../../test/can_bridge/test_collision_processes.py) — `main` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_bridge/test_collision_processes.py`](../../test/can_bridge/test_collision_processes.py) — `main` |

### CAN-02

Pubblicare i segnali su CAN

[Specifica originale](../architecture/reference/12_backlog/backlog_e10_piu_schede.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_bridge/test_can_bridge.c`](../../test/can_bridge/test_can_bridge.c) — `test_only_shared_topics_forward_with_origin_time_at_one_hundred_hz` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_bridge/test_can_bridge.c`](../../test/can_bridge/test_can_bridge.c) — `test_only_shared_topics_forward_with_origin_time_at_one_hundred_hz` |

### CAN-03

Ricevere i segnali da altre schede

[Specifica originale](../architecture/reference/12_backlog/backlog_e10_piu_schede.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_bridge/test_can_bridge.c`](../../test/can_bridge/test_can_bridge.c) — `test_received_value_reaches_local_readers_without_can_echo` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_bridge/test_can_bridge.c`](../../test/can_bridge/test_can_bridge.c) — `test_three_second_presence_loss_notifies_without_new_sample_or_watch_action` |

### TOP-01

Tenere l'elenco delle schede

[Specifica originale](../architecture/reference/12_backlog/backlog_e10_piu_schede.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/topology_discovery/test_topology_discovery.c`](../../test/topology_discovery/test_topology_discovery.c) — `test_three_boards_have_confirmed_versions_and_frozen_flow_rows` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/topology_discovery/test_topology_discovery.c`](../../test/topology_discovery/test_topology_discovery.c) — `test_silent_lost_and_recovery_emit_canonical_presence_events` |

### TOP-02

Applicare e salvare la topologia

[Specifica originale](../architecture/reference/12_backlog/backlog_e10_piu_schede.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/topology_apply/test_topology_apply.c`](../../test/topology_apply/test_topology_apply.c) — `test_board_a_publishes_and_reboot_loads_topology_before_package` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/topology_apply/test_topology_apply.c`](../../test/topology_apply/test_topology_apply.c) — `test_board_a_publishes_and_reboot_loads_topology_before_package` |

### TOP-03

Confrontare topologia e rete reale

[Specifica originale](../architecture/reference/12_backlog/backlog_e10_piu_schede.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/topology_discovery/test_topology_discovery.c`](../../test/topology_discovery/test_topology_discovery.c) — `test_missing_expected_board_is_reported_and_its_device_is_unreachable` |

### DEV-04

Usare dispositivi su altre schede

[Specifica originale](../architecture/reference/12_backlog/backlog_e10_piu_schede.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_example/test_remote_led.py`](../../test/can_example/test_remote_led.py) — `main` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_example/test_remote_led.py`](../../test/can_example/test_remote_led.py) — `main` |

### CAN-04

Inoltrare i messaggi di Flow a un'altra scheda

[Specifica originale](../architecture/reference/12_backlog/backlog_e10_piu_schede.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_example/test_remote_led.py`](../../test/can_example/test_remote_led.py) — `main` |

### PWR-02

Dividere la corrente tra più schede

[Specifica originale](../architecture/reference/12_backlog/backlog_e10_piu_schede.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/power_quota/test_wire.c`](../../test/power_quota/test_wire.c) — `test_real_wire_budget_denies_overcommit_and_announces_local_claim` |

### CAN-05

Provare l'esempio temperatura su A, LED su B

[Specifica originale](../architecture/reference/12_backlog/backlog_e10_piu_schede.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_example/test_network.py`](../../test/can_example/test_network.py) — `main` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/can_example/test_network.py`](../../test/can_example/test_network.py) — `main` |

### FW-01

Ricevere il firmware via USB

[Specifica originale](../architecture/reference/12_backlog/backlog_e11_aggiornamento_firmware.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `physical_OTA_new_version_pass` | [`tools/evidence/2026-12-17-fw-readback-mmap/manifest.json`](../../tools/evidence/2026-12-17-fw-readback-mmap/manifest.json) — `0.4.0→0.4.1 complete healthy image,2812ACK,End26.7811s<30s,new version/notice/60s and SDK VALID after warm reset` |
| 2 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/firmware_update/test_usb.c`](../../test/firmware_update/test_usb.c) — `test_rejects_wrong_hardware_and_oversize_without_erasing` |
| 3 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/firmware_update/test_usb.c`](../../test/firmware_update/test_usb.c) — `test_disconnect_aborts_and_new_session_can_restart_transfer` |

### FW-02

Confermare o tornare indietro al primo avvio

[Specifica originale](../architecture/reference/12_backlog/backlog_e11_aggiornamento_firmware.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `physical_OTA_rollback_pass` | [`tools/evidence/2026-12-17-fw-readback-mmap/manifest.json`](../../tools/evidence/2026-12-17-fw-readback-mmap/manifest.json) — `0.4.2 stalled startup observed; TaskWDT reset; SDK automatically returned to0.4.1 and Flow FW_BOOT_FAILED0x0e02;60s stable` |

### FW-03

Aggiornare un'altra scheda dal master

[Specifica originale](../architecture/reference/12_backlog/backlog_e11_aggiornamento_firmware.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/firmware_update/test_network.py`](../../test/firmware_update/test_network.py) — `main` |

### FW-04

Aggiornarsi via CAN dalla scheda destinataria

[Specifica originale](../architecture/reference/12_backlog/backlog_e11_aggiornamento_firmware.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/firmware_update/test_target.c`](../../test/firmware_update/test_target.c) — `test_three_timeouts_stop_at_same_offset_without_boot_selection` |
| 2 | `pending_physical_new_version_confirmation` | [`test/firmware_update/test_target.c`](../../test/firmware_update/test_target.c) — `test_exact_multiple_requires_empty_eof_then_sha_and_trial_proof` |

### RAD-01

Studiare la HAL radio

[Specifica originale](../architecture/reference/12_backlog/backlog_e12_radio.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `pending_physical_spike_measurements` | Revisione storica/build o criterio aperto: vedi matrice |

### RAD-02

**Aggiornamento fisico23dicembre, candidata5a666 sperimentale:** [Service/PowerPair e prove](../../tools/RADIO_SERVICE_POWER_PAIR_2026-12-23.md): TCP+ADC1+BOTH60s,ADC2dieciletture/rifiutoDMA con tutte le righe pulite,BLE+WiFi60s positivi; limiti eASan nonverificati nel rapporto. Non chiude criteri integrali o stabilità.

**Collaudo fisico 23 dicembre 2026, variante sperimentale protetta7118b94:** station domestica e datiTCP dalMac60s PASS; BLE abbinato alMac e dati60s PASS dopo un primo setup fallito conservato. UsoWiFi+BLE simultaneo FALLITO: nimble_port_init ESP_ERR_NO_MEM257, RAMinterna insufficiente, stop pulito. Nessuna chiusura dell'accettazione integrale; throughput, carico/ADC e margine simultaneo ancora aperti. [Rapporto e ripresa](../../tools/RADIO_HOME_2026-12-23.md).


Collegare Flow via Wi-Fi

[Specifica originale](../architecture/reference/12_backlog/backlog_e12_radio.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/radio_stream/test_tcp.py`](../../test/radio_stream/test_tcp.py) — `test_multichunk_real_loader_and_reconnect_with_fresh_keys` |

### RAD-03

**Aggiornamento fisico23dicembre, candidata5a666 sperimentale:** [Service/PowerPair e prove](../../tools/RADIO_SERVICE_POWER_PAIR_2026-12-23.md): TCP+ADC1+BOTH60s,ADC2dieciletture/rifiutoDMA con tutte le righe pulite,BLE+WiFi60s positivi; limiti eASan nonverificati nel rapporto. Non chiude criteri integrali o stabilità.

**Collaudo fisico 23 dicembre 2026, variante sperimentale protetta7118b94:** station domestica e datiTCP dalMac60s PASS; BLE abbinato alMac e dati60s PASS dopo un primo setup fallito conservato. UsoWiFi+BLE simultaneo FALLITO: nimble_port_init ESP_ERR_NO_MEM257, RAMinterna insufficiente, stop pulito. Nessuna chiusura dell'accettazione integrale; throughput, carico/ADC e margine simultaneo ancora aperti. [Rapporto e ripresa](../../tools/RADIO_HOME_2026-12-23.md).


Collegare Flow via Bluetooth

[Specifica originale](../architecture/reference/12_backlog/backlog_e12_radio.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/radio_stream/test_ble.py`](../../test/radio_stream/test_ble.py) — `test_ble_status_matches_actual_usb_handler_snapshot` |

### RAD-04

**Aggiornamento fisico23dicembre, candidata5a666 sperimentale:** [Service/PowerPair e prove](../../tools/RADIO_SERVICE_POWER_PAIR_2026-12-23.md): TCP+ADC1+BOTH60s,ADC2dieciletture/rifiutoDMA con tutte le righe pulite,BLE+WiFi60s positivi; limiti eASan nonverificati nel rapporto. Non chiude criteri integrali o stabilità.

Abbinare i dispositivi e bloccare i messaggi ripetuti

[Specifica originale](../architecture/reference/12_backlog/backlog_e12_radio.md) · Accettazione integrale: **non provata**.

| Riga originale | Risultato registrato | Test o riferimento |
|---:|---|---|
| 1 | `software_SIM_pass_normal_and_ASan_UBSan` | [`test/radio_stream/test_radio_stream.c`](../../test/radio_stream/test_radio_stream.c) — `test_bad_mac_and_replay_cannot_refresh_keepalive` |

## Aggiornamenti futuri

Modificare i verdetti soltanto dopo revisione e prove, conservando quelli
storici e i requisiti originari. Non aggiornare automaticamente gli hash
delle evidenze. Poi eseguire `python3 tools/render_ticket_status.py` e
`python3 tools/render_ticket_status.py --check`.

Questo renderer rifiuta risultati sconosciuti e non esegue test firmware.
Nuovi ticket e nuovi stati richiedono criteri espliciti, non una deduzione
dal numero di file, da un commit o da una build riuscita.
