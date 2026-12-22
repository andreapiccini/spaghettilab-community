# DEC-BUS-SUBSCRIPTION-INDEX-R2-20261222

Piano prima della nuova configurazione,22dicembre. Coperto dalla delega timing
ribadita dall’utente. Riqualifica sotto la nuova architettura,non adozione.

La prima prova dell’indice sotto1faafe era non conclusiva: il nuovo controllo è
first-resumea1ebab/ELF98dbe4,con due screening60s. Tutti i concorrenti entro+1ms,
ma un singolo assoluto a+1093µs. VM07originale600/600,max883µs e32/32contesti.

Diagnostica singola18s sulla stessa immagine:wait65/epoch5,589µs extra,
485primaReady e104dopo. PT1/publish178µs annidati in un frammento246µs nella
stessa finestra. Picco1093NON riprodotto; il massimo lock generale298µs è in
un’altra finestra e NON va unito a65. Non attribuire il raro picco al bus sulla
base di questa sola cattura. L’ipotesi da provare è ridurre il lavoro/possesso
mutex di publish_at,che nel percorso senza indice visita256slotPSRAM.

Nessun nuovo codice algoritmo: attivare SOLO SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX
sulla variantefirst-resume già misurata,tutti gli altri flag identici e gateOFF.
Il piano originale e i test dell’indice restano validi: capacità256,ordine fisico
callback,filtri,epoch,wake,sharing/observer e sicurezza invariati. Nessun servizio
rimosso,frequenza cambiata o nuovo task/ISR/heap. Costo1024Bstatici interni,frame
esistenti invariati e rebuild32B,testo<=1KiB/noIRAM. BudgetR2 totale static<=4KiB
contro25d53 resta valido; heap/prefissi da ricontrollare se il beneficio giustifica
la qualificazione. Non presentare i contatoristartup come heap live disponibile.

Confronto MCU60s stessiasset/USBTrueTrue controa1ebab,con attenzione a mediane,
p99,picchi,conteggi oltre+1ms e throughput,non un singolo massimo favorevole.
Regressioni bus/Scheduler/servizi e SDK/audit. Se beneficio: VM07originale e32;
altrimenti indiceOFF e dati conservati. Questo esperimento non cambia sorgenti
approvati né risolve automaticamente la precisione sotto100µs. Prima del nuovo
OTA,reset normale dopo lettura aggregata14,6ms e10s salutari. Nessun main/tag,
nuova tolleranza o chiusura dei criteri originali. Ripristino del riferimento o
consolidamento candidato solo dopo verifiche dichiarate.

## Priorità aggiornata prima del caricamento

Host10gruppi+3nativi passati nel profilo combinato,ma nessun SDK/OTA indiceR2 eseguito. La cattura IRQ anticipata5µs e la sequenza di clockHAL motivano la correzione clock-bracket prima di questa riqualifica. IndiceOFF nel candidato clock,per isolare il confronto.
