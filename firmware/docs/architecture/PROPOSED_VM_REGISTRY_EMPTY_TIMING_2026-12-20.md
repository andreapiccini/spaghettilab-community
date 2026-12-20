# DEC-VM-REGISTRY-EMPTY-TIMING-20261220 — proposta da approvare

**APPROVATA il20dicembre2026 («ok procedi»), prove concluse; non risolve1ms.**
Dopo recuperoUSB,sorgenti/candidato congelati verificati e caricati.
BancoR2+sonda+registro1c00c8f3:600eventi,18→5fuori1ms,max1571→1153µs,
calcolo+7,44%;originaleVM071/100oltre,max1116µs. Idle29,98%aggregato.

Verifica prodottoOFF prevista dal piano: solo maschere sullo scheduler
ordinario,senzaR2nésonda,immagine5ffff431. Calcolo69703,20→71681,22iter/s
(+2,84%),idle29,81%contro30,06%del riferimento(variazione piccola rispetto
alla risoluzione1%). VM07originale14/100oltre,max1431µs: ancora non conforme.
Confronti su boot diversi/finestre brevi,non worst-case o per-core.

8gruppi normali ordinari,5nativi normali+5sanitizzati passati,oltre i9+9del
preflight e4nativi della variantebanco. Statica ordinaria+8B,testo+272B,
nessun aumento frame; nessun simboloR2/sonda. Mantenuta sola variazione privata
per questo confronto,senza modificare altri contratti o codiceSDK.
Codice/test conservati in patch; logica ordinaria ripristinata e ripristino
hardware25d53 documentato nelle [prove](../../tools/evidence/2026-12-20-vm-registry-results/README.md).
Nessuna tolleranza o chiusura del requisito originale.

## Dati e ipotesi

La [diagnosi approvata](PROPOSED_VM_WAKE_LATENCY_DIAGNOSTIC_2026-12-20.md),
sullo stesso firmware/boot/carico con gateOFF/ON, raccoglie59intervalli validi:
56peggiori riprese avvengono con scadenza già passata prima della coda.
Le6riprese osservate oltre1ms appartengono tutte a quel gruppo. Coda6–39µs,
manutenzione precedente175–717µs. Sono tempi trascorsi, non CPU esclusiva;
la parte precedente alla coda include lavoro del giro precedente/attese/IRQ,
ancora non attribuiti a una singola funzione. [Prove](../../tools/evidence/2026-12-20-vm-wake-diag/README.md).

Una precedente misura delle fasi identificava il registro prima/dopo come
blocco consistente; il tentativo remoto-vuoto del19dicembre ridusse248→126µs
per giro, ma aumentò i giri/s e fu respinto dal criterioCPU. Quell’esito resta
respinto: non è una qualifica per il carico odierno. Il nuovo obiettivo è
ridurre il ritardo ai timer e aumentare lavoro utile, verificando anche idle.
Non è ancora dimostrato che questo intervento basti a1ms.

## Modifica limitata

Solo middleware/device_registry/remote.c: due maschere private degli8record
outgoing.used e8incoming.state. Ogni lettura/scrittura sotto registry.lock,
aggiornata nello stesso punto della relativa transizione dell’array.
Quando una tabella è completamente vuota, uscire dal solo suo ciclo nel primo
lock già esistente. Con almeno un record presente continuare l’intero ciclo
originale, con copie/lock/resolver/rivalidazioni nello stesso ordine.

Rifare l’inventario degli scrittori sul sorgente attuale: init/reset, ammissione,
fallimento invio, completamento,timeout/cancellazione,invalidation/epoch,
DRIVER→REPLY e teardown. Non applicare alla cieca la vecchia patch.
Nessun record incerto/scaduto/ready è vuoto finché used/state lo considera vivo.
Cache risultati/replay resta indipendente. refresh_nodes e la scansione delle
richieste dei32dispositivi continuano sempre; capacità8/8/64/32, tempi/retry,
identità/token/generazioni e wake restano invariati. Nessun servizio rimosso,
nessuna cadenza ridotta, nessun raggruppamento di lock tra record.

## Perimetro e budget

DEV-04 e temporizzazioneVM-07; responsabilità CAN/Runtime e D10/D11/D12/D85/D86
invariati rispetto alla variante di bancoR2. Test/decoder/documenti pertinenti.
Nessun nuovo comando/API pubblica, protocollo,storage,hardware o modifica SDK.
Zero heap/task/code/IRQ; incremento statica ordinaria massimo8B; frame del
registro massimo+32B, stack allocati invariati. Nella variante con sonda:
statica totale entro96B rispetto25d53 (sonda attuale88B+massimo8B), frame totali
entro96B e testo entro8KiB. Verificare ELF e margine; superamenti richiedono
revisione, non riduzione di protezioni.

Si riprendeR2+sonda soltanto sul banco per confrontare una differenza alla volta.
La logica ordinaria rimane25d53 finché non qualificata e scelta; approvare
questo esperimento non promuove automaticamente la combinazioneR2.

## Prova e scelta

Inventario e controlli mirati di integrità, buildSDK/config/IRAM/budget; poi una
OTA e60s, stesso pacchetto wake_and_work della diagnosi, gateOFF nella stessa
sonda compilata. Riferimento già misurato:600eventi,18oltre1ms,max1571µs,
53421,21iter/s,CPUaggregata73,1935%. Boot differente dichiarato; non scambiare
la variazione diCPU per-core o per misura worst-case.

Confrontare tempi e calcolo utile; se non c’è beneficio o ci sono regressioni,
conservare e ripristinare25d53. Un miglioramento parziale lascia aperto1ms.
Se il risultato è promettente, ripetere il programma originale VM07 con fase
indipendente,100eventi e poi600nella stessa esecuzione se il breve passa.
Misurare anche idle e costo sul carico utile; niente soglie allargate o campioni
scartati. I dati della sonda accesa restano solo diagnostici.

Dopo beneficio fisico: test normali/sanitizzati di svuotamento→riattivazione
per entrambe direzioni, stesso slot,cache/risposte tardive/vecchie generazioni,
errori/timeout/reset e concorrenza CAN/Runtime. Poi suite complete/native,
quattroSDK,prodottoOFF,risorse,OTA/rollback/stabilità eCI della sorgente scelta.
Nessuna chiusura automatica dei criteri originali o tag.

Alternativa: proseguire con una sonda più dettagliata delle fasi successive
allo scheduler; nessun consenso qui a spostare servizi, anticipare timer,
variare priorità o introdurre polling più intenso. Ripristino sempre25d53,
conferma avvio,livelli log originali,righe isolate e USB rilasciata.
