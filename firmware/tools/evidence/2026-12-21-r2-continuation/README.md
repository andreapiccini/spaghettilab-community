# R2 — continuazione prioritaria, implementata; prova fisica in attesa

21 dicembre2026. **DEC-R2-DEADLINE-CONTINUATION approvato esplicitamente «si!»**
dopo il piano pubblicato in0cdb921. Variante sperimentale/defaultOFF. Nessuna
adozione,main/tag o nuova qualifica delle funzioni del prodotto.

## Comportamento e compatibilità

SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION richiedeR2. Riusa urgent_mask,
urgent_time e logical_open del solo Runtime. Un contesto già ammesso per una
scadenza conserva la precedenza fra frammenti dello stesso turno logico;
Wait,Yield,Halt/errore,debugstop o esaurimentoD10=1000 la rilasciano. Pause/Stop,
configurazione/programma/fault ritirano i tag. Resume non riavvolge PC o budget.
Ogni gruppo serve ciascun contesto al massimo una volta; resta un frammento
ordinario tra gruppi. scheduler_round non inserisce un turno busy pieno mentre
resta una continuazione urgente. Fuori da tale intervallo il turno ordinario
mantieneD10,non viene limitato globalmente a8. EDF e cursori pari rimangono.

Nessun nuovo task,core,priorità,clock,ISA,Flow,slot o dato persistente. Nessuna
preemption dentro syscall; servizi e protezioni invariati. Una syscall lunga o
un sovraccarico restano limiti: nessuna promessa generale10/100µs o1ms.

## Software e risorse

- Quattro gruppi ASan/UBSan passati:Scheduler,Interpreter,debug_control,entry.
  Nuove regressioni:continuazione oltre un frammento senza turno busy pieno,
  progresso ordinario,Wait,chiusuraD10 e Pause/Resume/Stop senza rewind.
  Restano i test32scadenze,debug/limiti/epoch e gli altri confini esistenti.
- Due gruppi OFF passati:Scheduler eInterpreter. Sono controlli di correttezza,
  non simulazioni usate per dichiarare prestazioni MCU.
- SDKON eOFF,profilo Performance progetto/SDKprotetto,guardieIRAM e immagine
  valide. Contro Q8precedente:**0B RAMstatica,0Bframeesistenti,0BIRAM,+28Btesto**.
  Risorse R2complessive1336Bstatici/13776Btesto(1280IRAM) contro25d53.
- Primo testPause falliva perché l'helper di prova eseguiva anche scheduler_round
  suResume:era atteso un PCfermo dopo aver autorizzato lavoro ordinario. Corretto
  solo il test usando i comandi al checkpoint;prima/finale log conservati.

Manifest registra base0cdb921 e hash dei sorgenti modificati; gli artefatti non
sono una build del solo commit0cdb921. Stesse sonde nuove compilateOFF,vecchia
deadline_trace presente/gateOFF previsto durante il confronto fisico.

| Variante | SHA-256 immagine | Dimensione |
|---|---|---:|
| ON,Q8,worker core0/4KiB |`13e328f051aa00eb3f1f8f81d10d49429a6233b36d75f92c4e6ef31375990dbc`|1429248B |
| ContinuazioneOFF,R2Q8 |`dd9ec8030b138b92cc90bcf42762b9753d7fcba0a30255091bcef2355bf74d69`|1429216B |

## Stato reale della scheda e blocco

BancoB30962499065124,solaUSB,nessun peer/carico/matrice. Sessione45 negata dal
sistema all'aperturaUSB,nessun accesso. Sessione46 autorizzata:accesso riuscito,
Idle/16righe isolate,boot279,archivio precedente conservato prima dell'OTA.
TrasferimentoON completato fino alchunk2791,FirmwareEnd ha selezionato il trial.
**Hello dopo il riavvio è scaduto; SDKconfirmation non osservata.**
Sessione46 chiusa per errore; sessione47 ha tentato soltanto riapertura/Hello,
ancora timeout,porta poi chiusa. Nessun altro upload né cancellazione eseguita.
Non attribuire il problema USB al candidato o dichiararlo estraneo senza prove.

**Nessuna prova temporale,capacità32,watermark o funzionale fisica del candidato
eseguita. Il riferimento25d53 non è stato ripristinato dopo questo upload.**
Ultimo riferimento confermato prima di questa sessione:boot278. Stato immagine
corrente non identificato:potrebbe essere candidata/trial o rollback,da verificare.
Non trasferire il risultato dei test Q8/Q16 precedenti a questa versione.

Richiesto all'utente scollegamentoUSB5s/ricollegamento; in attesa. Poi:
1. Una sola connessione proprietaria,Hello/UID/boot/modo/righe/archivio e stato
   dell'immagine/conferma; nessun nuovo upload finché il firmware non è identificato.
2. Se serve,ripetere installazione dell'esattoON in un nuovo tentativo separato,
   mantenendo il fallimento1 e le protezioni di verifica/rollback.
3.60s sugli stessi pacchetti relativo1/10/100ms+calcolo;VM07originale600eventi60s,
   stessa fase indipendente e±1000µs. Entrambi necessari,nessuna soglia cambiata.
4.32contesti,lifecycle e watermarkworker≥2KiB,assenza fault/riavvii/archivio nuovo.
5. Ripristino25d53esatto,confermaSDK,60s+funzionali/StopDelete/INFO/righeisolate,
   chiudereUSB e pubblicare gli esiti anche se negativi. Ripristino già preparato
   inwork/v1-r2-continuation-final-reference-2026-12-21,senza risultati riusati.

CacheSDK shared attualmente continuazioneOFF/R2Q8,non il riferimento prodotto.
Ricostruire usando flag/hash espliciti. Nessuna nuova approvazione architetturale
necessaria per riprendere questo piano già approvato. Nuovo perimetro segueAGENTS.

Il log del primo test è normalizzato soltanto per gli spazi a fine riga; esito e diagnostica conservati.
