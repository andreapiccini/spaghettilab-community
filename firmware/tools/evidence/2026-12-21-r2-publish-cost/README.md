# Publish-cost — diagnosi approvata, nuova attribuzione al lock righe

21 dicembre2026. DEC-R2-PUBLISH-COST-TRACE approvato «si prosegui»,implementato e
provato/defaultOFF. Nessuna modifica di scheduling,frequenze,protezioni o funzioni.
BancoB30962499065124,solaUSB,nessun peer/carico/matrice,240MHz,R2core0worker4KiB/
Runtimecore1,Q16,continuazione prioritariaOFF. Sonde finestra/syscall/pubON solo
per attribuzione. Una cattura18s,pacchetto concorrente noto con timestamp aggiuntivi.

## Esito: publish assente nella finestra peggiore

1250campioni ordinati e completi,nessun anticipo. Con diagnosticaON:6/1000,
1/200,1/50oltre+1ms nei percorsi1/10/100ms,max1686/1065/1241µs. **Non sono una
misura delle prestazioni senza sonda e non promuovono alcuna variante.**

Il record della finestra peggiore,id202/epoch1 contiene:

| Tratto | Durata |
|---|---:|
| Scadenza→prima istruzione |1511µs |
| Scadenza→Ready |1399µs |
| Ready→prima istruzione |112µs |
| FaseRowManager |1201µs |
| Fasecheckpoint |310µs |
| AltroVM/syscall/publish |0µs/assente |

Il massimo intervallo di acquisizione mutex rilevato ha inizio59584435,fine59585436,
scadenza59584373 e ripresa59585884:è **interamente nella stessa finestra**,
da+62a+1063,1001µs. Non è un massimo di un'altra scadenza. Caller0x42029d7c,
inlinechain vport_round:461 → row_manager_round:333,subito dopo hal_lock(rm.lock):332.
[Correlazione](analysis-lock-window.json),[mappa inline](lock-inline-chain.txt).
Il singolo nome vport_round non significa che quella funzione abbia acquisito
un altro mutex:è il punto successivo alla chiamata nel round,ottimizzato inline.

La sondaHAL misura ingresso/ritorno da xSemaphoreTake:1001µs includono eventuale
attesa/preemption/ripresa,non CPUesclusiva né il tempo per cui un proprietario
specifico possedeva il mutex. Non identificati detentore e istante di rilascio.
Il timerIRQ associato è registrato a−6µs dalla scadenza,non1399µs dopo;non usare
questa sola osservazione come qualifica della precisione hardware del timer.

Il record publish è esplicitamente **assente**,correlato proprio a id202/epoch1:
non è lecito compilare una tabella di fasi publish prendendola da un altro wait.
La cattura **non quantifica le fasi publish** e non riproduce il precedente caso
publish289µs. Ha invece individuato un contributo diverso e concreto al ritardo.
[Readout](aggregate-readout.json),[window](analysis-window.json),
[publish](analysis-publish.json). DopoDelete,current_epoch2 rende questi record
ritirati per il programma corrente;rimangono legati al pacchetto di banco.

## Contratto della sonda implementata

Flag SBB_DIAG_R2_PUBLISH_COST_TRACE richiedeR2+critical_window,che richiede syscall
trace e deadline_trace. Runtime unico scrittore;hook InternalBus escludono gli
altri task **prima di accedere allo stato**,tramite identitàtask registrata,
non solo core. ESP riusa runtime_receiver; nativo registra il primo receiver
conCAS atomico e confronta pthread_self; SIM usa contesto deterministico e binding.

HalPublishCostSample44B,tracepubblico60B,current44B,maxdella finestra44B,stato16B:
**164B di oggetti**,incremento netto sezioneBSS160B per4B meno allineamento.
BackendESP non aggiunge una tabella task oheap. Nativo aggiunge8B di identità
thread eSIM soli marcatori di contesto,ancora entro192B nei rispettivi backend.
Record version1,waitID/epoch/PT/PC/service,inizio/fine e8binuint16 con saturazione.
Nessun valore di topic,buffer oprogramma letto. Pubblicazione annidata nel bus
resta inclusa nella fase esterna corrente,flag2,senza riavviare la misura.

Sette fasi:validazione/preparazione,acquisizione lock,corpo protetto,callback/
postunlock,hook remoti,risvegli/overflow,ritorno. Ottavo bin riservato. Clip al
confine deadline,wrap<2^31µs,flag1completo/2nested/4saturo/8invalido;assente ha
flag0 ma waitID/epoch della finestra selezionata. Cancellazione/gate/epoch
scartano candidati privati e conservano soltanto record completati esplicitamente
ritirati. Il contatore canceled conta scarti/ritiri di candidati diagnostici,
non eventi persi o programmi cancellati;non confrontarlo come stesso tipo di
contatore canceled della finestra generale.

Fasi disgiunte **annidate** dentro syscall e finestra:non aggiungerle ai loro
totali. Sono tempi di parete,con overhead epreemption. Al massimo6nuoveletture
clock per publish esterna osservata;ingresso/uscita riusano timestamp esistenti,
nested eworker esclusi non leggono nuovi clock. Nessun lavoroISR,task,coda,lock,
allocazione o nuova priorità. Il gateOFF/compilazioneOFF non modifica publish.

## Artefatti e verifiche

ONa782e37d66f7e2366eee0923ce9ea7b47b07076279848c9705edda7df439fd6b,
1432720B;ELF299387685b98a97cce5877b1067141ca89672b5cd90930a859c08c35e3d318ff.
Caricato/confermatoSDK boot291;descrittore pubblico sul target corrisponde all'ELF.
Base6d1f052+hashsorgenti modificati nel manifest,non build del solo commitbase.

OFF0b21fb21243981c379593d66b34d6ac717b48a93fe29129260629f2668dbf3bd,
1431456B:buildSDK e simboli/hooknuovi assenti,non caricato. R2/finestra/syscall
restanoON in questa buildOFF;non è produzione. Rispetto alla vecchia finestra562088:
BSS+160B,oggetti164B,testo+1272B,**zero nuovaIRAM/riservaDRAMalias**,frameesistenti
entro+32B;SDKconfig invariata. BudgetR2complessivi1816Bstatici/17248Btesto(inclusi
1536IRAM) rispetto25d53,entro tetti approvati.

6gruppi ASan/UBSan passati:publish_cost,critical_window,deadline_syscall,
internal_bus,interpreter,scheduler.3nativi:publish_cost(duepublisher concorrenti),
syscall_publication_threads,bus_log_threads.3OFF:internal_bus/interpreter/scheduler.
Un primo build del test si ferma per headerdiagnostics mancante;corretto il test
prima delle buildSDK e della prova. Queste verifiche non attestano prestazioniMCU.
Decoder:record reale assente accettato,caso sintetico70µs valido,5malformazioni
rifiutate. Nessuna seconda cattura scelta per ottenere un'attribuzione favorevole.

Lettura aggregata solo dopoStopDelete/Idle con core fermati/ripresi per0,239s,
nessun breakpoint,chiamata firmware o dumpRAM/flash/NVS. Worker3188B liberi,
Runtime13256B dopo questo carico,non minimi garantiti per qualsiasi applicazione.
Heapstartup4456Btask+1224Bcoda+248Btimer,internafree13987B/blocco7680B.

## Stato finale e ripresa

25d53esatto ricaricato,notificaSDK direttamente osservata **boot292**;60s senza
riavvii,archivio invariato,CPUaggregata media30,0323%(non per-core),funzionali10s,
StopDelete,INFO e16righe isolate. Sessione53 completata,USBchiusa.
[Prove finali](final-reference/). Nessun main/tag,criteriooriginale o nuova CI chiusi.
Questa sessione non richiede ricollegamenti;il difetto USB storico rimane aperto.

CacheSDK shared contieneR2+finestra/syscallON e nuova sondaOFF,non baselineprodotto.
Usare snapshot/hash e riconfigurare esplicitamente. La sonda appena approvata è
completata nel proprio perimetro;non chiedere di nuovo il suo consenso.

[Nuova proposta](../../../docs/architecture/PROPOSED_R2_ROW_LOCK_OWNER_TRACE_2026-12-21.md):
misurare detentore,rilascio e ripresa sul solo mutexrm.lock,**da approvare prima
del codice**. Nessuna migrazioneRowManager/nuova cache otry-lock implementata.

Il log del primo build fallito è normalizzato soltanto per gli spazi a fine riga; diagnostica ed esito conservati.
