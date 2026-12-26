# DEC-PM-STATUS-HELPERS-IRAM — placement only

Delega timing corrente. PMroundIRAMa627:36894attese/13,777877µs medio/144max/8oltre100/peer2534094;zeroanticipi/oltre500/crash. MiglioraE8:35350/17,138557/162/25/2418997. Target100µs e10µs ancoraaperti. Diagnostica precedente mostra frammento di preparazione stato105→106 e lettura risultato106→107; PMoraIRAM chiama ancora4getterflash.

NuovoflagdefaultOFF PM_STATUS_HELPERS_IRAM richiedePM_RUNTIME_IRAM eVM_STATUS_REVISION:sposta SOLO interpreter_status_revision(10B),scheduler_execution_enabled(17B),runtime_services_generation(26B),runtime_services_status_take(218B). Stessocodice,atomiciqueuemutex eordiniimmutati. Nessun API/dati/task/stack/buffer/capacità/frequenzanuovi,nessunSDK/protezione/clock modificato. Placementordinariotask,noncache-offsafe.

PrevisioneIRAMaggiuntiva≤512B (codice271B+letterali/allineamento),static0;insieme22cluster+PM+4helper≤8192BAPPROVATI. Se nonentra, nonalzarecap e noncaricare. Exactlayoutreview27simboliincludetuttiinputtext/literal efillprecedenti;conservareancheboundconservativo. AppOTAstandard+SDKconfirmation,60sidenticofixture/tworadioREADY,guardieoriginali. Tenere solo benefici netti su media/code/progresso,poi confrontoripetuto e regressioni mirate;sepeggiora ripristinoa627. AutoseuspendflashOFF,casoflashstressrestaaperto separato,nessuna garanzia hardrealtime.

## Esito: non selezionata standalone

37583attese/13,879866µs medio/121max/17oltre100/peer2583115,zeroanticipi/oltre500/crash. Rispettoa627media13,777877/144max/8oltre100/peer2534094:massimo eprogresso migliori,ma media nonmigliora e freqpicchi raddoppia. +256BIRAM,static0,esatto8051B. Nessuna adozionepreset; prossimo esperimentonotificaIRQ usa a627 senzaquestihelper. Non sommare benefici teorici.
