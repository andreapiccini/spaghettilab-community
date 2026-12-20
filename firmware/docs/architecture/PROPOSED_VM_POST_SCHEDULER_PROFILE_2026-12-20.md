# DEC-VM-POST-SCHEDULER-PROFILE-20261220 — proposta di sola misura

**APPROVATA dall’utente il20dicembre2026 («si procedi»), esecuzione conclusa il21dicembre2026.** Nessun nuovo algoritmo o ordine di esecuzione.
Usare gli osservatori già implementati per separare i servizi che seguono lo
scheduler, prima di proporre altre modifiche funzionali.

## Motivo

La sonda mirata precedente trovava56/59peggiori riprese già in ritardo prima
dell’attesa della coda: comprende lavoro del giro precedente/attese/IRQ,
non ancora attribuiti a un servizio. Il registro vuoto migliora i risultati
ma non risolve1ms. VarianteR2+registro:18→5outlier su600,+7,44% lavoro utile;
VM07originale1/100oltre,max1116µs. Solo registro sul firmware ordinario:
+2,84%lavoro utile,idle29,81%aggregato(simile al riferimento30,06%),
VM07originale14/100oltre,max1431µs. [Prove](../../tools/evidence/2026-12-20-vm-registry-results/README.md).
Limite±1000µs invariato; nessun tentativo è promosso come correzione completa.

## Configurazione concreta

Nella sola variante di banco riprendere la modifica registro già provata,
con scheduler/interprete ordinari: niente gestione temporaleR2 sperimentale.
Abilitare gli attuali SBB_DIAG_CPU_PROFILE,RX_COMPARE,RUNTIME_PROFILE, richiesti
insieme dal guardCMake esistente. CAN_PROFILE,COMM_PROFILE eIDLE_WAIT_COMPARE
restanoOFF; nessuna nuova sondaVM_TIMING. Nessun nuovo codiceSDK,API,record,
comandoFlow,formato persistente,task,IRQ o modifica del comportamento normale.

Il selettoreRX esistente va bloccato sul percorso ottimizzato già ordinario:
fonteTopologyDiscovery13 aINFO,attendere assestamento e verificare il record
RX_COMPARE_MODE.fast=1. Non confrontare due algoritmiCAN di nascosto. Tutti
servizi e livelliINFO funzionali mantenuti, nessuna soppressione log per
ottenere un vantaggio. Registry9INFO abilita soltanto il suo osservatore.

Raccogliere le12fasi già definite, stride1/16 e contatoregiri indipendente:
attesa/policy,coda,completion/shutdown/IRQ,registroprima,debug,scheduler,
registrodopo,I/O,meter,generator,righe,programmanager. Evidenziare le fasi
successive allo scheduler e il loro tempo medio per giro campionato.
La fasepolicy include anche la manutenzione finale del suggerimentoidle:
non reinterpretarla come sola attesa. Tempi trascorsi con lock/IRQ/preemption,
non CPU esclusiva e non attribuzione certa di ogni singolo outlier.

## Budget e invarianti

Questa configurazione ha più osservatori della campagna precedente, quindi
non usa il suo limite96B. Prima del caricamento verificare conELF/config:
RAMstatica aggiuntiva totale entro2KiB rispetto25d53,zero nuovoheap/task/code,
frame aggiuntivo massimo512B nelle funzioni coinvolte e testo entro32KiB,
sempre nello slot attuale. Stackallocati invariati,verificare watermark/margine
senza debugger durante le misure; eventuale snapshot separato alla fine.
Se il budget non passa,fermarsi prima delflash e rivedere il piano,senza
ridurre capacità o protezioni. L’allocazione dei pool esistenti non è ampliata.

SDKDebugOg protetto,Performance solo progetto,240MHz,tick1ms,core/priorità,
D10/D11/D12/D85/D86,Power10Hz/refresh,soglie/ISR/watchdog/assertion/rollback
invariati. Nessun cambiamento a reference/ o requisiti di accettazione.
Il maggiorebudget è temporaneo sul banco,non una nuova riserva del prodotto.

## Prova e risultato richiesto

Controlli decoder/gate/flags e buildSDK/IRAM/budget; poi unaOTA e confermaavvio.
Stessa immagine/boot/carico wake_and_work già salvato:60s osservatore delle
fasi disattivo e60s attivo tramite gate esistente. Gli altri osservatori
necessari restano nello stesso stato in entrambe le finestre. Salvare livelli
originali e ripristinarli. Confrontare tempi e calcolo utile per quantificare
il costo incrementale; il costo fisso dei profilatori compilati resta distinto.

Controllare sequenze,stride,giri,copertura,perdite e stabilità del boot. I noti
errori di attribuzione per-task sotto saturazione restano errori: non usare
quelle finestre per percentuali dei task. Le fasi e i giri sono osservatori
indipendenti, valutati con le proprie evidenze, senza trasformarli inCPU pura.
Non dichiarare1ms superato da una sondaON,né scartare outlier o errori.

Consegnare una graduatoria dei servizi successivi allo scheduler e ciò che
resta indistinto; solo dopo presentare un intervento funzionale mirato.
Nessun consenso qui a ridurre servizi/cadenze,spostare lavoro,alterarepriorità,
anticipare timer o cambiare il limite1ms. Ripristinare25d53,confermaavvio,
60s/righe isolate,livelli originali eUSB rilasciata. Nessun tag automatico.


## Checkpoint di esecuzione

Build e OTA confermate, confronto non concluso per errore del lettore Mac e
successivo timeoutUSB. Diagnostica ancora installata; riferimento non ancora
ripristinato. [Stato verificabile](../../tools/evidence/2026-12-20-post-scheduler-profile/README.md).


## Esito finale21dicembre2026

Recuperata USB, stesso boot204/carico60sOFF+60sON senza perdite.29finestre
complete/2813giri campionati; costo incrementale−0,6718% lavoro utile. Dopo
scheduler:righe117,71µs,registro76,52µs,programma71,25µs,misure70,46µs,
I/O31,43µs,generatore17,77µs per giro campionato. Tempi trascorsi con sonda,
IRQ/preemption inclusi,non CPU esclusiva o causa certa di ogni ritardo.
Errori per-taskCPU conservati,non usati per percentuali. WatermarkRuntime
13112B liberi nello snapshot separato,core poi ripresi. Riferimento25d53
ripristinato/confermato,boot205,60s+funzionali passati.1ms ancora aperto.
[Prove e riproduzione](../../tools/evidence/2026-12-21-post-scheduler-results/README.md).
Nessun nuovo intervento funzionale approvato da questo esito.
