# DEC-R2-DEADLINE-CONTINUATION-20261221 — approvato

## Problema dimostrato e requisito

La finestra critica approvata misura929µs aggiuntivi:225µs fino aReady,704µs fino
alla ripresa.526µs sono nel frammento di un altro contesto,di cui396µs in3syscall;
la più lunga è publish,289µs (PT2,PC226). Sono tempi annidati,non additivi e non
CPUesclusiva. La chiamata può includere attese/preemption: il solo dato non
attribuisce ogniµs a un lock o a lavoro CPU.

Il confronto8istruzioni è già autorizzato nel pianoR2 ed è stato provato senza
le nuove sonde: relativo1/10/100ms0/1250oltre+1ms,ma VM07periodico100ms fallisce
432/600,max2479µs. Controllo esattoR2core0Q16,samepackage/phase/SDK/clock:
600/600entro±1ms,max684µs. ConQ8nessun evento perso (600inordine),ma pubblicazione
ritardata. Q8 NON adottato. [Prove](../../tools/evidence/2026-12-21-r2-quantum8/README.md).

Nel pacchettoVM07,dopo wait_until: JMP,LOAD,PUSH,ADD,DUP,STORE,PUSH,SWAP,
poi SYSCALLpublish (nona istruzione). Q8 torna presto alla prima istruzione,
ma il contesto perde l’urgenza prima della pubblicazione e torna in concorrenza
col ciclo busy. R2attuale consuma l’urgenza nel primo frammento: la continuazione
non conserva la scadenza. La correzione deve rispettare **sia ripresa sia evento
osservabile**,non sostituire il secondo requisito con una misura del primo.

## Modifica proposta

Solo variante sperimentale/defaultOFF che richiedeR2. Un contesto già dichiarato
scaduto dal percorso esistente conserva la priorità per la **continuazione dello
stesso turno logico**, finché avviene uno dei seguenti confini:
- attesa esplicita,HALT/errore,uscita o YIELD esplicito;
- esaurimento del limiteD10,sempre1000istruzioni complessive;
- Stop,Pause,configurazione/aggiornamento,fault o cambio programma/epoch.

La semplice sospensione per quantum o avviso non azzera né scadenza né budget.
PC,stack,risultati e contatori restano quelli autorevoli già presenti,senza copie
VM. Pause ritira l’urgenza; Resume conserva PC/budget e segue il percorso ordinario
se non arriva una nuova scadenza,senza contare il tempo di debug come garanzia.
Nessun nuovo tipo di evento acquisisce priorità: solo le scadenze già ammesse.

Ogni gruppo resta limitato a una visita per ciascuno dei32contesti,inizialmente
Q8; tra gruppi avanza il frammento ordinario previsto daR2. Nessun loop illimitato
che consumi tutte le continuazioni saltando servizi o manutenzione. EDF ed equità
tra pari conservati. Il percorso ordinario deve rispettare i tag ancora attivi:
non cancellarli prima di eseguire un turno pieno né rimandare la continuazione
urgente dietro1000istruzioni busy. Fuori dalle scadenze,il lavoro ordinario mantiene
il proprio budgetD10 e non viene limitato globalmente a8istruzioni.

D85/Stop/epoch/modalità/isolamento e debug si ricontrollano ai confini esistenti;
un tag non autorizza mai a saltare controlli o eseguire prima della scadenza.
Nessuna preemption a metà syscall o aggiornamento. publish rimane sincrona con
stessi risultati/errori/ordini: non vengono eliminati eventi né rese asincrone
funzioni in questa revisione. Una singola syscall lunga resta un limite residuo.

## Impatto, compatibilità e limiti

Nuova durata dello stato di scheduling e arbitraggio: AGENTS.md richiede
conferma prima del codice. Scheduler,r2_run/dispatcher/round,lifecycle e test;
eventuali adattamenti privati al contratto Interpreter già approvato solo se
necessari a distinguere sospensione da chiusura del turno. Nessun nuovo messaggio
Flow,ISA,formato persistente,slot,task/core/priorità,clock,buffer o stack.

Riutilizzare urgent_time/bitmap e logical_open dove possibile. Massimo8Bstatici
aggiuntivi,zeroheap/task/code,frameesistenti≤+32B,testo≤8KiB,IRAMinvariata;
entro tettiR2 complessivi4KiBstatici/12KiBheap/64KiBtesto/4KiBIRAM/app1536KiB.
Heartbeat/watchdog,soglie e timeout di sicurezza invariati. Fermarsi se il budget
non basta,senza ridurre stack/capacità o allargare criteri.

## Verifiche e accettazione

1. Test mirati: callback con pubblicazione dopo la nona istruzione,continuazione
   oltre8,limite1000anchecondebug,32scadenze,progresso del lavoro ordinario,
   Wait/Yield/Pause/Stop/Swap e assenza di tag obsoleti; nessun evento anticipato,
   perso o duplicato. Nessuno stato utente o risultato viene rieseguito.
2. SDKON/OFF e auditbudget/configurazione. Non modificare la baselineQ8fallita o
   Q16periodica passata. Sonde compilateOFF nel confronto prestazionale.
3. Prova fisica60s sugli stessi pacchetti relativo1/10/100ms+calcolo; controllare
   latenze e throughput/fairness. Dopo beneficio concreto,VM07originale600eventi
   in60s,stessa fase indipendente e±1000µs. Devono passare entrambi i percorsi;
   nessuna tolleranza più larga o nuova fase ricavata dagli eventi ricevuti.
4.32contesti,lifecycle,assenza fault/riavvii,archivio e margine stackworker≥2KiB;
   spiegare ogni perdita di throughput,nessuna adozione tacita di regressioni.
5. Ripristino25d53esatta,confermaSDK,60s+funzionali/StopDelete/INFO/righeisolate,
   USBchiusa. Nessun main/tag o adozione automatica; i collaudi esterni restanoaperti.

Alternative: Q16rispettaVM07ma lascia1outlierrelativo;Q8semplicemigliorarelativo
ma peggioraVM07; cambiare programma,soglie o dare privilegio all’opcodepublish
non risolve il contratto generale e non è proposto. Rendere servizi asincroni o
ottimizzareInternalBus richiede dati/contratti specifici e resta separato.

Obiettivo: ridurre i ritardi preservando le funzioni. Non è promessa di10/100µs
su ogni programma o sotto ogni carico; callback lunghe e sovraccarico richiedono
un’analisi distinta. **Approvazione esplicita21dicembre2026: «si!».** Implementata e provata con8e16:entrambe escluse,nessuna adozione. [Esiti](../../tools/evidence/2026-12-21-r2-continuation/README.md).
