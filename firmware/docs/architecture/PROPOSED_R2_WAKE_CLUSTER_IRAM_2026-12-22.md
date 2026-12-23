# DEC-R2-WAKE-CLUSTER-IRAM-20261222

Piano registrato prima del codice. Autorizzazione: delega timing21dicembre,
confrontoClaude richiesto22dicembre e richiesta di procedere con prova fisica.
Decisione concordataCLAUDE-003/CODEX-005;nessuna attribuzione causale definitiva.
TicketVM-03/05/07,SCH-03,HAL-03/CTX-01,D10/83/85. Le mediee10+173,220µs,
servizi separati+199,002µs,diagnostica alterata dal layout suggeriscono una
prova di collocazione,non ancora una prova di cachemiss. Targetutente<100µs.

## Un solo cambiamento

Nuovo SBB_EXPERIMENT_R2_WAKE_CLUSTER_IRAM defaultOFF,alternativo al vecchio
HOT_CODE_IRAM. Soltantoldgen:clusterScheduler concordato,17simboli2182Btesto
in e10. Nessun cambiamento ai sorgentiC,task,priorità,stack,code,capacità,
clock240MHz,modalitàflashDIO80MHz,SDKconfig,frequenze/guardie oISA/protocolli.
Mappare funzioni esatte perarchive/object/symbol,non oggetti interi né copie
SDKomonime. Scheduler:executor_checkpoint,wake_waits,drain_commands,r2_run,
deadline_allowed. Interpreter:resume,context,count. Platform:queue_receive,
time_us,deadline_pending,deadline_ack. Mode:may_run. RuntimeServices:admission.
Rows:runtime_detach_status. Health:is_stopping. FirmwareUpdate:active.
Rimangono in flash interpreter_run_fragment,run_service,refresh/arm e dati.
Questo cluster NONrende la catena cache-off-safe e NONspostaISR/IRQflag.

## Budget e interpretazione

Massimo2816BIRAMaggiuntivi vs e10,che giàusa+1280vs25d53;totale<=4096.
Contare deltaaliasDRAM,literal/alignment al link,non solo sommadisimboli.
Nessun nuovo dato statico;stessoheaprichiesto da task/code/timer,disponibilità
internaridotta dallaIRAM. Se oltre2816togliere r2_run;seancoraoltre fermarsi.
Non alzarelimiti,nonprendereRAMdastack/buffer. Il linkpuòcambiaretestoeaddress
literals e la collocazione del resto:registrare costo/testo e controllare
che non siano migrate funzioni estranee. SDK/compilazioneCfunzionaliinvariati.

Confronto60s stessoassetb2e427... concompute suUSBsola,osservatori/hint/workerOFF,
Q16firstresume e tuttele altre opzioni e10. Media,minimo,quotaoltre100,max,
oltre1000,anticipo eprogresso compute. Soglieinterpretative fissate daClaude:
<=150µs e oltre100<70% segnaleforte;150..168ambiguo;>=168nessunbeneficiodiquesto
cluster,nonconfutazione universaledellacache. Non modificanoi criterioriginali.
Se segnaleforte ripetere una finestra identica prima di altre qualifiche.

Controlli rapidi primaOTA:SDK/flags/hash/map/costoIRAM/alias e immagine valida;
non suitecomplete prima del dato fisico. LoadStart,PauseStopDelete,isolamento,
INFO,boot/archive/crashcounter econfermaSDKcomeprecedenti. Solo dopobeneficio
regressioni/stackheap/VM07/32contesti,nonpromozioneautomatica. Se negativooerrore
ripristino artefattoe10esatto+confermaSDK e salute10s. Nessunmain/tag/eFuse/erase.
Codexunicooperatorehardware;Claudeproponeeleggerisultati;resocontoaAndrea.
