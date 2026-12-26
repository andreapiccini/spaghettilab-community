# DEC-SAFETY-RECHECK-ATOMIC-20261225

Autorizzazione utente: causa/correzione picchi prima di media10us;delega timing
21dicembre registrata inAGENTS. Nessuna soglia/controllo/capacità ridotta.

## Evidenza riusata e perimetro

Censimenti fisici precedenti nel percorso identico: massima attesa mutex74us
e56us,caller safety_supervisor_recheck_epoch. Il getter prende safety.lock
a ogni giroRowManager per leggere soltanto unuint32_t, generalmente0.
L'unico incremento avviene in recover(),già protetto da safety.io+safety.lock.
Non cambiano Safety,frequenza10Hz,SDK o chiamanti rispetto ai censimenti.
Questa prova verifica il contributo; non attribuisce ogni picco197us al getter.
Bitmap sola/combinata non dà beneficio netto:OFF e non adottata.
PostServicePoll isolato35094attese:27,795usmedio,max197,661oltre100us.
AffinitàSDK originale ripristinata(TCPIPnoaffinity non causa principale dimostrata).

## Modifica locale

Convertire lo STESSO recheck_epoch in atomic_uint32bits,stessa dimensione e
allineamento; init atomico prima dei contesti. Singolo incremento sotto gli
STESSI due mutex,loadrelaxed+store release,nessun RMW SDK o helperlock nuovo.
Getter usa loadacquire e conserva0prima dell'init. Non ècacheduplicata e non
produce statoSafety. È solo invalidazione: i chiamanti consultano ancora
locked_rows e stato con le API bloccanti prima di comandare isolamento.

La pubblicazione del token avviene al punto di incremento dentroilmutex: un
lettore può osservare il token prima dell'unlock,ma la successivaAPI di stato
acquisisce ilmutex e vede lo stato coerente dopo completamento. Nessuna
autorizzazione o verifica fisica deriva dal solo token. Dopo lettura0 un nuovo
incremento è osservato nel giro successivo,come nel vecchio getter. Wrapuint32
invariato,nessuna nuova assunzione sul numero di recuperi.

FlagdefaultOFF. Deltadati/heap/PSRAM/IRAM0B rispettoPostServicePoll,layout
verificato da staticassert eELF. Controllare disassemblato getter:nessuna
chiamata mutex o helperatomico; SDKconfig/protezioni invariati. Tutti gli altri
lockSafety e soglie restano. API/ISA/protocollo/formati persistenti invariati.

## Confronto

NormaleOTA/confermaSDK,sondeOFF,60s stessafixture1ms+peer/radioREADY. Media/max/
sforamenti/anticipi/peer. Se utile ripetere60s,poi regressionimirateSafety
recover/recheck/righe,VM/debug/lifecycle e radio+ADC/digitale. Nessuna nuovaora.
Se non migliora o regressioni,ripristinoPostServicePoll o28669d0e congelati.
Nessun criterio100us dichiaratoPASS se resta anche un solo caso oltre100us.
