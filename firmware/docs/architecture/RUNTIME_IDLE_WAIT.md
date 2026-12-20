# Attesa Runtime a riposo — DEC-CORE1-IDLE-HINT-CACHE-R2

Revisione approvata dall’utente, derivata dal [piano R1](AUTO_CORE1_IDLE_WAIT_INTEGRATION_2026-12-19.md) e dalla [revisione R2](PROPOSED_CORE1_IDLE_HINT_CACHE_R2_2026-12-20.md). Non riscrive scheduler, VM o servizi. Specifiche storiche sotto reference/ restano immutate; questo documento descrive la revisione esplicita di Entry. [Prove e limiti](../../tools/CORE1_IDLE_HINT_BOARD_2026-12-20.md).

## Politica e proprietà

`scheduler_wait_us` e `scheduler_next_wake` mantengono il contratto originale: 0 quando pronto, altrimenti fino a 1000 µs. Entry può attendere 2000 µs sulla coda Runtime soltanto con un suggerimento privato di inattività valido. Non aggiunge un sonno dopo un evento e non salta alcun `<modulo>_round`. Tutte le priorità, core, protezioni, capacità dichiarate e deadline attive restano quelle esistenti. Safety resta indipendente; heartbeat Runtime massimo 500 ms invariato.

`runtime_idle_cached` è scritto/letto solo da Runtime; startup lo azzera. È un suggerimento di scheduling, mai un’autorizzazione ad accettare risultati, ignorare errori o rilasciare risorse. Non conserva token, riferimenti o identità oltre un lock.

- Attesa originale diversa da 1000 µs o shutdown: suggerimento invalidato, percorso originale.
- Qualsiasi ricezione diversa da HAL_TIMEOUT, compresi avviso generico, timer, completamento ed errore: invalidazione prima dello smistamento.
- Tutti i moduli eseguono il giro normale. A fine giro, se invalido e ricezione valida e turno con attesa>=1000 µs, Entry consulta i proprietari dei servizi senza mantenere un lock fra moduli. Solo tutti inattivi lo riarmano.
- Timeout con suggerimento valido: si evita soltanto di ripetere i predicati. Nessun programma o servizio in attività viene rallentato dal percorso idle.

Il guard è conservativo: richiede zero contesti interpreter, nessun job/manual/reconfigure/trial o slot attivo del ProgramManager, registro vuoto senza richieste/rawtoken/trasferimenti, tutte le righe libere e verificate senza proprietari/errori/transizioni/VPORT/fault, misura/frequenza/capture/recorder/Samples inattivi, I/O/generator quieti, debug senza mailbox/notifiche/watch/snapshot/epoche da aggiornare. Un’inizializzazione incompleta o un errore nega il suggerimento. Una funzione quiescent usata per lo stop non è automaticamente un predicato idle: può non includere mailbox e risultati.

## Contratto dei produttori: pubblicare, poi avvisare

Un suggerimento valido esclude lavoro temporizzato futuro già pendente. Il nuovo lavoro concorrente deve pubblicare stato/payload e poi notificare la coda Runtime. Un evento mentre Runtime dorme interrompe l’attesa; se arriva durante/dopo un timeout rimane in coda e la ricezione successiva torna immediatamente. Se l’invio fallisce perché piena, esistono già eventi che invalidano il suggerimento: non cancellare l’obbligo del produttore o consumare avvisi nel predicato.

| Ingresso | Notifica da preservare |
|---|---|
| Scheduler, Start/Stop, righe manuali, factory | coda comandi e scheduler_on_event; risultato reale al confine del turno |
| Registro remoto, callback CAN | wake dopo ammissione/risposta, retry pendenti mantengono il modulo attivo |
| Capture/recorder | claimed prima della mailbox, wake dopo enqueue; nessun idle prima di cleanup e trasferimentoSamples |
| Debug | secondo wake dopo copia payload; disconnect mantiene boundary command, connect usa solo wake senza occupare i 16 posti comandi |
| IRQ | anello e avviso HAL, gestione overflow invariata |
| Fault/settings/VPORT | latch/commit prima del wake; nessuna transizione hardware nella callback |
| Configurazione | begin/update_begin/finish notificano dopo rilascio del lock |

I campi Runtime-owned possono iniziare lavoro soltanto nel relativo giro. Se si introduce un produttore concorrente o un’attività periodica nuova, aggiornare il predicato e il contratto di risveglio: **non può apparire silenziosamente lavoro con una deadline mentre il suggerimento resta valido**. Dati Comm senza lavoro Runtime, come un pacchetto in ricezione prima di Start, non sono da soli una scadenza Runtime; l’effettivo comando deve comunque avvisare.

## Risorse e compatibilità

Un flag da 1 byte nell’oggetto compilato, budget massimo 8 byte inclusi allineamenti. Nessun heap/task/coda o buffer nuovo; stack Runtime da 16384 byte invariato. La registrazione SafetyState riusa il subscriber settings delle righe, con 1 sottoscrizione aggiuntiva nel pool preallocato: nessun nuovo subscriber e limiti complessivi del Bus invariati. Considerare questo uso nel bilancio delle sottoscrizioni.

Le API di sola lettura `*_runtime_idle` appartengono a Runtime e sono volutamente conservativi. Non chiamarli sotto un lock di un altro modulo o da ISR/Comm. Non usare il loro esito per la correttezza di comandi o completamenti: sessione, proprietà e stato devono essere ricontrollati dai percorsi operativi originali.

La sonda `SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE` è disattivata per impostazione predefinita, richiede CPU/RUNTIME_PROFILE. Solo al banco WARNING/INFO della sorgente InternalBus selezionano originale a 1 ms senza scansioni contro integrazione R2. F08F–F093 attestano richieste e rivalutazioni/riusi; policy misurata sia prima dell’attesa sia a fine giro, non CPU esclusiva. Nel prodotto ordinario tutti e sei i flag diagnostici sono OFF e livelli di log non disabilitano l’ottimizzazione.

## Verifiche e limiti

Per modifiche: verificare mailbox prima del giro, coda Runtime piena, richieste durante attesa, completamenti/cancellazioni e ritorno all’idle, sessioni vecchie, trial/reconfigure/Stop/Start, misure/recorder e risposte differite. Usare suite SIM normali/sanitizzate e native pertinenti; per cambi di contesto applicare la matrice completa di CONTRIBUTING. Le prestazioni si misurano sulla scheda a parità di firmware/carico/sonde, 60 s per segmento; consolidamento funzionale dopo un beneficio reale.

Il banco senza programma, peer e carichi non qualifica applicativi attivi, rete fisica, timing elettrico o worstcase. L’assenza del CH446 non è un errore; capacità opzionali restano disabilitate secondo OPTIONAL_MATRIX. Il requisito CPU <5% resta distinto e aperto. Attese di 5/10/20 ms, clock a 160 MHz o adattivo e ulteriori guardie sono solo lavori futuri: richiedono piano e consenso pertinenti, non derivano automaticamente da questa revisione.
