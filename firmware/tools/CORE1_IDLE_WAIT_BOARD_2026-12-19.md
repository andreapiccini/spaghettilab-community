# Esito corrente R4 — confronto fisico riuscito

Scheda B, boot153, stesso binarioONf6e1ab70/sourcefb240d3,60s per modalità. Caricamento83,64s e conferma avvio osservata. Nessun programma, peer o carico,240MHz; nessuna modifica Registry/Flow riapplicata.

| Misura | Attesa1ms | Attesa2ms | Differenza |
|---|---:|---:|---:|
| Core0 occupato |46,0690%|43,6781%|−2,3909punti|
| Core1 occupato |37,3032%|27,3595%|−9,9437punti|
| Media core |41,6861%|35,5188%|−6,1673punti|
| Giri Runtime/s campionati |505,01|334,84|−33,70%|
| Attesa richiesta media |1000µs|2000µs|+1000µs|
| Tempo lordo fase coda |1253,73µs|2178,77µs|include attese/IRQ|

Filtro consumo superato. TestimoniF08F29/25finestre, tutte le19200attese contate del ramo esteso effettivamente estese; richieste medie2000µs confermate. Nel ramo originale29586timeout e110wake (99,6296% timeout); esteso19092timeout e108wake (99,4375%). Finestra iniziale esclusa; coperture dei due insiemi diverse, non confrontare direttamente i totali come frequenze. Nessun timer/completamento owner/untagged nelle finestre; wake generici, origine specifica non attribuita. Conteggi per tutti i giri, non estrapolazioni1/16.32livelli ripristinati e0altriINFOBus soppressi, stesso boot, nessun errore nel segmento,16righe isolate eIdle.

**Risultato di banco, non ancora modifica produttiva**: il guard diagnostico controlla assenza di protothread, non tutti i lavori manuali/di manutenzione. Occorre un predicato completo di inattività e risvegli/deadline verificati prima dell'adozione. Nessuna garanzia con applicativo/rete attiva o sulla latenza di comando dedotta dal banco vuoto. Il minor costo per giro resta una direzione utile da combinare successivamente con la cadenza, non una variante Registry già adottata. Prodotto ordinario OFF2716 ripristinato con OTA73,52s e conferma avvio osservata, Idle/16righe isolate e diagnostica OFF. Owner6 chiuso regolarmente e porta USB libera. Nessun nuovo benchmark OFF/readbackSDK/slotseq: il59% letto subito dopo avvio non è una media stabilizzata.

[Evidenze confrontoR4](evidence/2026-12-19-core1-idle-wait-r4-board/comparison.json). Build/config/IRAM/checksum e audit RAM/stack superati:48byte solo diagnostica,0prodotto, frame esistenti invariati, codice OFF identico. Nessuna regressione host usata come evidenza di consumo CPU. Nessun criterio originale chiuso. I tentativi precedenti qui sotto sono cronologia, non stato corrente.

# Core 1: attese e cause dei risvegli

Banco B/UID30962499065124, USB singola, nessun programma/peer/carico,240MHz. [Piano diagnostico](../docs/architecture/AUTO_CORE1_IDLE_WAIT_PROBE_2026-12-19.md). L’attesa blocca solo Runtime: il core può eseguire altri task o Idle. Ridurre lavoro per giro senza controllare la frequenza dei giri non garantisce riduzione dell’occupazione totale.

## Dato fisico già verificato

Nel segmento originale60s della provaR3, contando ogni ritorno dalla coda e scartando la prima finestra a cavallo dell’ancora: **29584timeout e112eventi**, cioè **99,6228% timeout**. Tutti112eventi sono HAL_OPERATION_WAKE; nessun timer, completamento owner o non-tagged nelle finestre. Sono avvisi generici, non112operazioni applicative: l’origine specifica richiede ulteriore tracciamento. Non esiste un timer periodico Runtime separato: lo scheduler impone un massimo1000µs anche senza programmi; il wrapper richiama subito il giro. La HAL converte il timeout in tick, non fa busy-wait.

## Tentativo R3: i2ms non sono entrati

ONf660fea16309f43cd7c1aeb12f6e22a2ea9c77f50e781ec3d045c772966ae5ff,1447968byte, sourceeab623f. OTA75,62s e confermaavvio osservata; originale60s validato. Il secondo segmento non supera il guard: scheduler_init inizializza stopped=0 anche con count=0. **Non è un confronto1contro2ms e non attesta un beneficio CPU.** Il validatore ha fermato la prova; stato candidato resta completed=false. Il modulo Python del decoder era già caricato durante il segmento originale: la revisione preparata sul file durante l’esecuzione non ha alterato il controllo effettivamente eseguito. I sorgenti archiviati ripristinano quel validatore rigoroso; post_screen non è stato eseguito.

Tabella32livelli ripristinata dal finally, porta chiusa all’errore. Una nuova sola lettura USB non risponde: nessun flash successivo. Richiesto ricollegamento fisico. Ultima immagine confermata ONf660; nessuna attestazione di stato attivo dopo il timeout. Prima build fermata per header interpreter mancante, nessun flash; build corretta e revisione con armamento conservate separatamente.

## Revisione pronta, non caricata

R4 sourcefb240d3/ONf6e1ab70d0bbc98dcf5d99d6d99295a228e7a7e0eeceff86fa599a594dc5392a/1447952byte. Guardia sul numero effettivo di contesti==0, attesa originale1000, shutdown assente e armamento WARNING→INFO dopo avvio originale.48byte solo diagnostica, RAMproduttiva0; frame esistenti invariati, helper48/32byte, codice macchina/relocation/sezioni allocate OFF identici al precedente. ConfigSDK byte-identica/IRAM/checksum superati. Non caricare finché USB non è recuperata e lo stato verificato.

Per R4 usare un nuovo owner esclusivo e nuovi filecomando: work/core1-idle-wait-r4-2026-12-19/screen_persistent.py.60s originale e60s esteso stesso binario/boot. Non modificare controller o decoder mentre sono in esecuzione. Confermare testimoni estensione e richiesta media2000µs prima di dichiarare il confronto. Poi ripristinare prodotto OFF2716 con conferma avvio; nessuna adozione produttiva automatica dell’attesa2ms.

## Audit necessario prima della soluzione definitiva

| Percorso | Meccanismo esistente | Verifica ancora necessaria |
|---|---|---|
| Comandi scheduler/programmi/debug | enqueue e scheduler_on_event inviano wake sulla coda Runtime | Gara fra pubblicazione e risveglio, coda piena, Stop/Start e completamento correlato |
| IRQ | anello più notifica Runtime | Rientro mentre si decide di dormire, overflow e lavoro residuo |
| Registro remoto | callback di richiesta/risposta inviano wake | quiescent pubblico non copre da solo tutti i trasferimenti remoti e timer di salute |
| Cattura/recorder | mailbox e wake da Comm | Stato claimed può precedere job.reserved: il solo quiescent non basta come predicato di assenza lavoro |
| Righe/VPORT | completamenti e manutenzione Runtime | Settling1ms, sequenze5ms e verifica10ms: nessun allungamento indiscriminato durante attività |
| Program manager | comandi e manutenzione manual/reconfigure/trial | deadline e stati pendenti indipendenti dalla presenza di protothread |
| Runtime/heartbeat | massimo normativo500ms | Cap di manutenzione e periodicità dichiarati; Safety resta indipendente |

Il possibile risparmio a banco vuoto non qualifica questi percorsi, applicativo o rete attiva. Prossimo piano produttivo dovrà discriminare inattività reale e lavoro pendente, mantenere risveglio per eventi e attendere la scadenza corretta. Nessuna piccola ottimizzazione Registry/Flow scartata riapplicata; task160MHz/DFS rinviati. Nessun criterio originale chiuso.

[Evidenze R3 e fallimenti](evidence/2026-12-19-core1-idle-wait-r3-not-entered/guard-diagnosis.json).
