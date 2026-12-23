# First-resume Q8 — nessun beneficio medio rilevato

## Rettifica del profilo host,22dicembre

Le ricevute host/native originarie qui conservate riportano in realtàQ16/A+B ON:
lo script copiato non aggiornava il dizionario dei flag. La precedente frase
«19gruppi e6nativiQ8» era errata. La buildSDK e la misura fisicaQ8 erano invece
correttamenteQ8,come verificato dal profilo compilato;nessuna variante promossa.
Rieseguite davvero19regressioniASan/UBSan aQ8,A/B/causaleOFF,tutte passate:
vedere corrected-host con argomenti eflag compilati verificati. Le6native
originarie restanoQ16/A+B,non sono nuove proveQ8. Le ricevute non vengono riscritte.
I2controlliQ16 e3default restano validi nei propri profili. Il negativoScheduler
originario era anch’esso nel profiloQ16/A+B,non un nuovo negativoQ8.


Piano registrato prima di modificare CMake e aspettative sui frammenti nei test.
Parametri16/8 già esistenti:estesoQ8 a first-resume/reentry/post-wake mantenendo
vincoli reciproci. Il default restaQ16. La prima istruzione dopo la scadenza
conserva precedenza,resto1+7 invece1+15,poll ordinario ogni8 invece16. D10=1000
istruzioni per turno logico e contabilità delle continuazioni invariati.
Nessun servizio spostato sulCore0,nessun periodo/rate/capacità abbassato.

SDKconfig/protezioni identicie10;solo differenza di compilazioneQ8/Q16,A/B e
altri esperimenti esclusiOFF.0statico/0testo/0IRAM aggiuntivi,frame auditati.
19gruppi ASan/UBSan,6nativi,2controlliQ16 e3default superati. Il negativo privato
che disattiva solo first-resume fallisce4casi,compreso ordine prima istruzione
prima pubblicazione:non riscritto per passareQ8,mai firmware.

Immagine691c6b/ELF1e2f6a. Trasferimento67,40s completato ma Hello postOTA scaduto:
**installazione originaria non riclassificata come riuscita**. Una riapertura
seriale e debug selettivo non rispondono,nessunreset/flash cieco. Dopo il powercycle
eseguito dall’utente:boot353,identità pubblica ELF letta tramiteJTAG esattamenteQ8,
quindi immagine sopravvissuta al boot con rollbackSDK abilitato. Normalereset,
boot354,10s salute,16righe isolate,INFO/archivio22/boot311 conservati. La ricevuta
recovered-identity-reset è la base della successiva prova,non un finto evento di
confermaOTA osservato. Probe161,7ms include ilreset normale:guardia150ms sulle
letture;chiusura debug duplicata segnala debugclosed dopo shutdown riuscito,
core giàripresi e comunicazione sana. Non attribuire il guastoUSB alla politicaQ8.

Stessoasset sostenuto60s:26743attese,mediaaggiuntiva173,733µs,min52,max1315,
2oltre+1000,zeroanticipi/giàscadute. Il massimo a20,94s rimane nella raccolta.
Riferimentoe10:173,2196µs su53150attese. **Nessun beneficio medio rilevato**,
Q8non selezionato. Nessuna causalità universale dei picchi. Cleanup regolare,
boot354/archivio invariati,INFO ripristinata. Niente nuovaVM07/32/sonda memoria
su variante non migliore. Il ripristinoesattoe10 ha proprie ricevute qui.
Non chiamare questi numeriCPUlibera,non chiudere criteri originali o tag/main.
Logtestuali normalizzati conhash,binari/ELFlocali;nessunrawRAM/flash/NVS.
