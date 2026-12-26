# DEC-PRECISION-VM-TABLES-DRAM

## Dato che orienta la prova

Sonda SDK-CACHE-PROBE fisica60s:34577attese,10,692281µs medi,1968max,90oltre100/22oltre1ms,zeroanticipi/crash. Generazione9frozen,123chiamateSDK osservate,ZEROinvalidazioni(true); wallmax203µs aMCU24.448872s,mentremaxTimer a54.571830s. Fixtureinizia19.429357s: maxSDK a+5.019515s,Timer a+35.142473s. Quindi inquesta prova il picco maggiore non coincide conuna invalidazioneSDK: falsificata l’attribuzionediretta precedente. IlwallSDKincludeeventuale preemptionCore0,nonèCPUpuro. Resta compatibile conlettureFlash dell’esecutore/datiVMmentreFlashèoccupata,nonèancorauna prova dellasingolalettura.

## Esperimento di sola collocazione

Flag defaultOFF SBB_EXPERIMENT_VM_TABLES_DRAM, soloBoard/R2,baseB senzaMAPrelease/FAST/MINI/cacheprobe. Muovere SOLOopcode_table(1280B),service_count(4B),service_table(608B) daFlashrodata aDRAM tramite ldfragment noflash_data. Zero generazione/modifica manuale degli artefattiISA,zero nuovecacheAPI/task/code;gli stessi oggettiCconst,ID/layout/errori/protocolli immutati. Le stringhepuntate daServiceInfo restanoFlash: non dichiararetutto cache-offsafe. Bytecode,capitoli ealtre funzioniVM restanoFlash.

BudgetnuovoDRAM≤2048B inclallineamenti,datoesplicito:riduceilheapinternorispettoBcirca1,9KiB,PSRAMinvariata. Nessun buffer/capacità/frequenza/stack/protezione/soglia cambiati. IRAMimmutata ecap23simboli/letterali/padding7783≤8192. SeRADIOallocfallisce oregrediscenormale,ripristinare. Prima del codice piano registrato nelladelegatiming: non èadozione eicostiRAMvanno valutati conbeneficio reale.

ManifestSDKidenticoB,unica macro nuova,indirizzi/size3simboliDRAM,contenutoopcode/countidentico erigheServiceInfo/corrispondenti stringhetipoidentiche alriferimento(conrelocazionipuntatoriammesse). AuditLED,OTAconfermata dopo obbligatorioritornoBdelprobeJTAG.8casiprimingslot,60snormale e60sflashstessafixture/primi5sinclusi/3uploadinattivi. Guardaremean/max/count/early/math eerrori;nessunaqualificalungaprimadelbeneficio. Seutile,qualificafunzionalemirataADC/digitalconradio,debug/VM/rollback eRAMlive;altrimentipatchdatiOFF eripristino3ca/B. Niente eFuse/key/bootloader/full-erase/main/tag/release.
