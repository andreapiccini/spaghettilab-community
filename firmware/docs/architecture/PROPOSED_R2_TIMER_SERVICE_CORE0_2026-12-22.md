# DEC-R2-TIMER-SERVICE-CORE0-20261222 — piano prima della configurazione

Sessione timing delegata dall'utente. VM-03/CTX-01/HLT-01, manuale 7 e contesti
Runtime/Core0. Prova separata, non modifica le soglie né chiude criteri originali.

## Ipotesi verificabile

Riferimento e10, R2 first-resume/Q16, tutti gli esperimenti scartati e osservatori
OFF. Attese sostenute e10: media +173,24µs, massimo +885µs; sotto100µs aperto.
Recovery-empty ha un picco +1426µs e viene scartato nonostante throughput migliore.
Non attribuire automaticamente quel picco al hint o a FreeRTOS.

SDK locale ESP-IDF5.5.4: Runtime è pinned Core1/priorità1; FreeRTOS Tmr Svc è
priorità1 senza affinità, tick1000Hz. Il daemon è un task di sistema, distinto
da esp_timer. Il driver TWAI onchip usa xEventGroupSetBitsFromISR, che può
richiedere il daemon. Un task di pari priorità sul Core1 può contendersi un
turno; l'ISR di wake non garantisce di scavalcare un pari priorità. È un'ipotesi,
non ancora l'attribuzione misurata dei picchi. Non alzare Runtime né ridurre CAN.

## Intervento e invarianti

Solo configurazione STANDARD SDK: pin del task esistente Tmr Svc al Core0.
Priorità1, stack, coda, timer callback, watchdog/assertion/wrapper, frequenze,
clock240MHz e tutti i task utente restano invariati. Zero task o buffer nuovi.
Nessun codice SDK modificato. Altri esperimenti (operand/recovery/poll/IRAM/
indice) OFF, reference e10 invariato nel comportamento applicativo.

Tre chiavi SDK ammesse, e soltanto queste:
- CONFIG_FREERTOS_TIMER_TASK_AFFINITY_CPU0: non impostata → y;
- CONFIG_FREERTOS_TIMER_TASK_NO_AFFINITY: y → non impostata;
- CONFIG_FREERTOS_TIMER_SERVICE_TASK_CORE_AFFINITY: 0x7FFFFFFF → 0x0.

È una variante privata di banco, nessuna modifica ai defaults del prodotto.
Generare diff completo prima/dopo e respingere qualunque altra differenza,
compresi valori derivati inattesi. Gli audit che normalmente richiedono config
identica possono accettare SOLO questa lista esatta per questa variante, senza
allargare i controlli comuni. Ricostruire gli artefatti, non riusare un binario
precedente nella cache. Registrare hash/flag/SDK/sorgenti.

## Limiti, risorse e prove

Core0 potrebbe ritardare il daemon sotto carico: non dichiarare qualificato
il CAN multi-scheda o il worstcase con il banco USB vuoto. Preservare CAN/USB e
controllare progressione dei task, avvio/OTA/Flow. Nessuna autorizzazione a
spostare altri task o cambiare le priorità. Niente migrazione dei dati utente.

Aspettativa zero statici/heap/IRAM/stack aggiuntivi; tollerare solo differenze
di codice SDK spiegate dalla scelta di affinità (max2KiB testo), conservare i
budget globali R2 (statici4KiB/IRAM4KiB/testo64KiB/heap12KiB e frame256B).
Confrontare il codice applicativo critico con e10, audit compiler/protezioni e
SDK config completo. Non pretendere che test SIM misurino il pinning SDK.
Host dei sorgenti applicativi pertinenti invariati; build SDK è la prova della
configurazione. Non promuovere i fallimenti precedenti a passaggi nuovi.

Un caricamento e60s stessiasset1/10/100ms+compute/USB/INFO. Solo se beneficio
senza regressioni:60s sostenuti,VM07originale,32contesti,risorse e verifica
metadata che Tmr Svc sia Core0/priorità1. Dopo debug reset normale e nuova salute
prima di tempi/OTA. Nessun snapshot grezzo di RAM/flash o chiamata SDK da debugger.
Se non utile o emergono nuovi sforamenti/anticipi/reset/progressi mancati,
ripristino esatto e10,confermaSDK e salute. Restituire poi anche la cacheSDK alla
config originale. Nessunmain/tag/release/CI o criteriooriginale chiuso.

## Esito — scartato

Config SDK modificata esattamente nelle3chiavi previste,1983chiavi confrontate;
flag applicativi identicie10 e206sezioni codice/literal dei4modulicritici
identiche alla fonte esattae10. Zero statici/testo/IRAM/frame aggiuntivi.
15gruppi funzionali host passati,non provaSIMdell'affinità.
Immagine0ef091/ELF5664c8,SDKboot348.60s:singolo mediana182,5,max569µs extra,
compute34205,81iter/s,simile e10;concorrenti1ms mediana201,max697;10ms202,5/609;
100ms210/549. Zeroanticipi/oltre1ms nei2250campioni. Prova sostenuta60s:
26581attese,media173,785µs,max1346µs,2oltre1ms,zeroanticipi/giàscadute.
Criterio fallito e nessun beneficio netto:scartata,nessuna adozione della config.
Non prova causalità dei picchi né smentisce ogni futuro uso diCore0. La sonda
TmrSvc/stack eVM07/32non eseguiti suvarianteesclusa. Cleanupregolare,boot348 e
archivio22/boot311invariati; ripristinoesattoe10richiesto.
