# DEC-DEADLINE-BURST-BUDGET-20261221 — approvato, preflight in corso

**Ultimo stato21dicembre — prove concluse:** Burst16 è migliore di64/8
nel concorrente, ma resta fallito (3/1000,1/200,0/50oltre+1ms). Singolo1ms e
VM07originale600 passano;nessuna garanzia generale1ms. Diagnosi:1196µs fraReady
eVM in un caso,causa interna ancora da distinguere. **Riferimento25d53 esatto
ripristinato/confermato boot237**,60s+funzionali passati,INFO/16righeisolate,
USBchiusa. [Prove](../../tools/evidence/2026-12-21-deadline-burst/README.md),
[ripresa corrente](../../tools/RESUME_2026-12-20.md).
Nuova [sonda di ammissione](PROPOSED_DEADLINE_ADMISSION_TRACE_2026-12-21.md)
proposta,NONapprovata; nessun’altra politica implementata. Tutti defaultOFF,
nessuna adozione/main/tag o criterio originale chiuso. Questo stato prevale
sui checkpoint storici sotto.


**Aggiornamento operativo21dicembre:** Burst64 caricato/confermato e misurato:
singolo1000/1000 entro+1ms(max877µs), concorrente ancora fallito
(15/1000,19/200,1/50 oltre+1ms). Nessuna adozione. Build16 valida ma upload
interrotto al chunk1744 per perditaUSB, prima di conferma; nessuna prova16.
Sessione31/porta chiuse, recupero USB richiesto. Ultima immagine confermata
Burst64;25d53 NON ripristinata a fine sessione. Stato e procedura nella
[ripresa corrente](../../tools/RESUME_2026-12-20.md),
[prove](../../tools/evidence/2026-12-21-deadline-burst/README.md).
Questo aggiornamento prevale sui checkpoint storici sotto. Tutti defaultOFF.


**Approvato il21dicembre2026:** risposta esplicita «Approvo il piano per le scadenze concorrenti». Implementare prima64istruzioni,16/8solo se necessario, variante defaultOFF. Nuovo comportamento dello schedulingR1: conferma specifica ottenuta ai sensiAGENTS.md. Le precedenti approvazioni delle sonde/health/righe non autorizzano questa politica. Sorgenti e prove del percorso precedente restano conservati.

## Problema misurato e requisito

TIM-01/TIM-03,VM-05/VM-07,SCH-01..04,C1/D10/D11/D12/D85. Fonti:reference/12_backlog/backlog_e3_interprete_scheduler.md,reference/11_implementazione/contesti_esecuzione.md,scelte_implementazione,macchine_a_stati/interfacce_blocchi eDEADLINE_SCHEDULING.md. Obiettivo: riprendere più attese già scadute senza interporre lavoro ordinario non urgente, conservando guardie e servizi.

Conrowadmission snapshot,dff642ddboot224, il caso unwait1ms+calcolo passa1000/1000OFF(max981µs)+1000/1000ON(max859µs);VM07originale600/600entro±1ms,max968µs. Tre attese1/10/100ms+calcolo invece falliscono:29/1000,26/200,1/50oltre+1ms,max1652/1574/1025µs. Pausa/ripresa/StopDelete passati, nessun anticipo.

Sonda mirata stesso firmware, con pubblicazioni aggiuntive per correlazione (quindi altro programma, non confronto di consumo):PT0caso327,callspanextra1718µs. Scadenza effettiva518424033,ingresso518423040(−993µs),Ready518424459(+426µs),ingressoVM518425705(+1672µs),letturadopo518425746(+1713µs rispetto alla scadenza effettiva). Il programma misura1718µs rispetto alla lettura precedente al syscall,5µs di setup. **Ready→VM1246µs**,IRQadvisory518423965(−68µs),faseIRQregistro2,faseinizioVMscheduler4. Nessun armamento specifico delPT0 osservato in quel campione: altri timer possono essere il minimo globale; non chiamarlo guasto/mancataIRQ diPT0.1000campioniC validi,invalid0/canceled0. Massimo di un lock782µs ainternal_bus_program_epoch cade su un’altra scadenza: non attribuirgli il caso327.

Il codice conferma un limite: uncheckpoint serve un soloPTurgente, poiRuntime passa ai servizi prima delcheckpoint successivo; nel giro ordinario sceglie solo il primo urgente e prosegue la rotazione. La sonda localizza un’attesa importante dopoReady ma non attribuisce esclusivamente tutti i1246µs a manutenzione/rotazione: possono concorrere lock,syscall,preemption. L’effetto della modifica è da dimostrare, non promesso.

## Modifica proposta

R1 conserva Runtime unico proprietario. Ogni giroRuntime riceve **7 crediti**, lo stesso numero massimo di turni prioritari64istruzioni già previsti (massimo448istruzioni prioritarie/giro). I checkpoint esistenti condividono questi crediti: possono riprendere piùPT già scaduti in sequenza prima di tornare alla manutenzione, senza aggiungere crediti ai checkpoint successivi. Nessun nuovo task/coda/timer/ISRutente, nessun aumento del lavoro prioritario totale per giro.

Prima variante:quantum64istruzioni invariato. Ognicheckpoint sceglie la scadenza più vecchia, parità con cursore equo esistente. OgniPT al massimo una volta nel singolocheckpoint; maschera locale32bit, niente cambio di capacità32contesti. Un’attesa0 o una nuova attesa immediata dello stessoPT non consuma tutti i crediti davanti agli altri. Se non c’è unPTammesso, il checkpoint termina: niente busywait in attesa che il clock avanzi.

GuardieStop/Pause/debug/configurazione/health/modalità/isolamentoD85 prima di ogni turno, comandi gestiti nei confini sicuri esistenti, epoch ricontrollata dopo il turno: unoSwap/Stop non riavvia contesti ritirati. Crediti diminuiti solo per un turno realmente eseguito, mai azzerati o ricreati arbitrariamente a metà giro. Esaurimento non cancella scadenze: restano pendenti per il percorso ordinario/giro seguente. Tutti i serviziRuntime continuano a essere chiamati a ogni giro, con gli stessi timeout e buffer.

Se la prima variante non supera il caso concorrente, il piano include **solo** confronti successivi di quantum16 e8istruzioni urgenti, uno alla volta, stesso carico e prove. Il normaleD10rimane1000,nessun aumento oltre64 o448totali/giro. Quantum più corto lascia meno lavoro del singoloPT davanti agli altri, ma può aumentare scansioni/costo e rinviare la pubblicazione dopo ilwait: per questo non basta iltimestamp iniziale, devono passare ancheVM07originale/pubblicazioni e le altre prove. Non adottare una variante che fa apparire preciso iltimer peggiorando il requisito funzionale.

## Scope, memoria e alternative

Nuovo flag sperimentaleSBB_EXPERIMENT_DEADLINE_BURST_BUDGET defaultOFF, richiedeR1ON, definizione privata dei moduliScheduler/entry per riusareSDK invariato. Budget sullo stack del giroRuntime e API internaScheduler che lo consuma; mantenere wrapper equivalente alvecchio singolo checkpoint per compatibilità e test esistenti. File:scheduler.c/header,contexts.c,CMake,test scheduler/interpreter/entry e documentazione; eventuale specializzazione privataVM per quantum16/8 usa lo stesso turn_loop, non cambiaISA o guardie.

≤16Bstatici nuovi,zeroheap/task/code,≤64B nuovi sullo stackRuntime (sempre nel limite complessivo+256Bframe rispetto25d53). Totale dati≤512B (attuali464),heapiniziale≤4096B,testo≤24KiB,IRAMseparato. Clock240MHz,SDK/assertion/watchdog,Power/Safety,limiti/timeout/periferiche/capacità invariati. Nessun aumento delle tolleranze. Se un budget fallisce, fermarsi prima delflash senza ampliarlo.

Alternative escluse: aumentare prioritàRTOS, eseguireVM dall’ISR, eliminare/rallentare guardie o servizi, sostituire tutti i lock, ridurre capacità o allargare±1ms. Le attese di una syscall già in corso restano non interrompibili: questo piano non promette1ms per32PTarbitrariamente pesanti o operazioni che durano oltre il budget. Il dato delimita il carico realmente provato.

## Rischi e verifica

Concentrare i crediti anticipa lavoro prima della manutenzione: massimo448istruzioni nello stesso punto anziché distribuite. Misurare/controllare che servizi, completamenti, code e annullamenti non vengano affamati; mantenere watchdog/D12 e heartbeat invariati. Nuovi test mirati normali/ASan e defaultOFF: crediti finiti, una visita perPT/checkpoint, ordine per scadenza/parità equa,32contesti, zero attesa senza lavoro, mancata ammissione/Stop/Pause/debug/configurazione/epoch durante ilburst, nessuna esecuzione anticipata, nessun completamento duplicato o vecchio contesto eseguito dopoSwap. Test di equivale­nza VM su quantum scelti; native concorrenti pertinenti dopo le build.

SDK/config/protezioni/frame/IRAM/checksum/budget prima dell’OTA. SchedaB solaUSB come riferimento, una variante alla volta, un solo flash e60s di screening pervariante con stessa diagnostica/carico e warmup dichiarato; riferimento dff642dd riusato con boot diverso. Caso concorrente e caso singolo, recordgrezzi/campioni validi, non scartare fallimenti. Con beneficio reale,VM07originale600eventi/60s e prove1/10/100ms/multiscadenza/lifecycle; snapshotGDB solo dopoStopDelete/fuori finestre. Separare costo fisso/dinamico della sonda e lavoro utile; non chiamarloCPUpercore. Solo variante con beneficio verificato e nessuna regressione funzionale può proseguire versoadozione, nessun default/main/tag implicito.

Ripristino finale25d53 esatto/SDKconferma/60s+comandi/programma10s/StopDelete,16righe isolate,livelliINFO/USBchiusa. Conservare casi falliti e hash; nessun erase/eFuse/dumpRAMNVS pubblicato. I256criteri/106ticket originali e i collaudi delle periferiche rimangono separati.


Checkpoint: codiceimplementato64/defaultOFF,6nuovicasischeduler32contesti.
Prima catena stack+80B oltre64,incompletezza del controllo per-frame invalidata;
helperinlinefa+16Bdi catena con limiti invariati. Nuovo candidatob1d98b39 pronto,
NON caricato:USBHello fallisceprima diFirmwareBegin. [Preflight/stato](../../tools/evidence/2026-12-21-deadline-burst-preflight/README.md).
Attendere ricollegamento richiesto,poi proseguire senza ripetere l’approvazione.
