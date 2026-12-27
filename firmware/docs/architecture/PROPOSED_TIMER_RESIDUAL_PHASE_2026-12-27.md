# DEC-TIMER-RESIDUAL-PHASE — indagine autorizzata del residuo59µs

Andrea richiede localizzare il residuo sulla candidata20fe2cc4,poi correzione
mirata60s senza peggiorare media,CPU o funzioni. Target tutti<10µs. Base9e76912,
75591attese/media7,490191/max59/CPU90,028%/compute37296,72/s. Nessuna attribuzione
retroattiva del59 senza nuovo evento appaiato. La delega timing autonoma resta
valida; nessuna modifica funzionale prima dei dati.

Riutilizzare sonda nativa,OFF perdefault,stesse collocazioni e budget4096B dati,
8192IRAM contando callback. Marcatori Flash delle fasi Runtime e più dettaglio
solo nei round Meter/I/O: cattura,recorder,frequenza,stream,pulse e notifiche.
Collector dopo clockVM,8massimi,ring64 con32confini perrecord;freeze dopoDelete.
Intervalli wall includonoIRQ/stall/probe,nonCPUesclusiva. Nessun servizio escluso,
nessuna priorità/scadenza/capacità cambiata. SDK effettiva invariata.

60sfd32c056/CPU1Hz/radioREADY,noADC/trafficodati. DebugUSB soltanto dopoStop/Delete/
radioOFF,report+hashELF soli,chunk512B/halt50ms,poi obbligatorioOTA esatto20fe
protetto/SDKconfermato prima di altre misure. Archiviare/rimuovere la sonda prima
della correzione. Scegliere una modifica dalpercorso misurato e confrontarla60s
senza sonda; mantenere solo beneficio senza perdite. Ritorno20fe conguard se
regressiva. Nessunbootloader/QE/eFuse/chiavi/main/tag/nuovaqualifica generale.
