# Indice bus su R2 senza osservatori — scartato

Piano R2 registrato prima di configurare. Immagine 5975205a53c74343abf232b1ef034de7abada558b7136bd4d5513227c5563d45,
ELF792be2094acb84f10eee7025b7d5fc13907835ac28b93bc0e336124d4105c235.
Stesso profilo di cc2f, un solo flag aggiunto nei veri comandi: indice bus ON.
Nessun osservatore temporaneo. SDK boot332 confermato; una B, sola USB, INFO.
+1024B statici,+340B testo,no IRAM; totale contro25d53 +2208Bstatici,+12784Btesto,
+1280BIRAM. Config SDK identica, audit compiler/IRQ/risorse passati.

60s MCU,30s assoluto1ms+30s concorrenti1/10/100ms, stessi pacchetti e seriale.
Singolo1000:mediana217,p99485,max561µs extra,zero oltre+1ms/anticipati.
Compute34585,55iter/s contro32587,95 e32592,93:circa+6,1%.
Concorrente1ms1000:mediana216,p99521,max636,zero oltre+1ms.
10ms200:mediana200,5,p99615,max1563,UN campione oltre+1ms.
100ms50:mediana213,5,p99454,max454,zero oltre+1ms. Nessun anticipo/drop/reset;
lifecycle e cleanup passati, righe isolate, INFO e archivio conservati.

**Scartato**: il throughput più alto non compensa un nuovo sforamento della
scadenza di confronto. Non dimostra causalità del raro evento, ma non soddisfa
il criterio per mantenere la variante. VM07/32/sonda memoria non ripetuti su una
variante già esclusa. Ripristino ordinario esatto del riferimento sperimentale
cc2f richiesto nella sessione71/comando17; verificare result prima di attestarlo.
Nessun default/main/tag/nuovaCI o criterio originale chiuso. Tutti i tempi sono
ritardi aggiuntivi, non durata totale o bound garantito. Nessun raw dispositivo.

## Ripristino confermato

OTA ordinaria cc2f completata in75,36s,FirmwareEnd5,45s,SDKconfirmation osservata. Successivo controllo readonly10s:boot333,Idle/Standby,16righe isolate,INFO e archivio22/boot311invariati. Nessun reset o programma utente eseguito dal recupero. Questa è la board corrente finché un successivo risultato non dimostra altro.
