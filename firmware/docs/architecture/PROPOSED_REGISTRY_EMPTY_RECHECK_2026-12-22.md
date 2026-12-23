# DEC-REGISTRY-EMPTY-RECHECK-20261222 — una sola leva

Piano autorizzato dalla delega CPU/timing22dicembre. La diagnosi fisica attuale
f7ea, lead16, mostra1012,50giri/s e253,25µs/giro trascorsi nei dueRegistry.
Tutte le12fasi sono tempi campionati1/16, includono lock/IRQ/checkpoint; la somma
non è una percentualeCPU. Core1 strumentato95,255%, decoder0errori/perdite.

Prima di nuovi contratti sui giri leggeri, provare SOLO il già implementato
SBB_EXPERIMENT_R2_EVENT_SERVICES_B. A restaOFF. Il piano storicoB prevedevaA+B;
qui il perimetro è diverso ed esplicito: il codice/CMake non richiedonoA e
l'hint è indipendente dai maskremote, debug e I/O diA. commands.wake e
remote.wake_locked pubblicano work sotto lo stesso mutex; Build nonvuotoalza1.
Con registry.count>0 l'hint non diventa0: tutti i dispositivi mantengono giri,
retry, salute e scadenze. Con count0 ilclear richiede quiescenza token/inbox/
outbox/wake; ingresso remoto pubblica1 prima delwake, mantiene handler/rifiuti.
Nessun servizio attivo viene diradato e nessuna nuova frequenza è introdotta.

La vecchia A+B era peggiore nella latenza e non selezionata: conservarlo.
Nuova ragione della prova: ora costo misurato e base22IRAM+lead diversa, una
sola leva isolata invece diA+B. Non sommare benefici e non presumere successo.

Fase1: stessa build strumentata di f7ea, unico flagB aggiunto;60s fisici con
stesso1kHz eprofiler. Nessuna modifica funzionale sorgente. Budgethint<=8B,
IRAMR2<=8192, SDKconfig byteuguale, stack/buffer/protezioni invariati. Se migliora
CPU eRegistry, fase2: togliere tutti gliosservatori temporanei e60s con stesso
asset temporale integrale, confronto con lead16 e32 senza observer. Tenere solo
seil compromesso è migliore; altrimenti esatto410a senzaobserver. Registrare
picchi, anticipi efallimenti senza cambiare criteri.

Consolidamento dopo beneficio: casi mirati registry/remoto vuoto/build/timeout/
risposte/replay ehostnegativo giàesistenti, VM07/32contesti, isolamento. Non
spacciare la scheda singola perCANfisico; non promuovere defaults/main/tag.

## Esito e singola variabile successiva

CPU profilataB16: Core1 95,255→79,492%, Registry253,25→17,40µs,
giri1012,50→1048,94. Tregruppi realiRegistry/commands/remote ASan/UBSan
passati dopo il beneficio fisico; non attestanoCANelettrico.
SenzaobserverB16, BIN6175,42785attese: mediaextra63,065958µs, max1417µs,
2oltre+1ms,0anticipi. Peggio di16senzaB52,78µs epeggio delmigliore32senzaB38,98:
nonadottato; criteriooriginale fallito, dati conservati.

Prossima variante: stessoBsolo eobserverOFF, passare soltanto lead16→32,
confronto60s fisici con identicoasset integrale. Confronto di latenza con410a
32senzaB, CPU79,492% resta dato delprofilo16B e NONsi trasferiscealla32B.
Nessun nuovo sorgente ocontratto. Budget/SDKconfig/protezioni invariati. Se
non migliora il compromesso orestano regressioni, ripristinoesatto410a;nessuna
tolleranza allargata népromozione implicita diB dopo la solaCPU.
