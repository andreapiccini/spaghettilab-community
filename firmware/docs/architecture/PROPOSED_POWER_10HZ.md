# DEC-POWER-10HZ-20261219 — piano approvato

Stato: approvato esplicitamente il19 dicembre2026 con «si», in risposta al
piano concreto in chat (10Hz,150ms,100–200ms,manutenzione10ms,ISR invariata).
Implementazione e qualificazione ancora da eseguire. Il 19 dicembre l'utente
richiede circa10 letture V/I e10 valutazioni di sicurezza al secondo, con
confronto fisico del core0. La conferma comprende le conseguenze sui contratti temporali descritte sotto.

## Stato e requisiti

PWR-01 richiede nominalmente1ms; osservati circa760 coppie V/I al secondo.
CTX-01/SAF-01 eseguono Safety a ogni timer1ms e completamento, circa2520/s.
`power_last_reading` rifiuta campioni oltre3ms; il completamento della coppia
V/I ha anch'esso un limite3ms, attualmente la medesima costante. SAF-01 azzera
la continuità con gap oltre3ms e filtra sovraccarichi oltre10ms. Nessuno di
questi requisiti originali viene dichiarato soddisfatto dalla nuova politica.

## Proposta concreta

- Coppie V/I nominalmente ogni100ms, nessun recupero a raffica di cicli persi.
  Conversione INA226 e soglie elettriche/hardware restano invariate.
- Separare durata massima della coppia (3ms, invariata) da età massima dello
  snapshot (150ms). Misura assente/errata o scaduta continua a impedire energia.
- Valutazione delle soglie solo su nuovi campioni, nominalmente10/s; la prima
  misura sopra limite produce WARNING, la seconda consecutiva sopra limite
  separata da circa100ms produce TRIPPED. Campione normale o gap oltre150ms
  interrompe la sequenza; non si accumula tempo rileggendo lo stesso campione.
  Questo sostituisce la garanzia software10ms: un sovraccarico persistente
  può richiedere circa100–200ms più jitter, e impulsi tra campioni possono
  sfuggire al controllo software. Nessuna garanzia fisica dedotta.
- Timer del contesto Safety10ms e attesa massima20ms, invece1ms/2ms, per
  heartbeat50ms, richieste, configurazione, isolamento e rilevamento dati
  scaduti. La manutenzione resta circa100/s: portarla a10/s contrasterebbe
  con il controllo di vitalità50ms e rallenterebbe le richieste.
- Completamenti e interrupt gestiti appena ricevuti; il taglio EN nella ISR
  e gli alert hardware rimangono immediati e indipendenti dal campionamento.
  Controlli di abilitazione/recupero restano obbligatori a ogni richiesta.
- Nessuna modifica a task, core, priorità, code, stack, watchdog, protocolli,
  boot o SDK. Nessuna modifica implicita alla sonda diagnostica R2 pendente.

## Moduli, compatibilità e documentazione

Interventi locali in `middleware/power/power.c`, header `power.h`,
`middleware/safety_supervisor/safety_supervisor.c`, `app/entry/contexts.c` e
relativi test. Valutare i chiamanti di `power_last_reading` e richieste Safety
prima dell'implementazione. Preservare proprietà I2C, dati/token fino al
terminale e macchine a stati esistenti. Contratti temporali documentati in
README architettura, IMPLEMENTATION_NOTES e guida di ripresa; specifiche
originali immutate, deroga esplicita collegata a PWR-01/SAF-01/CTX-01.
Nessuna migrazione di dati o cambiamento del formato Flow. Le vecchie prove
restano storiche; non riattribuire i loro esiti alla nuova politica.

Alternative: mantenere1kHz e profilare prima; diminuire solo acquisizioni
lasciando timer1ms (riduzione incompleta); rallentare tutto a100ms (escluso
per heartbeat e reattività). Non abbassare soglie elettriche né disattivare
protezioni per ottenere una CPU inferiore.

## Dettaglio di implementazione delle richieste

Le richieste già ammesse svegliano Safety con HAL_OPERATION_WAKE sulla sua
coda esistente; dopo consegna del risultato viene emesso un altro avviso per
far avanzare le richieste già in attesa. Ogni round conserva il lavoro limitato
esistente. Se la coda degli avvisi è piena, non si annulla una richiesta già
ammessa: il timer10ms costituisce il recupero. Nessun payload/token trasferito
nell'avviso, nessuna nuova coda o dimensione. Le prove iniziali con solo timer
mostravano regressioni di latenza di avvio/swap/capture; questo dettaglio
conserva il servizio su evento previsto dal piano, senza allargare le scadenze
operative o i test di integrazione. Le due fixture temporaneamente estese per
la diagnosi sono state ripristinate ai tempi originali; cambia solo la prova
della cadenza periodica effettivamente approvata.

## Verifica e ripristino

Test mirati su cadenza, nessun burst, snapshot150ms, durata coppia3ms,
sovraccarico su due campioni distinti, campione ripetuto, gap, errore sensore,
alert, abilitazione/isolamento e recupero; suite SIM normale/sanitizzata e
native normale/sanitizzata, build dei profili coinvolti, controlli immagine.
Prima di scrivere sulla scheda controllare identità, immagine corrente e USB.
Misurare baseline e candidato con identica diagnostica OFF, programma vuoto,
solo USB,600s attivi e60s senza Flow: CPU aggregata disponibile, memoria,
fault, frequenza riportata e stabilità. Per attribuire un valore nuovo ai
singoli core serve una misura indipendente già qualificata o una distinta
approvazione diagnostica: non trasformare la media in misura del core0.
La R1 non qualificata non diventa la misura ufficiale della produzione.
Le protezioni elettriche sotto carico restano aperte senza attrezzatura.

Conservare immagine baseline SHA343f6ff347fc20cc31d76bdb07a21c279a6ba028945c77017451c93ef8d3673c;
ripristinarla se emergono fault, avvio/OTA anomali o perdita di reattività.
Il precedente End OTA oltre30s resta un fallimento da non ignorare. Non
allargare scadenze di aggiornamento per promuovere il candidato.


## Ordine delle prove aggiornato dall'utente il19 dicembre2026

L'utente richiede esplicitamente, per valutare un miglioramento, di modificare, compilare, caricare sulla scheda e misurare prima, rimandando le simulazioni e l'integrazione definitiva a quando l'utilità è dimostrata. Questo aggiornamento supera l'ordine originario delle verifiche sopra, senza cambiare contratti, soglie, SDK, watchdog, limiti OTA o regole di approvazione architetturale. La prova fisica è un esperimento a programma vuoto/righe isolate, non accettazione definitiva. Suite normale156/156 già passata; sanitizzata interrotta su richiesta, native non iniziate. Preservare questi stati senza promuovere i controlli incompleti.
