# DEC-PRECISION-FLASH-MINI-TRACE

La varianteB(status-checkSDK) ha normale35450attese/7,803075µs medio/113max/1oltre100 e stress35262attese/8,726249µs medio/1496max/49oltre100/13oltre1000;8casi programma/rollback PASS,zeroanticipi/crash. Prima di cambiare altra logica occorre separare IRQ→programma pronto da pronto→time_now e rilevare il servizio in corso.

## Sonda limitata, non modifica funzionale

Nuovaflag defaultOFF SBB_DIAG_TIMER_RESIDUAL_MINI, soloESP32S3/R2 e incompatibile con gli altri osservatori. Profilo funzionale esattamenteB: margine64,PMIRAM,SDKsuspend/status-check,tSUS50 e protezioni/capacità invariati. Per evitare il costo delle sonde precedenti: una struttura volatile≤128B e tre piccoli helperIRAM, più timestampIRQ nella callback. Nessun task/coda/lock/log,nessun codice utente inISR. Dati scritti solo daRuntime e dal suo IRQCore1; lettura esterna solo dopoStop/Delete/radioOFF.

La sonda si azzera SOLO al caricamento riuscito di un nuovo programma, prima di Start e con il precedente timer cancellato dal normale percorso. Non si azzera aUnload/Delete: la cattura resta consultabile dopo la prova. Fasi aggiornate solo nel roundRuntime; ready registra scadenza,IRQcorrispondente e timestampprima della ripresa; time_now registra il valore ORIGINALE già acquisito. Nessuna origine del tempo spostata. Massimo e conteggi della sonda devono essere confrontati con la fixture; casi senzaIRQcorrispondente/attesa giàscaduta restano dichiarati,non attribuiti artificiosamente.

La fase più lenta e la decomposizione sono diagnostiche: i timestampaggiunti perturbano tempi e distribuzione,non sono miglioramento né qualifica. Cap codice/letterali/padding8192B non aumenta: contare tutti23simboli precedenti, trehelper eINTERAcallbackIRQ(anche la parte giàpresente). Callback normaleIRAM_ATTR invariata a flagOFF; a flagON selezione esplicita dafragment perconteggiouniforme. Se non rientra,noncaricare. Stack aggiuntivo≤64B,nessuna riduzione stack/buffer,DRAMdiagnostica≤128B.

Build/hash/deltaSDKidenticoB/auditLED+IRAMesatto,OTAappSDKconfermata. Stessa preparazione8casi programma/rollback e60sflash con3uploadinattivi;PoiStop/Delete/radioOFF e singolaletturaJTAGlimitata della struttura e dell’hashapp,nessun’altra RAM. Subito dopo normaleOTA B confermata perripristinare watchdogSDK; niente prove normali dopoJTAGprima delritorno. Ripristino3ca semprepronto; nessun eFuse/key/bootloader/full-erase. L’utente ha autorizzato esplicitamente le modifiche necessarie sul timing; il piano è registrato prima del codice.
