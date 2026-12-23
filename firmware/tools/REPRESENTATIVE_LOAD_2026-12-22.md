# Carico rappresentativo e soglia di soddisfazione — 22 dicembre 2026

## Scelta concordata

Andrea concorda di verificare un carico rappresentativo e, se adeguato, fermare questo giro di ottimizzazione CPU per passare ai collaudi. Soglia di questa fase: almeno20%diCPUlibera percore (media occupata<=80%), ritardo aggiuntivo medio<=100µs, acquisizioni complete. Picchi e criterio storico noearly/nooltre+1000µs restano registrati separatamente e non sono allargati. Non cambia automaticamente ogni criterio originale dei106ticket e non è una garanzia per qualsiasi applicativo.

## Carico e metodo

Una scheda con solaUSB, senza sorgente nota sugli ingressi. Due attività VM a10ms/100ms, publish1Hzciascuna,120cattureDMA1000campioni10kS/s:60suRow2 e60suRow3,alternate,una coppia ogni secondo. Circa20%dutyADC,240000ButilitrasferitiUSB in60s. API/HAL corrente ammette una singola riga analogica attiva: nessun test di due canali simultanei/streamcontinuo o accuratezza analogica.

Statistiche dei timer separate perPT tramite time_now dopo wait_until (include costo VM della lettura), dal loro avvio alla pausa finale; includono riscaldamento e lettura finale. CPU solo sufinestrecomplete RTOSIdle dentro il minuto delimitato daMCU. La statistica non è ciclo-per-ciclo e ISR possono essere attribuite al task interrotto. Nessun programma utente reale, motore/display/CAN/radio qualificato da questa prova.

Usate due immagini già compilate, senza modifiche firmware:ac055strumentata perCPU e7adcsenzaCPUobserver per stessocarico/tempi. AssetSHA25683674d730ed804672d77681d21fe30fee9ddc07e864ff7f2910dda45d58f5989. Piano fissato prima dell'avvio, evidenze [qui](evidence/2026-12-22-representative-load/README.md).

## CPU strumentata — risultato acquisito

|Core|Occupata media|Libera media|Peggiore finestra completa occupata|
|---|---:|---:|---:|
|0|53,40%|46,60%|54,04%|
|1|49,38%|50,62%|50,48%|

Copertura56,932269s;120catture complete,60000campioniperingresso. Nessun reset/crash/cambioarchivio/interventoSafety, righe isolate dopoStop/Delete, log ripristinati. Timer10ms6238eventi media32,672µs,max1098µs,2oltre1000µs,0anticipi. Timer100ms624eventi media41,519µs,max642µs,0oltre1000/anticipi. CriteriCPU/media/completezza SUPERATI, criterio stretto picchi NON SUPERATO nell'immagine strumentata; dato non cancellato.

Il precedente caricoVM1kHz+ADC dava65,75%/96,07%: **è un carico diverso**, non un miglioramento del firmware ottenuto in questa prova. Lo stesso firmware può avere buon margine a100Hz e poco a1kHz: la capacità dipende dal lavoro richiesto. Non dedurre che qualunque task aggiuntivo a1kHz non abbia conseguenze.

## Versione senza osservatori CPU

Prima prova7adc completata:120catture complete. Timer10ms6236eventi,media112,228µs,max973µs; timer100ms624eventi,media40,228µs,max657µs.0anticipi/oltre1000µs suentrambi. Criterio medio100µs NON SUPERATO sul10ms; si conserva il fallimento. Replica identica60s senza flash per verificare variabilità; nessuna percentuale CPU attribuita alla versione senza strumenti. Il confronto non dimostra da solo che ogni differenza sia dovuta all'osservatore.

## Dopo questa fase

Se il profilo concordato risulta soddisfacente, niente nuove ottimizzazioni CPU speculative. Proseguire con collaudi applicabili, diagnosi origine erroriPower prima dell'adozione delretry, casi temporali ancora aperti e CAN/periferiche esterne quando disponibili. Niente tag/main/release e nessuna dichiarazione tuttefunzioniqualificate.

## Replica e decisione esplicita Andrea

Replica7adc identica senza flash:120/120catture;10ms6234attese,media31,999µs,max1070µs,1oltre1000;100ms624attese,media30,490µs,max1055µs,1oltre1000.0anticipi. I criteri originali dei singoli tentativi restano FALSE: prima prova supera la media100µs, seconda supera il limite picchi1000µs. Non scegliere soltanto il tentativo favorevole né modificarne i JSON.

Andrea accetta esplicitamente112µsmedi su10ms, circa1,12%, per questo profilo; questo chiude l'obiettivo pratico della faseCPU/media senza cancellare i picchi né cambiare altri contratti. Frequenze rare finali empiriche: timer10ms1su12470oltre1000µs,max1070µs; timer100ms1su1248oltre1000µs,max1055µs. Solo osservazioni sul banco, non periodicità garantite o stima stabile da un singolo evento.

Metadati fuori finestra, boot398:24551Bordinari interni liberi,7788BRTCseparati,162748BPSRAM. Questo boot NON ha creato workerPulse: non confrontare direttamente con20095Bdel precedente boot che aveva Pulse+ADC per rivendicare altro recupero. Power16errori/16retryrapidi,successiva letturaERR_OK,0pendenti,nessuninterventoSafety; timestamp ultima lettura212995661µs,lastfailure179137809µs. Contatori relativi a tutto il boot (due prove, warmup e stop), non ai soli120secondi o alla sola ADC. Origine ancora aperta; non dichiarare problema risolto dalretry. Contatori del precedente bootCPU non recuperati.

Probehaltlimitato, resume, normale reset398→399; guard10sPASS,VMIdle,16righe isolate,crash0 earchivio invariato. Owner81 vivo,14comandi completati,nessunaltroaccodato alcheckpoint. Immagine7adc senzaCPUobserver installata e confermataSDK, nessuna modifica codicefirmware/commit/tag. Si passa ai collaudi funzionali; restano questioni temporali/Power ehardwareesterno, nonaltreottimizzazioniCPU speculative.
