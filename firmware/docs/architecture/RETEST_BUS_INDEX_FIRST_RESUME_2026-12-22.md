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


## Revisione R2 — riferimento senza osservatori, prima della configurazione

Il riferimento ora è cc2f2e42ca1ce1cc68adeda5b4eb0414666721c942405bb159de14b9109a320e,
ELF01af1187487d113572af88da00485c21a67b42a1311fe6f978e7fe05c1c86fd7:
clock-bracket e first-resume ON, tutti gli osservatori temporanei compilati OFF.
Primo screening fisico2250campioni: singolo max530µs, concorrenti669/639/519µs,
nessuno oltre+1ms o anticipato. VM07 originale600/600,max958µs;32/32avanzano.
Sonda memoria77,8ms/core ripresi, Runtime prefisso>=512B, worker>=2048B;
heapR2iniziale5928B e normale reset330→331 con10s salutari. Free14723/largest7680
sono contatori di startup,non heaplive. Ripetizione60s in corso separata dal build.

Il nuovo confronto cambia SOLO indicebusOFF→ON, senza reintrodurre osservatori.
BaselineSDK e pacchetti conservati; nuovo binario e nuova misura, nessun risultato
trasferito dalla vecchia prova indicea982. Costo atteso1024Bstatici/noheap/noIRAM;
totale statico stimato2208Bcontro25d53,entro4KiB,da verificare sul nuovoELF.
Stessi criteri,risorse,compatibilità e ripristino già definiti sopra. Il candidato
senza indice resta il riferimento sperimentale qualificato per il ripristino;
non promuovere indice per una mediana favorevole con regressione delle code.

## Esito R2

5975205 SDKboot332,60s:compute+6,1%,ma un10ms a+1563µs. Scartato;indiceOFF nel riferimento. VM07/32 non ripetuti sulla variante esclusa. Prove in `tools/evidence/2026-12-22-r2-no-observers-bus-index/`. Ripristino cc2f richiesto, non attestato finché mancaresult.
