# Core 0: pending — 19 dicembre 2026

Screening fisico60s mantenuto: Core0 **58.8423→56.9042%**, guadagno1.9381punti; Core1 37.2966→37.6691%. Fonte runtimed02116b. [Piano e autorizzazione](../docs/architecture/PROPOSED_CORE0_PENDING_LOCK_2026-12-19.md).

StessaB/UID30962499065124, solaUSB, senza matrice, programmaEMPTY/Idle e16righe isolate. CPU240MHz eSDKconfig invariato, CPUobserverON/CANOFF. Riferimento precedente60s riusato a parità di banco, nessun nuovo backup/readback completo o minuto di controllo duplicato.

Durata60.039s,31Status,28finestre percore/59.090s. Boot_count70→70, HAL_EMPTY invariato, nessuna issue diagnostica o errorePower attivo, righe isolate senza errori. TaskCANapp31.8473% di un core. CPUaggregataStatus47.5484%: non è il soloCore0. Attribuzione a task può includereISR; causa delle variazioniCore1 non isolata. [Confronto](evidence/2026-12-19-core0-pending/comparison.json), [manifest](evidence/2026-12-19-core0-pending/profile-manifest.json).

Immagine diagnosticaON **0aa08206dd85c4244760b82a75cd7f502d35fdba2a14e27870c3f2b9e2a5769e**, 1443344B. Caricamento113.358s con protezioni/timeoutOTA esistenti, stessa connessione durante misura e conferma di avvio osservata. ReadbackSDK/journal rinviati al checkpoint: non dichiarare nuovo slot/seq o immagine esatta riletta fisicamente. Diagnostica temporaneaON nella sessione eOFF alla fine. Nessun test senzaFlow aggiunto; dump privati mai pubblicati. [Stato](evidence/2026-12-19-core0-pending/bench-state.json).

Test mirati normali/sanitizzati e concorrente completati dopo beneficio, circa19.06s inclusa compilazione. Sono controlli di correttezza, non simulazioni del risparmioCPU. [Comandi/esiti](evidence/2026-12-19-core0-pending/checks.json). Rete/clock fisico, soak/worst case, recuperoUSB e consolidamento/CI dei nuovi commit restano aperti. Nessun criterio originale chiuso; requisitoCPU<5% e obiettivo operativoCore0 sotto50% non raggiunti.

## Perimetro e compromessi specifici

Il loop8richieste usa una acquisizione, rilasciata prima di ogni callback e riacquisita dopo. Stato e tempo sono rivalutati perindice; nessuna fotografia di callback da invocare successivamente. Il bloccoTX resta separato. Statica0B e framecan_bridge_round96B invariato. Il singolo accesso può coprire8controlli; in caso8timeout ci sono9coppie anziché8, compromessi già dichiarati nel piano. La prova concorrente è passata, ma la latenza fisica con carico pieno resta da qualificare.

Nuovo caso pubblico di regressione: riempie8slot, il primo timeout cancella un altro slot e crea2nuove richieste che riusano anche lo slot successivo. Si verificano7timeout originali, le nuove richieste restano cancellabili e la risposta tardiva non genera callback. Questo controlla rilascio del mutex e rivalidazione, evitando un batch obsoleto. Normali/sanitizzati e can_threads sanitizzato passati.
