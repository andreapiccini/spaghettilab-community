# DEC-DEADLINE-TASK-ATTRIBUTION — sola diagnostica

Delega timing21dicembre, diagnosi del requisito aggiuntivo≤100µs. Prima del
codice: correggere l'ambiguità della sonda prima di attribuire altri ritardi.
Le vecchie tracce restano Core1-wide e non vengono rinominate Runtime-only.

Variante normale899f:35291misure,mediaextra36,817µs,max287µs,1745oltre100µs,
0oltre500/800/1000 e0anticipi. Beneficio misurato, obiettivo100µs non raggiunto.
Il bloccoFlow1531µs è nello stesso intervallo del worst precedente, ma la
sonda dei lock non distingue Runtime dai taskSDKCore1: non basta a dimostrare
il task bloccato. Evitare ulteriori cambi funzionali basati su tale equivalenza.

Cambiare solo l'osservatore compilatoDIAG_DEADLINE_TRACE: filtrare i campioni
hal_lock con il taskhandle Runtime già pubblicato da hal_runtime_receive,
senza nuovo stato/task o accessi alle code. Per le varianti nonR2 mantenere
il filtroCore1 storico. Aggiungere4B atomici diagnostici per il task interrotto
dal GPTimer: salvati prima della pubblicazioneIRQ; confronto coerente con
il task che esegue resume, flag16 nel record worst=IRQ su quel taskRuntime.
Flag8 resta IRQ fresco/coerente. Il backendSIM non simula taskSDK e lascia0.

Non leggere stack o chiavi; solo identità interna, non esportare handle nelle
notepubbliche. xTaskGetCurrentTaskHandle è supportoSDK già verificato inIRAM;
verificare il percorsoISR e budgetIRAM≤8KiB prima della prova. Nessuna modifica
quandoDIAG èOFF, nessun formatoFlow o persistenza, nessuna priorità/soglia.
Una60s strumentata, Stop/Delete/radioOFF, soli4record, restore normale0626 e
guardia dopoJTAG. Distinguere fase trascorsa e CPU: una fase può includere
preemptionSDK. Non promuovere i tempi strumentati a prestazioni normali.

## Esito consolidato della sessione25dicembre

Correzione diagnostica conservata, compilataOFF nel firmware normale. SondaRuntime-only valida, IRQflag31 e pubblicazione242µs nella stessa finestra. Nessuna CPUesclusiva dedotta dalla sola durata di fase.
