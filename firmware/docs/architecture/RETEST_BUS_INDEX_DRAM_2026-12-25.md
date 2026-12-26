# DEC-BUS-INDEX-DRAM-R4 — confronto dopo PSRAM scartato

Delega timing/RAM21dicembre ancora valida. Piano prima della nuova configurazione.
La variante1c2a/indicePSRAM peggiora il confronto normale:34534misure,
mediaextra47,267µs,max303µs,3064oltre100 (8,87%),0anticipi/oltre500/1000.
Controllo899f:36,817µsmedio,max287µs,4,94%oltre100. PSRAM NONadottata;
conservare la patch e tornare alla collocazioneDRAM dell'algoritmo originale.
Non attribuire la regressione alla sola latenzaPSRAM: cambia anche il layout
delle allocazioni e non è stata isolata una causa esclusiva.

Nessun nuovo algoritmo: subscription_head/next statici interni1024B come
previsti dal piano22dicembre, stesso indice e invarianti/limiti/ordine/filtri.
BusCold torna18176B, nessunPSRAMaggiuntivo. FlagindiceON, altri flag identici
a899f e nessun observer; dati statici attesi+1048Bcontro0626,zeroIRAM/task/code/
stack/nuovi buffer. Riduzione del margine interno1024B è un costo da misurare,
non un beneficioRAM. Non cambiare watchdog, clock, protezioni o frequenze.

Una60s fisica stessafixture, media/count/max e avanzamento calcolo. Se utile,
regressioni bus/riuso/capienza/ordine e acquisizioniADC/digitale con entrambe
le radio: nessuna adozione senza dimostrare margine e capacità. Se non utile o
regressivo, flagOFF e riferimento899f/0626; non tenere codicePSRAMscartato.
Il candidato senza indice resta recuperabile congelato. Nessuna promozione
della checklist20/20 o garanzia temporale universale dal solo screening.

## Esito consolidato della sessione25dicembre

SCARTATO:43,238µsmedi/max285 e8,30%oltre100, costo1024Binterni senza beneficio medio. FlagOFF nel finale.
