# DEC-BUS-ACTIVE-SUBSCRIPTIONS-20261225

Autorizzazione utente: eliminare causa picco299us, prima del targetmedio10us,
60s fisici senza peggiorare funzioni/soglie. Delega timing21dicembre inAGENTS.

## Evidenza e intervento locale

Sonda3:30632attese,480oltre100us,seen/late corrispondenti,0unmatched/anticipi.
Picco402us diagnostico(sonde non sono performance normali):IRQ incommitpublish,
scansione256iscrizioni da+14 a+258us dopoIRQ=244us; ritorno dalla pubblicazione
+316us,fineframmento+400us,READY+427us. Il vecchio299us non aveva traccia,
ma questa prova riproduce e attribuisce lo stesso percorso lungo. Nessuna
conclusione che244us sia identico nel normale o che ogni picco abbia questa causa.

Sostituire SOLO l'iterazione delle iscrizioni nel commitpublish con visita delle
posizioni usate: bitmap8xuint32_t=32B DRAM,privataBus, letta/modificata sotto
lo stesso mutex già esistente. Campi Subscription restano autorevoli e verificati.
Aggiornare bitmap nella creazione,unsubscribe,ritiroprogramma e init.
Iterazione in ordine fisico crescente(0..255), stesse condizioni,filtri,eventi,
qualità,notifiche,callback,ordine,commit e consegna sincroni invariati.
Nessun task/coda/heap/PSRAM/ISA/API/formato persistente nuovo. Nessuna capacità
ridotta:256iscrizioni,48destinatari,8eventi ciascuno,risvegli e backpressure intatti.

Questo NON è la precedente bitmap di presenza pertopic: conserva tutte le
posizioni usate e riduce accessi PSRAM anche con iscrizioni su altri segnali.
Indice pertopic1024B restaOFF,scelte scartate non riattivate. Massimo48B statici
(almeno32Bbitmap,allineamento daELF),16Bstack aggiuntivi,IRAM0; misurare primaOTA.
Nuovoflag defaultOFF. Nessun callback VM con mutexBus detenuto, nessuna attesa
rinviata o successo anticipato. Invariante: bit[i] equivaleused[i] sotto lock;
non consultabile senza lock e non sostituisce proprietà/validazione del dato.

## Prova e ripristino

Normale senza TUTTE le sonde,clockcorrettoON,SDKconfig/protezioni invariati.
UnaOTA/confermaSDK dopoJTAG e60s stessafixture/radioREADY. Contare media,max,
sforamenti,anticipi,peercompute. Prima valutare riduzione picchi; non occultare
costi di CPU/media. Se beneficio ripetere60s,poi bus(ordine,bordi31/32/255,
slotriusati,filtri,eventoverflow,ritiroprogramma e capacità256),VM/debug/lifecycle
e acquisizioniADC/digitale con due radio pertinenti. Suite complete solo dopo
beneficio concreto,nessuna nuovaora. Rollback28669d0e se non migliora o regressioni.
Obiettivo100us resta invariato; non dichiararlo raggiunto dal solo miglioramento.
