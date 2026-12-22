# First-step1+15: provato sulla scheda e scartato

22dicembre2026, B solaUSB/no matrice/no carichi, controlliTrue/True, porta mantenuta.
Controllo1faafe/boot318 contro candidato161576/boot320, stessi asset e flag salvo
first-stepON; indicebusOFF,finalizer1ON,Q16 e diagnostica compilata/gateOFF.
30s singolo1ms+30s concorrente1/10/100ms. Nessuna lettura debugger nelle finestre.

| Ritardo aggiuntivo | Controllo | First-step |
|---|---:|---:|
| Singolo1ms mediana/p99/max µs |238/504/648|249/521/1099|
| Singolo oltre+1ms/1000 |0|1|
| Concorrente1ms mediana/p99/max µs |270/742/1059|278/735/1292|
| Concorrente1ms oltre+1ms/1000 |1|2|
| Concorrente10ms max µs/oltre+1ms su200 |1148/2|620/0|
| Concorrente100ms max µs/oltre+1ms su50 |763/0|1157/1|
| Compute iterazioni/s |27761,82|26821,18|

Peggioramenti sul requisito1ms e throughput−3,39%: nessuna adozione.
Nessun anticipo/drop/reset; Stop/Delete,pausa/debug/INFO/16righe e archivio22
preservati. SDK confermata,End6,02s. Delta0RAM/IRAM/frame,+272Btesto;
8gruppi ASanUBSanON e2OFF passati. Il primo fallimento host conservato riguarda
il fixture di test: topic non dichiarati,poi corretti prima del buildSDK.

Separata cattura18s/gateON con assetdiagnostico diverso (non confronto prestazionale):
wait557/epoch5,1660µs totali,450finoReady e1210dopo. AltriVM663µs,manutenzione e
checkpoint sovrapposti; non sommare gruppi annidati. Row witness206 diverso,28µs:
non attribuire questa finestra al lock righe. Lettura aggregata12,5ms,core ripresi;
lo script ha poi referenziato un campo heap rimosso: errore originale preservato,
lettura validata separatamente senza ripeterla. Reset normale320→321 e10s salutari
prima di altroOTA; nessun dump privato incluso.

Ipotesi successiva: il filtro served distingue il PT,non la singola attesa;
può rimandare una nuova attesa già scaduta dello stesso PT. Piano reentry separato,
first-stepOFF. Nessuna nuova tolleranza,qualifica worstcase o criterio originale chiuso.
