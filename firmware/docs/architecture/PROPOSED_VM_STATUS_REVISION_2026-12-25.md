# DEC-VM-STATUS-REVISION-20261225

Piano prima codice, delega timing approvata. Nella sonda240/665sforamenti
sono nel ProgramManager. Questo ricostruisce132B di telemetria ogni giro,
scansiona i contesti e confronta dati che spesso non sono cambiati.

Variante defaultOFF VM_STATUS_REVISION: revisione32bit di proprietà Runtime
in Interpreter; invalida perinit/loadanchefallito/unload/reset/nuovodriver,
trap/DONE(HALT e debugstep),Stop e incremento turn_us_max in tutti e3
i percorsiScheduler. READY/RUNNING/WAITING non cambiano la vistaalive
(DONE/ERROR esclusi),quindi non invalidano. Nessuno scrittore concorrente:
Core0 non legge questa revisione o VM.

PM conserva ultimaRuntimeStatusInput,revisioneevalidità. Se revisionediversa
ricostruisce TUTTI i32 campi come prima; altrimenti riusa lo stesso dato.
Takecompletamenti continua ogni giro; submit ha stesso dedup originaleper
epoch/input e BUSYcontinua riprovare,nessuna risposta o successo anticipato.
Loaded/executing/generation restano letti sempre,transizioni trial/manual/
reconfig restano eseguite e pubblicate immediatamente. Init invalida cache.

Nuovo contratto internodi invalidazione,non ISA/protocollo/persistenza.
Massimo160Bstatici,noheap/task/code; capIRAM8192immutato. Migrazione nulla.
Audit tutti gli scrittori context_count,stateDONE/ERROR e turn_us_max;
stessi proprietari,nessunlocktolto. Reinizializzazione solo Runtime/pretask.
Rischio vistaobsoleta se writer omesso: test lifecycle/HALT/trap/debug/reset/
Stop/max e loadfallito primaadozione; falseinvalidazioni ammesse.
Primo test60s fisico prima di suitefunzionali; configSDK/protezioni invariati.
Ripristino flagOFF e immagine congelata,nessuna soglia/frequenzacambiata.

R2prima delflash: quando la stessa revisione è già accettata, non
richiamare submit delmedesimo input. Primo/BUSY/cambioepoch riprovano
comeprima; dueflagRuntimeowned,nessun dato oltreposto giàinizializzato.
Take esegue il percorsooriginale seused!=0;used0 prova che nessunjob
accettato attende completamento,quindi evita soltanto una letturaqueuevuota.
Output invalido dopoepoch viene drenato con used ancora1,mai saltato.
Nessun nuovo limite di frequenza: ogni modifica osservata nello stessogiro.

Testthread: errorepreesistenteincludeDeviceRegistry quando workerRegistryOFF.
Gli headerRegistry/Bus servono solo allaprova condizionale dellease,quindi
condizionareanchei dueincludeallo stessoflag. Nessuna modifica firmware;
permette diprovare2000replycorrelate e risveglio notification conquesta
guardiaused0. Non attestarePASSfinché eseguito.
