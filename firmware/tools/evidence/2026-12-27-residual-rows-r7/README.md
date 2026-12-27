# R7 — localizzazione residui sul candidato R6

Diagnostica fisica di60s,stessa fixture fd32c056 e due radioREADY. È una sonda,
non un'ottimizzazione:38.401attese,media7,218093µs,max53µs,709oltre10,5oltre40.
Report594parole letto via logsolo dopoStop/Delete,senzaJTAG.8massimi validi,
354timelineinvalide contate,nessunanticipo/crash.6/8massimi attraversanoRows,
2Scheduler. Ilcallback anticipato può arrivare fra checkpending eavvioRows;
ilprossimocheckpoint trova iltimer giàscaduto. Tempi di fase inclusivi,nonCPU
esclusiva né provadi mutex/cache. Decodifica e report originali conservati.

Patch diagnostica relativa182ea79,SDKinvariato,staticdelta2936B,IRAM8181/8192B.
Sonda rimossa dal sorgente attivo;R6normale5c8ristabilita/confermataSDK,
guard41frescoPASS. Non è una garanzia per tutti i carichi o chiusura target<10.
Piano e spiegazione in docs/architecture/TIMER_CAUSES_AND_PLAN_2026-12-27.md.
