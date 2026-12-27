> Riordino completato e verificato: [esiti, standard e ripresa](STYLE_CLEANUP_2026-12-27.md). Il seguito qui sotto resta il checkpoint pre-formattazione.

# Cache, interruzioni e frequenza dei picchi — checkpoint prima del riordino

Ultimo firmware installato: candidato wait/coldsplit BINc2a41a82,SDKconfermato,
prima60s normale completata;programma rimosso,radioOFF. NessunJTAG dopoOTA
normale. Owner153 esclusivo,inattivo senza altri comandi dopo15. Andrea richiede
ora riordino/stile,push e poi ripresa del timer:non avviare altre prove finché
quel lavoro non è completato. Gli artefatti pre-riordino restano congelati.

## Quanti picchi, sul firmware normale

| 60s,senza sonda | Attese | Media extraµs | Maxµs | >50µs | >80µs | >100µs |
|---|---:|---:|---:|---:|---:|---:|
|R7,riferimento fresco|37970|7,688570|96|54|3|0|
|wait inIRAM+coldsplit|38276|7,702424|77|45|0|0|

Zeroanticipi/crash/>1ms/alreadydue. Nel riferimento:uno ogni703attese oltre50,
uno ogni12657oltre80. Nel candidato:uno ogni851oltre50. Sono frequenze di queste
finestre e carico,nongaranzie. Media equivalente;massimo migliorato nella prima
finestra,da ripetere dopo riordino. Nessuna soglia di accettazione modificata:
50/80sono contatori informativi. Il conteggio precedente75910/0oltre100 resta
storico;non sappiamo quanti di quei campioni fossero oltre50/80.

## Attribuzione misurata

R6sonda version3,IRQnormalcountermax0,ultimoIRQ505cicli≈2,1µs:il filtro a
livello0 èvalidato. Nessuna modificaSDK eclock240MHz/PMoff. Nel bancoI,una nuova
cattura da86µs senza contextswitch haIRQ−65 e151µs daIRQalclockoriginale:

| Componente nello stesso intervallo | Cicli | Circaµs |
|---|---:|---:|
|I_STALL_ALL,solo livello0|26815|111,73|
|LivelloIRQ/sezioni critiche(CCOUNT−normal)|6732|28,05|
|Resto livello0|2736|11,40|
|Totale CCOUNT|36283|151,18|

Il tempo aggiuntivo è circa151−65=86µs. Non sommare queste componenti direttamente
agli86:includono l'anticipo interno dell'allarme. Il counterIALL comprende stall
codice/pipeline,literal ealtrecondizioni,**non solo cachemiss**. Il residuo non
èCPUutile puro. La misura in µs del clock e i cicli hanno punti di lettura
leggermente diversi;scarto consentito4µs,invalidi sempre conservati.

Nel bancoD,un picco83 senza contextswitch ha17,17µsDALL e37,02µs mascherati.
Non sommare I e D di campioni diversi. Calibrazione senza flush:leafFlash di
soleNOP15384→853cicli al primo/ripetuto accesso;letturaFlash4KiB143103→5484.
Mostra sensibilità alla memoria,non isolamento esclusivo del costo cacheSoC.

La sondaImax177 hauncontextswitch registrato;non attribuito a sola cache.
I/D:34081/34061campioni,32/18invalidi,31/14concontextswitch,zeroanticipi/unmatched.
La sonda perturba le distribuzioni;non èprestazione normale o nuova qualifica.

Fallimenti preservati:selectorL1cachemiss euncachedfetch restituiscono0anche
nella calibrazione:non significa zero cacheSoC(la cache non èinterna al core).
NelR4la selezioneLOG_WARNING era erroneamenteassociata a3;entrambe le prove
usavanoI e il secondoLoad sovrascriveva quel banco. R6selezionaDEBUG3,verifica
banchi distinti con le fixture. BuildR2/R5 non caricate perché oltre8KiB;R6
8182B concallback ewrapper integralmente contati. Non si sono allargati limiti.

## Correzione in prova

Unica funzione di attesa invariata spostata inIRAM:scheduler_wait_us. Spazio
recuperato separando il corpo nonvuoto di drain_commands in helperprivatoFlash:
FIFO,16comandi,callback e riarmo identici,corpo confrontato conHEAD. Il ramo vuoto
restaIRAM. Nuoveflagdefault/presetOFF,nessun algoritmo,clock,lead64 o risorsa
ridotta. +32B di frame nel solo percorso comandi nonvuoto,stackdimensioni
invariate. DRAMstatica0delta,IRAMimmagine0delta;gruppo8159/8192B.

BIN SHA256 `c2a41a82eace3c0d85f2aa282db7ae0c092d2799cb7710fc1851a4df7640398e`.
Rootlocale `work/timer-prefix-wait-cold-split-2026-12-27`;seconda60s e8regressioni
ancora daeseguire,non dichiarare consolidato. Fonte/ELF/config/overlay congelati.
Dopo riordino ricompilare lo stesso profilo,rimisurare60s e regressioni pertinenti;
non promuoveremain/tagnériaprire la checklist generale.

[Piano della sonda](../docs/architecture/PROPOSED_CACHE_INTERRUPT_ATTRIBUTION_2026-12-27.md),
[piano correzione](../docs/architecture/PROPOSED_PREFIX_WAIT_COLD_SPLIT_2026-12-27.md),
[evidenze filtrate](evidence/2026-12-27-cache-interrupts/).
