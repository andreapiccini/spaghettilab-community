# GiroCPU richiesto dall’utente —19 dicembre2026

Ordine esplicito:1comunicazioni,2driverCAN,3altro giroCANapp,4riepilogoCore0,5ottimizzazioneCore1. Avvisare a ogni cambio. Delegaautomatica precedente resta valida; registrare piani prima delle modifiche, conservare funzioni/capacità/deadline/protezioni e scegliere sulla CPU reale, non su simulazioni.60s perscreen, qualificheampie al consolidamento dopo benefici.

Stato: **1a, sondaComm in prova**, sourceb2bdfb9/ON103db947/1446432B, static+56B soloCOMMflagON, round_comm+16B/helper48B max/extraannidato64B; dati/routine nuove assentiCOMMflagOFF. Clock240/configSDK invariati. UnaOTA e60s sondaspenta/60s accesa nello stesso binario/boot, livelliSettings14WARNING/INFO e tabella32ripristinata esatta. Controllerlocale work/core0-comm-profile-2026-12-19/screen.py, nonapriresecondoclientUSB. Leggere result/comparison/same-image-control/bench-state prima di altri flash. Setteblocchi e nuovo protocolloF083–F086 nel pianoAUTO_COMM_PROFILE. Decoder11testpassati, non una simulazioneCPU.

Tutto il giro non è ancora completato. Dopo qualificasonda scegliere un interventoComm dalblocco dominante; ipotesi da verificare: costo bootmetadata ripetuto a verificaFirmwareProof giàterminale. Non rimuovere hash oqueryfresh. Poi driverCANevent-driven soloavuoto preservando1msattivo e corsewake, poi altroCANapp. Ogni esito/apertura va aggiornata in RESUME. Prodotto precedente mantenutoOFF37bc/guardiaTunnel,44,7419%aggregato; defaulttutti osservatoriOFF.

## Aggiornamento1a→1b

SondaComm qualificata stessoimmagine: costoON−OFF+0,02534puntiCore0/−0,02065Core1;32livelli ripristinati e0altriINFOSettings nel segmento. Tempi program/mode/firmware787,89µs, CANcomm755,04, topology427,49, settings208,33, flow555,87; elapsed incluseattese/IRQ, nonCPU. Nuovo riferimentoON103db947 attivo52,7139756/37,9688619%, Comm14,7120%. La differenza+1,8812puntiCore0 versoee4 riguarda binari/strumentazionecomune ed è riportata separatamente.

**1b in corso:** edd37be/ON28008221e22153df08ecc9ef9dd577088cc273988e5b4ab444d1918ca53e48f1/1446480B, helperprivatoFirmwareProofneedsround evita manutenzione terminale dal chiamante, mantenendo corpi di round/query/encode/save/init byte-identici. Staticdelta0, sizeofstrutturaimmutato, frameesistenti0delta ehelper32B. UnaOTA e60s con tutti gli stessi osservatori delriferimento, controllerwork/core0-comm-proof-2026-12-19/screen.py. Nuovo testqueryfresh dopoREADY preparato, daeseguire dopo beneficio; nessun esito funzionale/CPU delcandidato ancora attestato.

Per le iterazioni successive mantenere soltanto candidati con guadagnofisico e regressioni pertinenti come provvisori nella sessioneON, riusando gli snapshot immutabili come fallback. DefaultOFF prima della selezionedefinitiva/consolidamento; niente doppioflashOFF a ogni tentativo, come da istruzioneutente sul ciclo rapido. Non confondere candidato provvisorio con versioneordinaria qualificata. Fallback37bc se il primo interventoComm fallisce; dopo un candidato favorevole+regressioni il fallback può essere il suoON noto, registrandolo prima deltestsuccessivo.

## Aggiornamento1b→2

CommON280 favorevole: Core0 52,7139756→45,9287388%,Core1 37,9688619→36,1972549%, media−4,2784punti,Runtime505,48→527,24giri/s. Nessuna issueCPU/fasi o errorePower,60,045s nominali/flushseparato e29finestreCPU61,030s complete. RegressioniFWproof/target/update/Tunnel/Flow normali/sanitizzate ecan/flow_threads sanitizzati passate, incluso nuovo casoqueryfresh dopoREADY/cambioboot. Comm mantenuto **provvisoriamente**ON, verificaOFFdell’insieme ancora dovuta.

**2 in corso:** source7e6e327/ON35a885fa176d28d6265c7d3cf6343dfa849069812b308affb5ec5ed31531a7b5/1446528B. Solo workerHALCAN: attesa-notifica senza timeout solo senzaTX/coda/recovery,1msoriginale su lavoro; staticdelta0, slot72B invariato, frameesistenti0delta/helper32B. UnaOTA e60s, controllerwork/core0-can-driver-idle-2026-12-19/screen.py. Fallback protetto **CommON280**, non ilvecchioOFF37bc salvoemergenza. Valutarelo stato prima di unnuovoflash se timeout. Ancora nessun esito deldriver attestato; se negativo revert solosorgenteHALCAN, conservarefallimento e passare aCANapp.

## Passi1–4 completati, passo5 Core1

CommON280 favorevole+regressioni; driveridle scartato con ripristinoComm confermato; quoteCANONfffc78c9 favorevole+regressioni:44,1286384/36,0092175%, mean−0,9941punti dalComm. RAM/frame invariati. [Report e riepilogoCore0](CAN_QUOTA_EMPTY_BOARD_2026-12-19.md). Passo5: pianoAUTO_CORE1_REMOTE_SCAN registrato prima di implementare; fallback immutabile quoteONfffc78c9. UnaOTA e60s, stessi osservatori. VerificaOFF combinata ancora dovuta.

## Esito finale del giro

Passi1–4 completati conComm equote mantenuti, driveridle scartato. Passo5Core1 eseguito: lockbatch scartato, ripristinoquoteONfffc confermato; nessun guadagno autonomoCore1 da questo tentativo. ConsolidamentoOFF2716e7ea sullaB confermato e60s: CPUaggregata44,7419→41,9677%, RAMstatica invariata,13gruppi normali/13sanitizzati+6concorrenti passati. Nessun nuovo readbackSDK/CI/rete/worstcase. [Rapporto definitivo di questo giro](CPU_PASS_BOARD_2026-12-19.md). PerCore1 prossimo: tempi attivi/attese/giri per fase prima di nuove varianti, come inRESUME.

## Nuovo giro Core1 richiesto successivamente

Task160/DFS registrati e rinviati,240MHz invariato. Sonda12fasi qualificata (+0,0844/+0,1982punti intrinseci), circa501giri/s; registro248µs/giro maggiore fase esclusa attesa. Maschere vuoto scartate:126µs/giro ma713giri/s eCore140,2455%; sorgente revertito. RitornoOTAsonda in timeout, controllo sola lettura in timeout; recuperoUSB richiesto prima di altroflash. [Stato vincolante di ripresa](RESUME_2026-12-19.md) · [Sonda](CORE1_PHASE_BOARD_2026-12-19.md) · [Tentativo](CORE1_REMOTE_EMPTY_REJECTED_2026-12-19.md). Nessuna nuova ottimizzazione funzionale mantenuta in questo giro, nessun criterio originale chiuso.
