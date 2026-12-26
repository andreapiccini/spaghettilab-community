# DEC-BUS-SUBSCRIBER-SLICE-IRAM-20261225

Piano prima delcodice,autorizzazione timing e capR2totale8192B.
Controllo sullo stessoe5e2:conpublish134extra>100us/max235,senza6/max156;
medieidentiche19us. Quindi affrontare la SVC per la coda,non perlamedia.
La vecchiapublish_at intera1910B non entra nelcapresiduo;nonallargarecap.

Estrarre soltanto illoopdi consegnaalleiscrizioni in helperprivato noinline
collocato IRAM,stesso corpo condiviso in.inc per evitare doppialegica
flagON/OFF. Stesso mutex per tuttocommit/filtri/eventi/changed/masks;
caller conservaarray e metadati sullo stack. Helperusa soloindirizzitabella
acquisitiuna volta,sottolock;recordcanonici e filtri sempreverificati.
Ritorna conteggi e maschere al caller;callback/forward/wake rimangono
sincroni nello stessoordine e senza successo anticipato.

Nessuna nuovaAPI/task/coda/heap,0Bstaticiattesi;IRAM≤1280Bextra e
cap8192inclliteralipaddingobbligatorio;max96B crescita dell'interacatena
publish (caller+helper) da misurare primaflash,non96Bperfunzione.
Taskcode:NONcache-off-safe/ISR,coldrecordPSRAMrimangonoPSRAM;
nessun usoISRnuovo. Nessuna capacità/frequenza/ownershipmutata.

Riferimentob066 senzaaltrevarianti,60sassetoriginale due radioREADY.
Se overbudget/nonbeneficio,scartare. Dopo beneficio testbus ordine/filter/
eventi/capacità e regressionicorrelate,non prima qualificaestesa.
RipristinoflagOFF eimmaginecongelata,nessuna migrazione o ISA/protocollo.

Primo build respinto primaflash: GCC crea cloneconstprop nonostante
noinline,e selectorIRAMesattononlomappa. Impedire clonazione suGCC,
conservare noinline suClangSIM;ricontrollaresimbolo/map/budgetprimaOTA.
Non cambiareselector in wildcard o aumentarebudgetpernascondereerrore.
