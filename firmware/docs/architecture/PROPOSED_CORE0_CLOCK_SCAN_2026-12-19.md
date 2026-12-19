# DEC-CORE0-CLOCK-SCAN-20261219 — proposta da approvare

Stato: **APPROVATA; implementata, screening rapido favorevole**. Il19 dicembre2026 l’utente risponde «si» alla richiesta esplicita di approvare questa prova. L’utente autorizza di proseguire l’analisi e chiede prima un obiettivo di occupazione Core 0. Le regole AGENTS.md richiedono un piano e conferma prima di interventi potenzialmente incidenti sul protocollo temporale. L’approvazione riguarda solo il perimetro descritto sotto.

## Obiettivo operativo proposto, distinto dai requisiti

Come guida dell’ottimizzazione: Core 0 medio40–50% su scheda singola/programma vuoto; entro60–65% su un carico rappresentativo più completo, verificando comunque deadline, errori e perdita dati. È un margine prudenziale proposto, non una soglia fisica universale né una nuova accettazione formale. L’utente non ha ancora confermato questi obiettivi e il requisito originaleCPU<5% non viene modificato o chiuso. L’occupazione percore deriva dai contatoriIdle SDK su finestre reali, non dal tempo di CPU dell’host.

Il riferimento misurato suB dopo la prima ottimizzazione è Core0 65,4238%, Core1 41,7700%, CANapp41,0562% di un core. Fonte9f2402e; osservatoreON531524f0. La scheda è attualmente sullo stesso algoritmo con osservatoreOFF164bb209, slot1/seq6/SDK VALID, ultimo controllo boot_count64 invariato. Nessuna nuova prova o scrittura eseguita per questa proposta.

## Perché conservare il servizio rapido

Il contestoCAN aspetta un frame al massimo1000µs (`WAIT_CAN_US`); se arriva un evento prima, procede subito. A ogni giro serve bridge, discovery e quote. TXterminali, richieste in scadenza, frame ricevuti e invalidazioni devono mantenere i limiti esistenti: il loro servizio non viene rallentato.

Le cadenze applicative sono differenti: heartbeat901–1000ms, pubblicazione sincronizzazione900ms, dominio1s, witness/guardia richiesta100ms, censimento32s, perdita peer3s e discoverySILENT oltre1s/LOST a3s. Queste durate non autorizzano a dormire indiscriminatamente fino alla pubblicazione successiva: messaggi, variazioni e scadenze intermedie restano da servire. Il carico attuale combina scansioni, lock, verifiche e trasferimenti; non è ancora profilato internamente per funzione. Non attribuire una percentuale precisa a questo singolo loop.

## Modifica minima proposta

TicketCAN-01 e contestiCTX-01; protocollo e clock descritti in `reference/07_dati/dati_3_protocollo_can.md`, `reference/08_interno/interno_4_ponte_can.md` e contestiD83. Nessuna nuova decisione normativa sui tempi. File funzionale solo `middleware/can_bridge/clock_network.c`, nella scansione circolare dei125indirizzi che sceglie un witness non ancora verificato.

Dopo l’aggiornamento dei peer e l’eventuale invalidazione del lower_owner, confrontare i16byte esistenti `known` e `verified` sotto il `bridge.lock` già mantenuto. Se identici, lasciare `all=1` e `query_node=0` senza eseguire il loop125volte. Altrimenti eseguire **il loop originale integro**, mantenendo ordine circolare e scelta del primo candidato. Nessuna cache o nuova struttura.

Motivo: con i due registri uguali non esiste un bit `known && !verified`; il loop originale non modificherebbe all/query_node. La condizione di uguaglianza è conservativa: anche con bit verificati aggiuntivi o bit inutilizzati diversi si esegue il codice originale. Tutta la prova avviene sotto lo stesso lock, dopo le mutazioni rilevanti e prima delle decisioni originali. Se questa equivalenza non è confermata durante l’implementazione, fermare la variante interessata invece di aggiungere ipotesi o stato.

Non rimuovere il distinto loop di aggiornamento dei125peer, censimento, lower_owner, invalidazioni, fencing, challenge, epoch, pending, pubblicazioni o conferme. Nessuna modifica a election/authority, timestampISR, protocolli, formati, pinout, DMA, SDK, task/core/priorità, stack allocati, watchdog, Safety, frequenzaCAN1ms o limiti31peer/125indirizzi.

Risorse: zero nuova RAMstatica/heap/coda; massimo+32byte perframe compilato interessato, da controllare prima di caricare. Nessuna migrazione o nuovo contratto pubblico. Il beneficio atteso non è quantificabile prima del banco: potrebbe essere piccolo o nullo.

## Alternative e rischi

Rallentare tutto il contesto o rifare lo scheduling su eventi/scadenze avrebbe impatto molto più ampio e richiederebbe un altro piano; escluso. DMA non esegue questo confronto di stato del protocollo, quindi non è l’alternativa a questo loop software. Un bitset persistente o nuovi contatori cache richiederebbero ulteriori risorse e coerenza su ogni mutazione; esclusi.

Rischio principale: saltare una verifica ancora dovuta o alterare selezione/fencing. La strada di fallback resta identica per qualunque differenza nei registri. Questo non elimina la necessità di verificare peer non rispondenti, nuova presenza, censimento che azzera verified, lower_owner e boot disallineati. La prova hardware resterà inizialmente con singola scheda e non qualifica da sola rete o precisione temporale.

## Esperimento snello e scelta

1. Riutilizzare il riferimentoON531524f0 già misurato, se schedaB/config/flag/carico sono invariati; dichiarare che è una campagna precedente e confrontare anche finestre da60s ricavate dai dati. Se cambiano le condizioni, riferimento nuovo da60s, non600s.
2. Verifica di identità/Idle/righe e build del solo candidato con stessoSDKconfig, CPU240MHz e osservatoreCPUON/CANOFF già approvato. Controllare delta risorse, immagine/IRAM, sorgente/hash. Nessun nuovo backup/readback completo di routine.
3. Un solo caricamento viaFlow con le protezioni esistenti, medesima connessione mantenuta. Riscaldamento dichiarato separatamente; integrare stabilità postavvio nel minuto di acquisizione invece di aggiungere un altro minuto. Registrare confermaOTA, entrambi i core, task, RAM, boot/errori e perdita dei log. Nessun allargamento di timeout.
4. Screening fisico60s con finestre integre. BeneficioCore0>1punto come filtro sperimentale; Core1/RAM e anomalie sempre espliciti. Se Core1 aumenta oltre1punto o compare una regressione, non promuovere automaticamente: riportare il dato e ripristinare il candidato noto se necessario. Nessuna stima di guadagno dai soli loop evitati.
5. Dopo beneficio, controlli brevi pertinenti `can_clock_network`/`can_clock_core` per i casi sopra, normali e sanitizzati; campagne complete e rete al consolidamento. L’osservatore può restareON durante la sessione di banco e vaOFF alla fine. Rilettura delle immagini al checkpoint finale o per un’anomalia concreta; ripristino disponibileOFF164bb209/ON531524f0 e backup privato esistente. Non ritentare flash dopo un timeout senza verificare lo stato.

L’approvazione richiesta riguarda solo questa condizione locale e il suo confronto rapido, non un nuovo scheduler, nuovi periodi o un alleggerimento delle funzioni.


## Esito dello screening

Fontef7a2bab; Core0 65,48→62,19% confrontando60s, RAMstatica0B e stack+16B.57casi clock normali e57sanitizzati passati dopo il beneficio fisico. OsservatoreON conservato nella sessione e readbackSDK rinviato: non è una qualifica completa o multi-scheda. [Rapporto e stato attuale](../../tools/CORE0_CLOCK_BOARD_2026-12-19.md).
