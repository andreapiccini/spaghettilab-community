# DEC-R2-CORE1-SERVICE-PREEMPT-20261222 — prima prova fisica

Piano registrato prima del codice. Autorizzazione: delega timing21dicembre e
richiesta22dicembre di confrontare sulla scheda la separazioneVM/manutenzione.
VM-03/05/07,SCH-03,CTX-01,DEV-01..04,PRG-03..05,D10/28/35/36/83/85.

## Esperimento distinto dalla separazione completa

Riutilizzare il workerRegistry già implementato con lease del giro intero,
spostandolo sulCore1 a priorità1;Runtime/VM sulCore1 a priorità2. Non aggiungere
task,stack,code né copiareVM. Telemetria passa con lo stesso worker. Nessuna
migrazione degli altri servizi:IO/Meter/Generator hanno stato condiviso senza
lock con i syscall,Debug eProgramManager toccano direttamenteVM. Spostarli senza
nuovi contratti sarebbe una corsa. Questo primo confronto misura SOLORegistry
preemptibile,non certifica il progetto di separazione totale.

FlagdefaultOFF SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT richiedeRegistryWorker,
Core1,firstresume,Q16 e vietaablation,causal,A/B,altre varianti. Timerhardware,
clock240MHz,stack16KiB+4096,capacità e protezioni originali invariati.

## Progresso anche con programma di calcolo sempre pronto

Il taskVM non deve girare continuamente a prioritàalta. Se il worker possiede
un jobRegistry,il Runtime usa la ricezione notificabile esistente con timeout
massimo1ms anche se scheduler_wait_us vale0. NONvTaskDelay:un interrupttimer
lo risveglia immediatamente. Prima ditestareJOB,Runtime pubblica un latchatomico
HANDOFF (4B);seJOB ègiàfinito loazzera e nonattende. Ilworker liberaJOB poi
scambiaHANDOFF a0:inviaWake ancheperjobvuoto SOLTANTO seHANDOFF era1 oCLOSED.
Questo ordine chiude larace tra letturaJOB eattesa;inidle senzaVMready nessun
HANDOFF viene richiesto,quindi nessun pingpong diwake dei girivuoti.
Questo handoff lascia progredire il worker senza aspettareun tick quando finisce.
CodaRuntime piena è già leggibile;il giro successivo può smaltirla conlimiti
originali. Un evento può interrompere l'attesa;il job non viene cancellato e
lelease impediscono unload/swap anticipati. Dopo aver servitoIRQ,il Runtime
restituisce nuovamente tempo al worker se iljobè ancoraattivo. Nessuna attesa
aggiunta prima diuna scadenza giàpendente,che HAL controlla prima dibloccare.
Non ridurre/rimuovere funzioni o aggiungere pollinghardware.

Registry mantiene il propriomutex con ereditarietàdipriorità:laVM può dover
attendere una breve sezione critica se un syscall usaRegistry. ISR non chiamaVM.
Callback delBus giàcrosscontext rimangono tali. Tutti gli altri servizi,
completamenti,Stop,heartbeat,ammissione/isolamento eProgramManager restano Runtime.
Nessun datoVM è letto dalworker. Salute delworker e confermaOTA esistenti.

## Risorse,confronto e ripristino

Delta statico previsto<=32B oltreRegistryWorker,heap/task/stack invariati.
Potenziali rischi:contesaRegistry,handshakefrequente,wakeinpiù,tasklowritardato
con eventi continui;prova breve non qualifica caricopeggiore odriverattivi.
Prima:una sola compilazioneSDK Performance,controlliidentità/config/flags/hash,
poi OTA+confermaSDK,stessoasset b2e427... per60s controe10media173,2196µs.
CausaleOFF per non confondere overheadosservatore. Misurareprogressocompute,
ritardi,samples,anticipo,picchi,boot/archive/crashcounter ecleanupStop/Delete.
Solo dopo unbeneficio fare replica/contratti/attivitàreale e qualifica estesa.
Se non migliora,ripristino esattoe10+controllosalute e nessunapromozione.
Nonmain/tag/release/eFuse/resetUSBglobale;altraESP32cameraesclusa.

## Esito dello screening fisico

Immagine2519eb8a... caricata e confermata SDK. 29028 campioni in60s:
media extra199,002µs, contro173,220µs di e10 (53150 campioni);+14,88%.
Nessun anticipo,1 campione oltre+1000µs,max+1277µs. Calcolo concorrente
progredito,cleanup completo. NON SELEZIONATA. Ripristino esattoe10 richiesto.
Questo primo gruppo non prova la separazione totale. Nessuna qualifica
funzionale estesa eseguita dopo il risultato negativo,come richiesto dall'utente.
[Misure e limiti](../../tools/evidence/2026-12-22-r2-core1-service-preempt/README.md).

Ripristinoe10 completato/confermatoSDK boot362;salute10sOK,Idle/isolamento/INFO/archivio integri. Nessun nuovo criterio chiuso.
