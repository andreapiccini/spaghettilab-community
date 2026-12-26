# DEC-RUNTIME-EMPTY-WORK-GUARDS-20261225

Autorizzazione utente: attribuire/correggere picchi oltre100us,60s fisici,
funzioni/soglie/capacità invariate;delega timing21dicembre inAGENTS.

## Esclusione causale e lavoro scelto

NormalekeysDRAM512B:35019attese,27,341usmedio,max233,840oltre100. Nonadottato.
SulloSTESSO firmware,fixture con medesimocapitolotemporizzato ecalcolo ma
3istruzioniargomenti/publish sostituite da3NOP:35257attese,28,629usmedio,
max200,865oltre100. ÈCONTROLLO,non miglioramento nécriterioPASS.
Conferma che eliminare l'interopublish nonelimina la coda frequente: non
attribuire a quel loop l'intero problema. Le sonde precedenti localizzano
frequentiIRQanche nellefasiPM/Meter;non sono conteggiCPUesclusivi.

Riferimento nuovo confronto:soloPostServicePoll0778,Runtime1/SDKoriginale.
Bitmap,keysDRAM512,SafetyRecheckAtomic,RuntimePriority2,TCPIPCore0 tuttiOFF.

## Due guardie di lavoro vuoto,nessuno stato nuovo

1.Entry chiama meter_round soltanto se !meter_runtime_idle(). Riusa il
   predicato esistente giàautorizzato perattesa2ms:holdersliberi,frequenza
   quiescente,captureIDLE/nonriservata/claimed0,recorderinactive/nonclaimed/
   nonsubscribed/noreply/nodownload,trasferimentosamplesholder0.
   ProdurreCapture/Recorder impostaclaimed PRIMA di enqueue epoi notificaRuntime;
   erroreenqueue annulla claimed. Una richiesta dopoiltest è raccolta nelgiro
   successivo grazieallo stesso risveglio,come quando arriva dopoilvecchio
   queuereceive. Noncache,nessun periodo ridotto; qualsiasi lavoro attivo
   esegue ilround originale. Safety/INA10HzsuCore0 indipendenti e invariati.
2.RuntimeServices.status_take ritorna0 prima delqueuereceive quando used==0.
   used èposseduto soltantoRuntime e ogni risposta legittima conserva ilbit
   dal submitaccettato finoaltake,anche dopo invalidazione. Workernonloazzera.
   Completamenti registry nonusano questacoda,leaseatomica invariata. Nessuna
   risposta viene scartata nécapacità ridotta;32descrittori e2slot invariati.

FlagdefaultOFF,richiedeR2. Dati/heap/IRAM/PSRAM/stack0Baggiunti;SDK/Task/priorità/
frequenze/limiti/timeoutinvariati. SoloAPI/privateownership esistenti,nessun
nuovocontratto di buffer prestati o indice persistente.

## Verifica

NormaleOTA/confermaSDK,60s fixtureORIGINALE conpublish epeer/radioREADY,sondeOFF.
Confrontaremedia/max/sforamenti/anticipi/peer. Seutile ripetere60s poiunità
econcorrenzaRuntimeServices(epoche/slot/backpressure),Meter/Recorder/capture
transizionidainattivo,VM/debug/bus,ADC/digitale/radioTCP. Correggere ilsolo
include deltarget nativobloccato se necessario perla regressioneconcorrenza,
nessuntestdi timing simulatocomeprovaMCU. Ripristinare se non migliora o
peggiora funzionalità. Nessuna nuovaora o garanziahard;target100us invariato.
