# DEC-CORE1-PHASE-PROFILE-20261219

Piano registrato prima di implementare. L’utente richiede ora costo delle singole fasi e giri/s per ridurre il lavoro di base di Core1 senza applicativo; le prove160MHz e clock adattivo sono rinviate. Delega temporaneaCPU/RAM della sessione attiva; mantenere240MHz. Baseline ordinariaOFF2716e7ea, ultima diagnostica coerente44,1286/36,0092%, Runtime533,29giri/s. Il precedente lockbatchCore1 è scartato: non reintrodurlo.

## Sonda e contratti

Nuovo flag SBB_DIAG_RUNTIME_PROFILE defaultOFF, richiede CPU_PROFILE e RX_COMPARE. Solo contexts.c, CMake e ID append-only in definitions/system.yaml; nessun nuovo task, coda, allocazione, API Flow o modificaSDK. Stesso ordine/call count di tutte le funzioni. Separare scheduler_wait_us dal risultato di hal_queue_receive senza cambiare argomenti o semantica. Misurare1giro su16, fuori lock applicativi, con hal_time_us.

Dodici fasi: politica attesa scheduler; attesa effettiva queue_runtime; completamento/shutdown/IRQ; registro prima; debug; scheduler; registro dopo; I/O; meter; generator; righe; program-manager. Somme di tempo trascorso, comprendono preemption/IRQ: non sono CPU esclusiva. Attesa richiesta e risvegli su completamento registrati sui soli campioni. Contatori giri/s indipendenti F081 restano attivi per confrontare costo e throughput; metricheRTOS percore/task esistenti invariate.

Stato privato Runtime-owned massimo80B soloON/0B aggiuntiviOFF, nessun heap, frameesistenti<=+32B, helper<=96B e incremento annidato<=128B, stack allocati invariati. Campione/report abilitato dal livelloINFO di LOG_SOURCE_DEVICE_REGISTRY9 letto solo1/16giri. WARNING ferma solo la sonda; contare e dichiarare eventuali altriINFO della sorgente soppressi nel confronto. Tabella32 livelli salvata e ripristinata esattamente in finally.

ID append-only F087 window(seq,elapsed_us), F088 counts(rounds,samples), F089 wall(seq*16+phase,sum_us), F08A rate(seq,stride16), F08B wait(seq,sum_requested_us), F08C wakes(seq,received_samples), source9/INFO/boot6bit esistenti. Header→rate→counts→wait→wakes→12wall, sequenza27bit limitata a0x07ffffff (seq*16+11 <=INT32_MAX). Somme saturateUINT32, sentinelle invalidanti se oltreINT32; nessun wrap dei costi. Decoder rigoroso per header/cardinalità/ordine/duplicati/stride/boot/seq/counts e copertura24finestre/50s; scartare finestre iniziate prima dell’ancora, non interpolare. Timeoutdi tutte le funzioni invariati.

## Prova e scelta

AuditMCU/config/IRAM/immagine prima diOTA. UnaOTA e60s sondaferma +60s attiva nello stesso binario/boot. Altri flagCPU/RX_COMPARE/COMM ON, CAN_PROFILE OFF; USB singolaB/nopeer/EMPTY/16righe isolate,32livelli originaliINFO. Costo incrementaleON-OFF<=1punto per ciascun core, nessun reset/errorePower/lostlog/archivio nuovo. Riportare anche differenza comune versoONfffc, senza attribuirla al costo incrementale o a ottimizzazione funzionale.

Se fallisce: restoreOFF2716 conOTA/conferma e conservazione dati; niente flash cieco dopo timeout. Se passa: classifica elapsed e attesa/giri per scegliere una singola variante, scrivere il piano concreto prima del codice,60s fisici con identici flag/riferimento e controllo dei giri/s. Regressioni dopo beneficio. Non rallentare Runtime né disabilitare servizi per mostrare CPU più bassa. Confrontare eventuale maggior lavoro/s, non chiamarlo automaticamente peggioramento del costo per operazione. Mantenere solo minore consumo misurato e funzioni preservate; versione ordinaria senza sonde alla fine. Rete/applicativo/worstcase/CPU<5%/completamento106ticket restano aperti.
