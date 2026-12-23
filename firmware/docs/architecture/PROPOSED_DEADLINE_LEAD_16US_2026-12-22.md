# DEC-DEADLINE-LEAD-16US-20261222 — prova del risveglio anticipato

Stato: esperimento autorizzato dalla delega del22dicembre, ribadita dall'utente
«vediamo quanto riusciamo a scendere ottimizzando ... continuate». Piano prima
del codice. Dipende da regressioni pertinenti del22simboli senza anticipi.
Non adozione v1 né modifica delle tolleranze. TicketVM07/timing, HALdeadline.

## Obiettivo e riferimento

22simboli7036b6e5: due finestre69979attese,mediaextra68,166836µs,nessun anticipo,
una pausa21059µs ancora aperta e non cancellata dal confronto. Scadenza1ms
immutata. Prima finire screenconcorrenza/VM07/32contesti sulla stessaimmagine.

## Modifica precisa e compatibilità

Flag sperimentale defaultOFF `SBB_EXPERIMENT_DEADLINE_LEAD_16US`. Solo backend
ESP32-S3: `hal_deadline_arm` mantiene target originale ma programma la sveglia
hardware16µs prima. Se già dentro la finestra, rende pending senza riarmi ciechi.
`hal_deadline_ack`, già chiamato dopo l'ammissione, attende il target vero solo
se pending e manca0..16µs, con interrupt abilitati; poi riconosce l'evento.
Il controllo `now>=wake_us` di Scheduler rimane invariato. Nessun programma
viene reso pronto per una scadenza futura. Nessuna chiamata utente daISR.

Nessuna nuovaAPI, task/coda/stato persistente, stack, buffer o allocazione.
SIM/default non cambiano; nessun busyloop sul clockSIM statico. I controlli
Stop/Safety/ammissione già presenti dopo ack e prima deldispatch restano.
Il target64bit è già di proprietàRuntime; l'ISR non lo modifica. Bracketing
clock e tick+1 conservati rispetto alla sveglia fisica, non tolti per guadagnare.
Il risparmio massimo diretto atteso è16µs, salvolayout; non promettere zerojitter.

## Costi e rischi

Attesa attiva massima16µs per risveglio, suCore1, interrupt non mascherati.
Con1000risvegli/s costo superiore teorico1,6% diun core, generalmente minore
perché la preparazione consuma la finestra. Scadenze piùfitte aumentano il costo;
non è CPU gratis. Comandi arrivati durante l'attesa possono aspettare fino16µs,
poi passano ancora dai controlli originali. Verificare assenza di riarmi ripetuti,
turni monopolizzati, anticipi e violazioni nuove. Il vecchio piccoNVS non è
risolto daquesta prova. Verificare al link cheIRAM R2totale rimanga<=8192B.

## Prova e ripristino

Una sola build/caricamento, SDKconfig identica, stessa immagine base22+bitmap+
recordercompatto e stessoasset60s integrale con compute. Zeroanticipi richiesto;
media idealmente sotto60µs, riportaremin/max/oltre100/oltre1000 eCPU percore.
Non cambiare il test per includere solo i campioni migliori o omettere iltrial.
Confrontare con68,17µs e dichiararelayout/varianza. Se il beneficio è netto,
replica e prove concorrenti1/10/100/VM07/32; altrimenti ripristino esatto7036b6e5.
Nessun nuovo SDKsetting, eFuse/chiavi/erase, main/tag o capacità sacrificata.


## Estensione sperimentale32µs dopo due prove positive16µs

Lead16 d156782c:34970/34996campioni,medie52,981985/52,585810µs, min7,
max946/578,0anticipi/oltre+1ms. Dopo questi dati, stessa delega utente e proposta
originaleCLAUDE-007: confrontare **solo il parametro32µs** con16µs, mantenendo
la barriera sul target vero. Flag separato defaultOFF, mutuamente esclusivo
con16; nessuna modifica aAPI/heap/capacità/ISR. Lo spin rimane conIRQabilitati,
ora fino32µs, boundteorico3,2% diCore1 a1kHz. Non è CPUmisurata e il costo va
consolidato prima dell'adozione. Nessuna garanzia contro il piccoNVS.
Una build+OTA+60s,zeroanticipi obbligatorio. Un guadagno intorno adaltri16µs
èatteso, non promesso. Ripristino esatto d156782c se nonconviene;7036rimane
riferimento senza attesa anticipata. TettoIRAM totale8KiB invariato.


### Chiarimento costo multi-contesto — revisioneCLAUDE-018

1000risvegli/s significa **totali**, non1000perogniPT. Con32contesti1ms sfasati
il boundaritmetico16µs×32000 è51,2% diun core; con32µs arriva102,4% prima di
considerare sovrapposizioni e capacità, quindi non è un carico sostenibile come
limite garantito. Non interpretare questi prodotti come misura reale: prelude,
accorpamento e scadenze giàpassate possono consumare la finestra senza spin.
Richiesta la prova32contesti sul candidato utile, includendo lavoro completato,
oltre alla misuraCPUpercore prima di adozione. Nessuna garanzia di margine da
soli boundteorici. CMakeesclude il vecchio burst che nonricontrollaammissione
immediatamente dopoack; nel percorsoR2 la guardia successiva è verificata.
