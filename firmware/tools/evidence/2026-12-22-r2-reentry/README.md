# Nuova attesa dello stesso contesto: correzione sostenuta dal primo confronto

B solaUSB/no matrice/no carichi,True/True,connessione mantenuta. Candidato72f007/
ELF04fda5/SDKboot322 contro1faafe/boot318: stessa configurazione,R2/Q16/finalizer1,
indice/first-step/continuation/safepointsOFF. Una sola politica cambia: il filtro
served non esclude un PT che ha già armato una NUOVA attesa scaduta. Restano
count<=32turni urgenti da16più un ordinario,stessi controlli e rotazioni.

| Ritardo aggiuntivo | Controllo | Reentry |
|---|---:|---:|
| Singolo1ms mediana/p99/max µs |238/504/648|245/507/577|
| Singolooltre+1ms/1000 |0|0|
| Concorrente1ms mediana/p99/max µs |270/742/1059|277/725/927|
| Concorrente1msoltre+1ms/1000 |1|0|
| Concorrente10ms mediana/p99/max µs |219,5/971/1148|230/882/1071|
| Concorrente10msoltre+1ms/200 |2|1|
| Concorrente100ms mediana/p99/max µs |297,5/763/763|268/580/580|
| Compute iterazioni/s |27761,82|27150,84|

Screening60s,nessun anticipo/drop/reset; Stop/Delete,pausa/debug,INFO/16righe e
archivio22 preservati. La capacità di calcolo osservata scende2,20% e le mediane
non migliorano per1/10ms: non chiamare il risultato ottimizzazione generaleCPU.
Il requisito1ms ha zero oltre+1ms in questa prova,non un massimo garantito;
10ms mantiene uno sforamento. Non dichiarare tutto risolto o adottare in prodotto.

VM07originale,600eventi/60s con fase da snapshot indipendente:600/600ordinati,
nessuno oltre±1ms,max972µs. Capacità32,10s:32/32avanzano,min10458incrementi,
Stop/Delete riusciti. Nessuna chiusura dell’intero criterioVM07 o altra riga originale.

7gruppi ASanUBSanON,2OFF,SDKON e fullSDKcon nuovo flagOFF passati;
zeroRAM/IRAM/frame aggiuntivi,testo−8B controcontrollo. Nuovo fixture riproduce
il secondo risveglio dello stessoPT entro lo stesso gruppo mantenendo l’ordinario.

Diagnostica separata18s/gateON/assetdiverso:wait630/epoch9,935µs extra,
155finoReady e780dopo,altroVM PT1 inizia52µs dopoReady eoccupa647µs;
482syscall annidate. Tutto in fase4/scheduler_round. Row witness734 diverso,
30µs; non attribuire questa finestra al suo lock né sommare tempi annidati.
Lettura aggregata15,9ms,core ripresi. Reset normale322→323 e10s salutari.
Questo porta al piano post-wake: spostare il checkpoint dopo wake_waits prima
del dispatch ordinario; nessun controllo di modulo aggiunto sulla base di ipotesi.

FlagdefaultOFF,nessun main/tag,nuovaCI o garanzia hard real-time. Prove positive
preliminari conservate,consolidamento e ulteriore riduzione del ritardo aperti.
