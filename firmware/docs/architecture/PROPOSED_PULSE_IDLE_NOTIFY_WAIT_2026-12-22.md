# DEC-PULSE-IDLE-NOTIFY-WAIT-20261222 — piano prima delcodice

DelegaattualeRAM/CPU, preservare capacità e timer. Baselinepool+retry84792cb7:
primafinestra39,2766µs,max476,0early/oltre+1ms;10sessioni/30RXtimeout riuso e
isolationpassate.89metadatiPowerfailures3/fastRetries3/failuresattive0/statusOK,
nessunSafetyhistory: recuperi reali isolati osservati, attribuzionecausaleRMTno.
RAMpostPulse24819B contro4483Boff,PSRAM92,2395%. Useraccettacirca4µsper20KiB.

## LevaCPU singola

WorkerRMTcreatolazyalprimouso, poi32guard/16job ogni1tickanchetuttiIDLE.
StatusdopoRMTsale~33→46/47%aggregato2core: indizio,nondatopercore/causaprovata.
FlagdefaultOFF SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT: localactive0 ogni giro,
altermine diogni riga sotto guard DOPOil tentativoNOTICE, se job.state!=IDLE
active1. Seactive1, ulTaskNotifyTake(pdTRUE,1) identico; se0 portMAX_DELAY.

preparepubblicaQUEUEDprimadinotificare; ISR e cancel notificano già. Notifiche
contate sono latched anchefrascansioneewait. PREPARING/RUNNING/FINISHING/NOTICE
mantengono1tick: nessunachiusuracanale, timeout,Safetycheckattiva o retrycoda
viene diradato. NonaspettarelanuovaIRQperritentareNOTICEfull. NessunanuovaAPI,
cachepersistente, task/queue/priority/stack/heap/IRAM; solounlocaleboolean.
LaCPU risparmiata èsuCore0dopo l'uso, nonprima cheilworker esista; nonpromettere
27punti dal soloaggregato. Core1sottoutente1kHzrestaunaltrocarico.

## Verifiche e misura rapida

FakeSDKdelverobackendmodellaNotificationCount ebloccoMAX, mantenendoprove
pool/cancellazione. Nuovecasi: inattivoMAX,altrostato1tick; enqueueappena prima
waitconnotifica giàpendente;100ciclirighediverse;PREPARING;NOTICE/deletionfull.
DefaultOFFesistentepassa. ModellocontaWake/Take, nonprova precisione fisica.

Confronto dueimmaginiCPUobserveridentico+skipTask: base8479logica+idleOFF e
candidato+idleON. SDKconfig/clocks/protezionifissi,IRAM7424(max8192),massimo
192Bdiagnosticicomunientrambe. Perogniprofilo circa60stotali:16sIdlecold,
RXwarmupcirca9s e2swarm,32sIdlepostRX. Usarefinestrepercoreinteramente incluse
nellefasi (min10scold,20spost,almeno4/8finestre),range/coverage/lostespliciti.
Sono duesottofinestre diunscreeningda1minuto, NON60ssteadyprefase oproduzione
senzaobserver. Ifcoverageinsufficiente, preservarefallimento ecorreggeremetodo
primadinumeri. NoSDKbuild/GDBnellefinestre e stessicarichi/perms/Flowpolling.

SeCPUbeneficioreale dopoRX, buildsenzaobserver e una60s timeroriginale **dopo
RX**, distintadalleriferimenticold; poiVM07/32/analogico eheap/D59. Sepeggiora
funzioni/timer, ripristinoesatto8479(oppure410asepianoPowerinprova). Nonadottare
perunnumeroaggregatosolo. ProtezioniPower150ms/3ms/twofail sempreimmutate.
Questa modifica nonsostituisceilboundedretry e nonprovaassenza errori fisici,
néqualificaTXelettrico.Datatimer/reporttuttefinestre, nomain/tag/release.
