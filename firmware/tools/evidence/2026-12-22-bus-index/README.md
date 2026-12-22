# Indice sottoscrizioni: beneficio temporale non conclusivo

Candidatoa9824f/SDKboot319,controllo1faafe/boot318,stessa B solaUSB True/True,
R2/Q16/finalizer1ON,osservatori compilati/gateOFF e asset timer identici.
30s singolo1ms+30s concorrente1/10/100ms. Nessun anticipo/drop/reset; cleanup,
INFO,16righe isolate e archivio22 invariati. Nessun main/tag o criterio chiuso.

Singolo:mediana238→223,5µs,p99504→537,max648→733;compute27761,82→27671,94/s.
Concorrente1ms:mediana270→266,5,p99742→720,max1059→1045;oltre+1ms1→1/1000.
10ms:max1148→873,oltre+1ms2→0/200.100ms:max763→952,nessunoltre+1ms/50.
Il ritardo raro1ms resta, benefici piccoli/misti: nessuna adozione.

1024Bstatici,+348Btesto,noIRAM; framebus invariati,rebuild32B. Host5gruppi
ASanUBSan+6integrazione+2nativi+1OFF e SDKON/OFF passati. L’indice conserva
ordine fisico dei callback,filtri,epoch,wake e capacità256; test di slot sparsi,
riuso/ultimo slot e rimozione conservati. Nei candidati timer successivi indiceOFF.
