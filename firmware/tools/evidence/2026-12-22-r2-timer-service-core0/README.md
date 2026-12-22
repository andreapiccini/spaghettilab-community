# Timer FreeRTOS su Core0 — scartato

Piano registrato prima di modificare la configurazione privata SDK5.5.4. Solo
Tmr Svc da noaffinity aCore0,priorità1 invariata;nessun task/risorsa nuova,
nessun codiceSDK modificato. Tre solechiavi in sdkconfig-diff.json,1983chiavi
confrontate,ogni altra chiave identica. Wrapper/assertion/watchdog/clock/stack
invariati. Tutti gli esperimenti scartatiOFF;flagapplicativi identicie10.
206sezioni codice/literal diInterpreter/Scheduler/RowManager/Safety confrontate
identiche alla fonte esattae10 (8b0ca2a piùoverlay salvato). Nessun cambiamento
di codice applicativo nascosto;15gruppi funzionali host passati,non provaSIMdella
affinità. Zero delta statici/testo/IRAM/frame controe10.

Immagine0ef091d0ba2eca77e1ca5e6ce695c7d7d9e6589a6287ec0dad179aeadd236596,
ELF5664c85a8e374ed227f345c75f28435bfd9fad3936afeaf3d3d54c96d33b4e20.
ConfermaSDK,boot348.60s:singolo1ms1000 mediana182,5,p99442,max569µsextra,
compute34205,81iter/s(simile e10);concorrenti1ms1000 mediana201,max697;
10ms200 mediana202,5,max609;100ms50 mediana210,max549. Zeroanticipi/oltre+1ms.
Prova sostenuta60s identicoasset:26581attese,media173,785µs,max1346µs,
2oltre+1000µs,zeroanticipi/giàscadute. Il massimoa59,266725s,non startup.

**Scartato**:nessun beneficio netto e criterio sostenuto fallito. Non prova
causalità dei picchi né smentisce ogni futurospostamento di servizi suCore0.
Non attribuire ogni costo di Runtime al timerdaemon. NessunVM07/32/sondaTCB o
stack sul negativo; affinità attestata da configurazione/build,non metadataTCB.
Cleanupregolare,boot348/archivio22boot311/hash invariati,INFO e16righe isolate.
Ripristinoesattoe10SDKconfermato,boot349,10s salute; ricevute restore-install/restore-health incluse. CacheSDK riportata aconfige10
originale e flagscartatiOFF,senza nuova build:NONusare il binario rimasto nella
cache,che è ancora il tentativo. Defaults prodotto non modificati.

Gli audit specifici accettano SOLO il diff3chiavi; quelli comuni della repo non
sono stati allargati. Storico dello scriptcomm iniziale costruiva un campo
sdk_config_unchanged predefinito: il profile-audit lo corregge afalse conriferimento
al diffesatto prima di consentire installazione. Nessuna attestazione di config
identica al riferimento,nessun test MCU per i soli test host. Prove/sorgenti
applicativi bindati dai manifest,artefattiSDK locali,nessunrawRAM/flash/NVS o segreto.
Nessunmain/tag/release/nuovaCI o criteriooriginale chiuso.
