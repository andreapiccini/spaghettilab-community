# Comunicazioni: primo intervento del giroCPU —19 dicembre2026

## Sonda qualificata e dati

Sonda103db947, CPU/RX_COMPARE/COMM_PROFILE ON eCAN_PROFILE OFF, livelli32INFO ripristinati. Stessoimmagine/boot,60s sondaspenta e60s accesa tramite livelloSettings14: incrementoCore0+0,02534punti/Core1−0,02065, nessun altroINFOSettings nellasegmentoattivo. Static+56B soloCOMMflagON,0BextraOFF, roundComm+16B/helpermax48B, extraannidato64B;SDK240/config invariata.11testdecoder passati, nessuna issueCPU/fasi o errorePower. Non è un’ottimizzazionefunzionale: gate/layout sono comuni e la differenza complessiva versoee4 è+1,8812puntiCore0/−0,0575Core1. [Qualifica](evidence/2026-12-19-comm-profile/comparison.json).

SetteblocchiComm, tempi medi **trascorsi** inclusivi diIRQ/preemption: USB55,88µs; Safety/righe49,36; Program/Mode/Firmware787,89; CANcomm755,04; Topology/status427,49; Settings208,33; Flow555,87. Non quoteCPU pure né somma di CPU: servono a scegliere un intervento.

## Guardia di manutenzioneFirmwareProof: beneficio fisico

[Pianoantecedente](../docs/architecture/AUTO_COMM_PROOF_WORK_2026-12-19.md). Sourceedd37be, ON28008221e22153df08ecc9ef9dd577088cc273988e5b4ab444d1918ca53e48f1,1446480B. Stesso bancoB/USB/nopeer/EMPTY/16righe isolate e240MHz/config/flag/sonde uguali al riferimento103b attivo. Confronto frabinari separati, non una seconda qualificaintrinseca.

| CPU occupata | Prima | CandidatoComm |
|---|---:|---:|
| Core0 |52,7140%|45,9287%|
| Core1 |37,9689%|36,1973%|
| TaskComm, uncore |14,7120%|10,2448%|

**Core0−6,7852punti, Core1−1,7716**; media dei core−4,2784punti.60,045s nominali e flushlogseparato; contatoriCPU29finestrecomplete/61,030s, senza interpolazione. Runtime505,48→527,24giri/s. Nessuna issueCPU/fasi, errorePower, reset o nuovoarchivio; righeisolate. Program/Mode/Firmware elapsed787,89→167,81µs; anche altre fasi/task cambiano: non assegnare tutto ilrisparmio come tempo puro della singolafunzione né affermare una causacerta perCore1. [Confronto](evidence/2026-12-19-comm-proof/comparison.json).

Si evita la chiamata dalmanutentoreperiodico solo quando la provaFW è giàterminalee non ha piùlavoro. Nessun campo/state/cache/heap nuovo; helperprivato needs_round indica lavoro WAIT/HASH, **mai accettazione ovalidità**. Tutti i corpi preesistenti di firmware_proof_round/query/encode/save/init sono byte-identici: hashSHAcompleto, salute, slotrunning, trial, queryfresh/rollback restano quelli originali. Querycontinua a controllare bootmetadata quando viene richiesta. Staticdelta0B, frameesistenti0delta/helper32B, sizeofstrutturainvariato, immagine/IRAM valide. NessunSDK/protezione/capacità/deadline modificato.

## Regressioni e stato provvisorio

firmware_proof/firmware_target/firmware_update/can_tunnel/flow_channel normali eASanUBSan piùcan_threads/flow_threads sanitizzati passati dopo beneficio. Nuovo caso: provaREADY, manutenzioneferma, cambio bootslot simulato; queryfresh rifiuta ancora e non sovrascrivel’output. È una regressione, non una simulazioneCPU. La nuovaOTA confermaavvio osservata, senza SDKreadback/journal o nuovo slot/seq attestati.

CandidatoComm **mantenuto provvisoriamente nella sessioneON** dopo beneficio/regressioni, fallbackimmutabileON28008221 per ilpassodriverCAN. Prima della selezionedefinitiva serve il confrontoOFF dell’insieme: evitare doppioflashOFF a ogni tentativo come da richiestautente. Il prodottoOFFprecedente37bc/44,7419%aggregato resta disponibileperrecupero. ObiettivooperativoCore0 sotto50 superato in questobancoON, non certificazione dell’OFF/multischeda/applicativo o del requisitooriginaleCPU<5%. Nessun criteriooriginale chiuso.

## Consolidamento successivo

La combinazione mantenuta è stata verificata senza tutte le sonde temporanee: OFF2716e7ea, CPUaggregata44,7419→41,9677%, regressioni congiunte passate. [Rapporto e limiti](CPU_PASS_BOARD_2026-12-19.md). La precedente dicitura “provvisorioON” descrive il momento dello screening, non lo stato finale del banco.
