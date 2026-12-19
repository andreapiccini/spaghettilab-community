# Core1: tabelle remote vuote, tentativo scartato

PianoAUTO_CORE1_REMOTE_EMPTY, source d6c0bc4/ON193d666e,1447600B. Stessi osservatoriCPU/RX_COMPARE/COMM/RUNTIME ON, CAN_PROFILE OFF; B/USB/nopeer/EMPTY/240MHz/identicaSDKconfig. UnaOTA84,13s confermata e60,038s nominali,29finestreCPU complete61,119s. Nessuna issueCPU/fasi, errorePower, reset, perdita log, nuovo archivio o errore sulle16righe isolate durante la misura.

| Misura | Riferimento sondaONf504 | Tabelle vuoteON193 |
|---|---:|---:|
| Core0 occupato |47,1490%|46,7828%|
| Core1 occupato |39,1360%|40,2455%|
| Runtime giri/s, contatore indipendente |500,909|713,008|
| Registro prima+ dopo, µs elapsed/giro campionato |248,32|126,27|
| Attesa effettiva coda, µs/giro campionato |1210,79|823,80|

**Il costo osservato del giro diminuisce, ma il lavoro eseguito al secondo cresce e il consumo totale non migliora.** Core1+1,1095punti, media+0,3716: criterio fallito, scartato. Non descrivere il registro come più costoso: la sua durata è scesa. Non rallentare Runtime per mascherare i dati. I tempi di fase comprendono preemption/IRQ e non sono CPU esclusiva; le finestre dei contatori sono distinte.

RAMstatica+8B sulMCU, frame e descrittori56/72/56B invariati; nessuna funzione o frequenza ridotta. Nuovo caso di riattivazione delle due tabelle preparato nelwork, non applicato/eseguito perché il tentativoCPU è fallito. Sorgente remote.c ripristinato esattamente a8f6e8fe nel commit5ab817d; le maschere non restano nel codice mantenuto.

## Ripristino: non confermato, recupero USB richiesto

OTA di ritorno alla sondaONf504 inviata, ma il successivoHello va in timeout. **Non attestare l’avvio o la conferma di questa immagine**, né dedurre quale slot/immagine sia attivo. Un unico nuovo controllo di sola lettura su USB, senzaDTR/RTS/reset/flash/impostazioni, va anch’esso in timeout. Caricamenti fermati e richiesto all’utente di scollegareUSB5s/ricollegare, altra scheda separata. Dopo risposta serve un nuovo controllo di sola lettura, poi ripristino esplicito di un’immagine nota con conferma prima di altri esperimenti. Il normale riferimentoOFF2716 resta disponibile; nessun nuovoSDKreadback/slotseq.

[Misura](evidence/2026-12-19-core1-remote-empty-rejected/comparison.json) · [Esito del ripristino](evidence/2026-12-19-core1-remote-empty-rejected/bench-state.json) · [Controllo sola lettura](evidence/2026-12-19-core1-remote-empty-rejected/recovery-read-only-1.json). Questa anomalia è avvenuta al ripristino, dopo la misura; non cancellare né reinterpretare il fallimentoCPU.

Prossima area candidata: letture ripetute del numero di sessioneFlow, oggi protette dal mutexTX anche quando non cambia. Qualsiasi nuova variante deve preservare le transizioni di sessione e l’invalidazione del traffico precedente; piano prima del codice, nessuna nuova variante caricata finché il banco non è recuperato. Nessun criterio originale oCPU<5%/rete/applicativo/worstcase chiuso.

## Aggiornamento successivo: recupero completato

Dopo il ricollegamento richiesto, il banco è tornato leggibile; riferimentoONf504 ripristinato esplicitamente con conferma avvio osservata, prima delle prove FlowEpoch e Registry. Entrambe poi scartate. Infine il prodotto ordinario OFF2716 è stato ripristinato con conferma avvio, Idle/16righe isolate e USB libera. I timeout precedenti restano esiti storici validi, non un blocco corrente. [Ripristino intermedio](evidence/2026-12-19-core1-remote-empty-rejected/recovery-explicit-reference-upload.json) · [Stato finale](CORE1_REGISTRY_IDLE_REJECTED_2026-12-19.md).
