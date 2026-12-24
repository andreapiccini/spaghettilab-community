# DEC-WIFI-SYSTEM-PRECEDENCE-20261224 — esperimento prima del codice

## Autorità e classificazione

Modifica architetturale sperimentale della priorità di un taskSDK, nel perimetro
della delega esplicita22dicembre registrata inAGENTS.md («autorizza esplicitamente
cambi architetturali ragionati e documentati», funzioni e margini da conservare)
e della richiesta attuale di risolvere la pausa senza allargare le soglie, con
prove brevi prima della qualifica. Non è una nuova approvazione nominativa del
piano né un'autorizzazione a promuovere il risultato senza prove. Piano registrato
prima dell'implementazione; nessun main/tag/release o intervento su eFuse/chiavi.

## Problema dimostrato e ipotesi da provare

FW-RAD-FRESH-01. Sul riferimento d241 e sulle varianti di sola osservazione,
avviiWiFi conADC causano datiPower troppo vecchi. Trace67aa: pausa proprietario
77457us e dato166353us al fault. Trace539e: pausa78076us, fault a11441955us con
dato157457us; derivazioneSDK inizia11368817us e dura68978us a priorità23,
terminando poco prima del risveglioSafety/fault. La coppiaI2C resta valida:
failure/retry0.5BLE separati sono passati. Un'altra riproduzione è avvenuta presto
nello startWiFi: proteggere solo una funzione crittografica non basta come garanzia.

Gerarchia attuale: Safety5 e workerI2C4, timerSDK22, WiFiSDK23. Quest'ultimo può
ritardare sia il timer che il proprietarioPower e l'avvio del worker. La lease24
della sola coppia protegge il bus quando il worker è già in esecuzione, non il
tempo precedente. L'esperimento rende WiFi interrompibile dai servizi esistenti.

## Unica variazione funzionale

Flag `SBB_EXPERIMENT_WIFI_TASK_PRIORITY`, defaultOFF. In Platform, wrapper
trasparente dell'API FreeRTOS `xTaskCreatePinnedToCore`, per SDK5.5.4. Cambia
soltanto la richiesta con nome esatto `wifi`, priorità23 e core0 in priorità4;
stessi entrypoint, argomento, stack, core, handle e valore di ritorno. Tutte le
altre creazioni passano identiche alla funzione originale. Verificare che il
driver usi realmente quell'API e osservare la priorità durante la connessione.

Nessuna modifica al codiceSDK, alle funzioni/parametri crittografici, alle
password, al supportoWPA2/WPA3/SAE, alla sicurezza o alla loro persistenza.
Nessun nuovo task, timer, queue, lock, buffer o stack configurato. La priorità4
vale anche in regime: l'eventuale impatto su servizioRF/throughput va misurato,
non presunto nullo. Non adottare una perdita funzionale per ottenereSafetyPASS.

Proprietà: il creatoreSDK conserva il task e ne gestisce la distruzione come
prima; il progetto non conserva handle né li riusa. Evitata una nuova gestione
di lifetime per handleSDK. Metadati facoltativi di banco≤12B sotto il flag
diagnostico, zero nuovi dati funzionali persistenti, zero allocazioni/IRAM.
Incremento statico atteso≤32B includendo allineamento; rivedere il frame wrapper.

## Alternative e rischi

- Conservare23 e alzare Safety/I2C/timer: modifica più ampia, richiede valutare
  anche risvegli prima della coppia e recuperi bus; non scelta per questa prova.
- Cambiare core al WiFi: sposta il blocco sulla VM e sui timerutente; non scelto.
- Sostituire password conPMK: rischioWPA3. Cache trasparente: nuovi dati segreti
  condivisi/lifetime. Nessuna di queste modifiche viene applicata.
- Aspettare la nuova lettura dopo una scadenza già superata o allargare150ms:
  nasconderebbe la pausa; vietato in questo esperimento.

Rischi: prontezza WiFi sotto carichi concorrenti, autenticazione/reconnect,
interazione con tcpip/BT e dipendenza daABI/nome/prioritàSDK. FlagON consentito
solo con SDK5.5.4, rilevamento esplicito applicazione della mappa. UpgradeSDK
richiede nuova revisione. Il mancato match non è un successo sperimentale.

## Prove e criterio di scelta

Confronto con539e, stessa diagnostica, SDKconfig/clock/stack/buffer/capacità.
Un solo caricamento, tre cicli brevi con ADC, nessun debugger nel carico,
metadati dopo Stop/Delete. Soglie100ms/150ms/3000us e tutte le altre invariate.
Confrontare pausePower, intervalli campioni, età al fault, errori/retry/lease,
statoSafety, datiADC e risorse; distinguere durataCPU da tempo trascorso.

Se migliora senza anomalie: dieci cicli con entrambe le radio eADC, poiTCP eGATT
con cattureADC/digitali, timer1ms e marginiRAM/CPU/stack pertinenti. Richiedere
nessun trip o perdita osservata, nessuna nuova insufficienza, funzione radio
e criteri temporali non peggiorati. Qualifica lunga solo dopo beneficio concreto
e secondo i percorsi modificati. Non dichiarare una garanziaWCET da questi test.

Se inefficace o regressivo: flagOFF, ripristino normale OTA dell'artefatto539e
diagnostico o d241 di riferimento; recuperoSAF-04 solo dopo salvataggio degli
interventi. Nessun reset per occultare contatori o rifiuti. Aggiornare esiti e
architettura soltanto dopo le misure; tutti i collaudi non coperti restano aperti.

## Revisione R2 — prima del codice

Il candidato3375 (WiFi4) supera3+10cicli radio/ADC e non causa interventiSafety.
Il caso overlap conserva ADC15000 ma abortisce la cattura digitale150000 a1MHz
conHAL_IO, nessun faultSafety/riavvio, cleanup valido. Non è accettato come
soluzione completa. Il sampler è a4, ma Runtime/servizi consumatori possono
restare sottoWiFi4; il ringDMA conserva solo16128campioni, circa16ms a1MHz.
Un calcoloSDK di72ms può quindi affamare il consumatore senza bloccareSafety.

Unica variazione R2: stessa mappa di creazione, WiFi23→2 anziché4, per dare
precedenza anche ai servizi3 esistenti. Nessun altro parametro o risorsa cambia.
Rischio maggiore di ritardo radio sotto carico: verificare overlap identico,
3+10riavvii, TCP/GATT e timer prima di qualsiasi adozione. Stessa delega e
ripristino documentati sopra; nessuna nuova approvazione nominativa dichiarata.
Se overlap fallisce ancora, fermare la promozione e distinguere overflow DMA,
FIFO/consumatore e altri erroriHAL_IO con diagnostica mirata. Conservare3375 e
fallimento come riferimento; nessuna riduzione della cattura o soglia.

## Scelta dopo i controlli R2 — non è adozione release

R2WiFi2 supera3+10cicliADC ma non risolve il digitale150k, che fallisce anche
conentrambeREADY;15kPASS, soloWiFi150kPASS, radioOFF150kPASS. Il vantaggio
specifico ricercato dallaR2 non è dimostrato. TCP60s/3ADC15000PASS dopo refresh
IPDHCP; GATTsetupfallito prima dell'autenticazione, ancora da qualificare.
VM17/eventi15/debug11/impostazioni17PASS sul binarioR2 congelato. Questi esiti
non promuovonoR2 né lefunzioni non coperte.

Per le verifiche successive si torna alla mappa23→4 dell'esperimentoR1, che
aveva già risolto i3+10cicliADC. Ripristinare il solo valore sorgente a4 e usare
l'artefatto3375a16a già congelato/auditato: nessun'altra variazione funzionale,
SDKconfig o diagnostica. Prima del ritorno attendere cleanup dei testR2 in corso.
Rieseguire TCP/GATT/timer/risorse sulle parti radio, senza attribuire loro iPASS
R2. Il problema digitale lungo restaFW-DIG-RAD-01, non archiviato come innocuo.
Nessunabbassamento permanente priorità deciso da questi screening; flagOFF.
