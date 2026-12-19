# Altre areeCore0: priorità basate sui dati —19 dicembre2026

Analisi richiesta dall’utente dopo recuperoUSB e approvazione dei buffer vuoti. GuardiaTunnel ora mantenuta dopo provaOFF e regressioni, immagine37bc/44,7419%aggregato. L’obiettivo operativo50%Core0 è vicino nell’ultima misuraON, **50,83275%**, ma non dimostrato sull’OFF e non sotto carico multi-scheda/applicativo. Scalabilità del prodotto ancora da qualificare.

## Consumo perattività osservato

Fonte: candidataONee4c3bc8/source56dd418, ora stessa logica della guardia mantenuta, flagsCPU/RX_COMPARE ON/CAN_PROFILE OFF. Non sono percentuali del prodottoOFF, né costo puro di singole funzioni. ContatoriSDK possono attribuireIRQ al task; finestrecore/task non perfettamente coincidenti. TaskRuntime38,0239% è suCore1, non incluso in questa tabella. TimerSDK circa0,60% con affinità nonriportata dal registro: non assegnare arbitrariamente alcore dai soli record.

| Attività con affinitàCore0 verificata | % di un core |
|---|---:|
|CAN applicativo: clock/routing/discovery/budget|26.2572%|
|Comm: Flow/USB comandi/settings/topologia/OTA|14.4603%|
|DriverCAN: codaTX/deadline/recovery|3.0936%|
|Safety/Power|2.9837%|
|System/health/diagnostica/LEDmanager|1.3667%|
|WorkerLED|0.8380%|
|WorkerI2C interno|0.6721%|
|WorkerUSB|0.5656%|

[Valori originali](evidence/2026-12-19-core0-tunnel-r2/comparison.json). Le attivitàSDK/finalizzazione assenti non vanno conteggiate comezero assicurato in ogni carico. Il totalepercore viene dagliidlecounter, non dalla normalizzazione dei task.

## Priorità1: distinguere cosa costa dentroComm

Quota14,46% è rilevante e meno scomposta delCAN. Lettura codice identifica percorsi da misurare **prima** di promettere guadagni:

- DispatchUSB/protobuf e gestioneTX: `flow_channel_on_usb`, `flow_tx_flush`, sottoscrizioni e log. Flush evita già la copia quando non c’è un pacchetto selezionato; non ipotizzare un’altra copia vuota senza disassembly/dati. Priorità, pin dei pacchettiparziali, backpressure, ACK/dedup/epoch e deliveryreceipt intatti.
- `topology_discovery_comm_round`: confronto della topologia a ogni giroComm, snapshot/refreshlocale, confronto e pagine congelate. Può beneficiare di un percorso “input noncambiati” solo se tutte le generazioni/prove/scadenze sono coperte; memoria dipeer/variazioneversione non possono essere saltate. Non confondere programmaEMPTY con topologiasalvata assente.
- `settings_comm_round`:19lock perchiavi anche non-dirty. La precedente variantebatch è stata scartata sul consumo complessivo: non riapplicarla come guadagno certo. Utile un confronto controllato o una misura del sottopercorso prima di nuove cache/bitset.
- Piccole verifiche di Safety/righe/persistenza e statoOTA: preservare proprietari e commit. Non disabilitare servizi quando inattivi; evitare soltanto elaborazioni equivalenti dimostrate inutili.

Prossimo strumento consigliato: sonda temporanea campionata perblocchiComm, defaultOFF, abilitazione reversibile nello stesso binario e confronto del costo intrinseco, logfuorilock e RAM/stack misurati. I tempi trascorsi includono preemption/IRQ: individuano candidati, la selezione resta sulla CPU reale. Registrare piano/protocollo/decodifica prima del codice. Non viene qui introdotta alcuna sonda o nuovaAPI.

## Priorità2: workerCAN e risvegli senza lavoro

Il workerHALCAN chiama `can_pump` e attende una notifica con timeout1tick anche a coda vuota. È un candidato preciso a un’attesa senza timeout **soltanto** se non esistono TXattive/inqueue, recuperobusoff o completamenti da elaborare. Su lavoro attivo/ripristino conservare esattamente il giro1ms, abort una sola volta e proprietà del descrittore fino all’IRQ; RXhardware/ISR/receiver sempre attivi. Nessun servizioCAN spento o cambiamento del bitrate/timeout.

Audit delle sorgenti attuali: nuovo enqueue chiama xTaskNotifyGive dopo ilrilascio delguard; TXdone e state_changed notificano daISR. Le notifiche sono latched prima dell’attesa: un’implementazione deve provarne la corsa “enqueue dopo controllo-vuoto prima della wait”, non svuotarle alla cieca. RX consegna direttamente alla codaapp e non richiede ilpump TX. Computare l’eventuale work_pending nel ciclo17slot giàesistente, senza duplicare scansioni/lock o inserire una seconda cache.

Rischi: lostwake, dormire con deadlinependente, busoff nonrecuperato, extraoverhead a pienocarico. Coda16+1hardware,16risultatitracciati, guard/SDK/assert/WDT/stack4096 devono restare invariati. Sono verificabili con il can_driver esistente che compila il vero sorgenteESP contro un confineSDK; aggiungere casi delle notifiche/timeout e mantenere i casi diownership/abort/recovery. Sono regressioni, non misureCPU simulate.

La quota3,09% è l’intero worker, **non un risparmio disponibile garantito**. Nel banco a scheda singola i frame possono restare attivi per assenzaACK: il ramo-vuoto potrebbe essere raro. Prima di attribuire beneficio verificare quanto è inattivo o confrontare fisicamente un’unica variante senza togliere traffico. Con peer reali il profilo cambia. Questa è una proposta analizzata, non un esperimento implementato o già approvato con esito positivo.

## Priorità3: DMA/periferiche, con vantaggi e risorse espliciti

LED usa già RMT, quindi la CPU è libera durante il segnale; nel driver corrente `with_dma` non è impostato e il taskLED pesa0,84%. Ilsoc_caps della toolchainESP32S3 corrente dichiara SOC_RMT_SUPPORT_DMA=1: un esperimentoTXDMA è tecnicamente da valutare, preservando il reset300µs, colori16LED, completamento e recuperoerrore. Misurare prima interrupt/copie, canali condivisi e memoriaDMA interna necessaria; non promettere che recuperi l’intera quotaLED o che migliori l’insieme. Nessuna modifica applicata.

I2Cinterno0,67% eUSB0,57% sono quote minori. Il controllerCAN trasmette già in hardware; DMA non sostituisce le macchine a stati dei protocolli. AcquisizioniRMT/SPI eapplicativoutente richiedono un banco con segnali reali: il loro futuro carico non è rappresentato daEMPTY. Safety2,98% conserva10Hz e le misureextra approvate; non ridurre ulteriormente protezioni per raggiungere un numero. NessunDMA viene inserito sulla sola base del volume di copie eliminato.

## Metodo e limiti

Una variante, build/audit prima diOTA e60s fisici con riferimento coerente, stesso banco/flag/carico; controllare ancheCore1/RAM/errori, preservare fallimenti e ripristino. Poi regressioni mirate e conferma della versioneordinariaOFF. Delegaautomatica ancora valida fino a interruzione esplicita, ma ogni impatto/perimetro va registrato prima. Nessuna nuova implementazione oltre alla guardiaTunnel è compresa in questo rapporto. RequisitoCPU<5%, picchi/worstcase, rete multi-scheda e qualifica di tuttefunzioni restanoaperti.
