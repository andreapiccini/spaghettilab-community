# DEC-R2-EVENT-SERVICES-B-20261222 — piano prima del codice

Delega e richiesta esplicita22dicembre: servizi inattivi senza giri ripetuti,
confronto soprattutto sulla media. Il gruppoA ha media+200,78µs controe10+173,22:
non selezionato come riferimento, pur essendo funzionale e con più giri completati.
B è un assetto combinato sperimentale A+B,confrontato direttamente con e10;
non sommare risparmi o presentare A come già qualificato. Nessun nuovo task.

## Registry completamente vuoto

Flag defaultOFF SBB_EXPERIMENT_R2_EVENT_SERVICES_B,richiedeA eR2firstresume.
Nuovo atomic_uint4B,allineato,conservativo: indica che il registry potrebbe avere
lavoro. Init0. Sotto registry.lock pubblicare1:
- dopo Build con almeno un dispositivo;
- prima di notificare Runtime quando enqueue/completamento crea lavoro;
- nella notifica delle richieste/risposte remote.

Il getter0 salta tutto device_registry_round. Se1,percorso originale completo.
Dopo il giro,sempre sotto il lock,può diventare0 SOLO secount0,nessun ingresso/
uscita remoto,nessun wakependente e registry_quiet_locked conferma assenza di
richieste/token (incluse rispostePOSTED non ancora consumate). Con dispositivi
configurati resta1:qui non si riducono frequenze,timeout,retry o controllo qualità.
Il controllo quiet costoso si fa solo per count0 ed è al termine di un giro
riattivato,non a ogni unlock. Nessuna osservazione di campi privati senza lock.

Il publisher conserva il wake originale. Inserimento dopo un vecchio load0
lascia lavoro pubblicato e risveglio pendente; nessuna notifica diventa consenso
o sostituisce le verifiche di peer/generazione/permessi. Risposte replay già
complete rimangono nel cache esistente e vengono servite dal callback CAN;
non sono un job Runtime ancora attivo. Eventi su registryvuoto devono comunque
ricevere la risposta/rifiuto originale,senza disabilitare CAN o servizi.

File:registry_private,device_registry.c,commands.c,remote.c e CMake;non cambiare
API pubbliche o package. Wrapper/helperinterni gated,dipendenze invariate.
Massimo8Bstatici conpadding,0heap/IRAM,frame+32B,testo+1KiB controA;budgetglobali
R2 invariati. DefaultOFF segueil codiceoriginale. Nessuna migrazioneCore0 ancora:
quella richiede il piano di ownership e lifecycle della VM già concordato.

## Verifiche e misura

Rieseguire19gruppi ASan/UBSan,6nativi,5OFF e casi registry/remote su ingresso
mentre vuoto,reset/nuovoBuild,timeout/replay e consegna deirisultati. Negativo
privato che non pubblica1 prima dei wake deve fallire i casi esistenti di
comandi/risposte;mai firmware. SDKconfig/protezioni identici,flagA+B soltanto,
IRAM e memoria/frame auditati. Nessun mutante sul target.

Una nuova immagine poi stessoasset sostenuto60s/stessaBsolaUSB/stessaINFO,
comparemedia con173,2196µs di e10,non con p50. Picchi riportati separatamente,
criteriooriginale±1ms resta registrato senza riscriverlo. Se utile:replica,prove
funzionali fisiche,VM07/32contesti,risorse e reset dopo qualsiasi debug. Se non
utile ripristinare esattoe10SDKconfermato. Non promuovereA/B nei defaults e non
chiudere criteri originali,main/tag/release/CI. Documentare ciò che resta da fare.

## Esito dello screening fisico

A+B:31449attese,media+197,133µs,max1243,1oltre+1ms,zeroanticipi.
Rispetto a173,2196µs di e10nessun beneficio medio:non selezionato.
DefaultOFF,nessuna adozione implicita né chiusura di criteri.
[Prove portabili](../../tools/evidence/2026-12-22-r2-event-services-b/README.md).
