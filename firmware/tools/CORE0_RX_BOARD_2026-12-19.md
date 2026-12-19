# RicevitoreCAN: studio fisico e consolidamento —19 dicembre2026

## Risultato misurato nella stessa immagine

B/UID30962499065124, USB sola, CPU240MHz, EMPTY/Idle,16righe isolate, nessun peer/applicativo utente. Source96444e8, immagine diagnostica0d0795fda2de80148d48da05d39368c5f7d5337cd236f819bd58db0a773a937c (1445744B). Stessa accensione98 in entrambi i minuti; sondaR3 eCPU/task attive in entrambi.

| Misura | RX originale60s | RX ottimizzato60s | Differenza |
|---|---:|---:|---:|
| Core0 occupato |56,6403%|51,6597%|−4,9807punti|
| Core1 occupato |39,2282%|38,0035%|−1,2248punti|
| Media dei due core |47,9343%|44,8316%|−3,1027punti|
| GiriRuntime/s |500,97|502,72|+0,35%|
| CPU media stimata/giroRuntime |782,98µs|755,94µs|−3,45%|

CPU percore deriva dai contatoriidleSDK con finestre complete; tempoCPU del task può includere attribuzioneIRQ. Costo periterazione è una stima media tra finestre non perfettamente coincidenti, non un worstcaseRealtime. Runtime ha svolto quasi lo stesso numero di giri, consumando menoCPU: non è stata spostata una funzione daCore0 aCore1. Nessuna causa specifica cache/IRQ/concorrenza viene dichiarata isolata.

FonteStatusaggregata quantizzata1%:48,1613→45,0968%. Non confondere tale fonte/finestre con la media esatta dai contatori percore. Nessun errorePower, reset, perdita/issue attiva; HAL_EMPTY invariato. Tabella32log ripristinata esattamente dopo il confronto. Source13 WARNING/INFO è soltanto selettorebench nel flagRX_COMPARE; nessun altroINFO di13 osservato in entrambi i dataset. I serviziCAN/Topology rimangono tutti operativi. Nuovi24B diagnostici, ReceiverState9728B invariato; duehelper928B noninline ewrapper48B, non duebuffer annidati.

[Controllo e misure](evidence/2026-12-19-core0-rx-compare/comparison.json) · [Tabella ripristinata e conferme di modalità](evidence/2026-12-19-core0-rx-compare/same-image-control.json) · [Piano antecedente](../docs/architecture/AUTO_CORE0_RX_COMPARE_2026-12-19.md).

## Tentativo precedente conservato

af95ad2/21f75bce fra due immagini diverse:55,8984→50,3224%Core0,38,1264→41,5971%Core1. Fallì il filtro storicoCore1+1 e fu ripristinata R3, con confermaavvio osservata. Non viene promosso retroattivamente; lo studio nuovo sopra ha criterio dichiarato e prove separate. L’aumentoCore1 precedente non si ripete nello stesso binario: causa specifica ancora aperta, non prova di un trasferimento automatico di lavoro. [Fallimento e ripristino](evidence/2026-12-19-core0-rx-node-mask/bench-state.json).

## Perimetro funzionale

La maschera privata32bit rispecchia node!=0, compreso l’intervallo nonbound durante invalidazione/callback; occupa padding esistente. Aggiornamento nello stesso lock/assegnazione del nodo, mai nel commitbound rientrante. Solo quando nessun nodo è configurato evita scansioni e copie inutili, conservando timestamp della manutenzione. Revocheepoch/mapping precedono il ritorno; drop/mappingchanged o qualsiasi nodo configurato mantengono il percorso completo. Nessun periodo1ms/lease3s, capacità, servizio, hardware o protezione ridotto. Il beneficio con nodi attivi non è dimostrato e non va estrapolato a rete normale/pieno carico.

## Consolidamento defaultOFF superato

[Piano prima della selezione](../docs/architecture/AUTO_CORE0_RX_DEFAULT_OFF_2026-12-19.md). Percorsoottimizzato481261f trattenuto dopo questo screening e le regressioni mirate; non è una release integralmente qualificata. Riferimento e candidato entrambi conCPU/CAN/RX_COMPARE OFF:60s ciascuno, CPUaggregata esistente, stessaB/config/carico. Non offre valori percoreOFF. RegressioniCAN/clock normali eASanUBSan piùcan_threads sanitizzato passate sul percorsoottimizzato; nuovo caso unbind/callback/ribind altro nodo/lease prova il mantenimento della generazione vincente. Sono controlli di correttezza, non simulazioniCPU.

Nessuna nuovaCI, soak/worstcase, retefisica o qualifica di tutte le funzioni. RequisitoCPU<5% aperto; nessun criterio originale/ticket chiuso. ConfermeOTA osservate, riletturaSDK/journal rinviati: nessun nuovo slot/seq o letturaesatta dichiarati. Main/release invariati.

| CPU aggregata esistente, diagnosticaOFF | Riferimento | Ottimizzato |
|---|---:|---:|
| Media31campioni |49,2581%|45,9677%|
| Minimo/massimo |49/50%|45/47%|
| Mediana/p95 |49/50%|46/46%|

Guadagno **3,2903punti**, superiore al criterio1,5punti per screening senza ripetizioneborderline. Finestre60,044/60,037s; boot100→100 e102→102 rispettivamente, nessun riavvio/archivio nuovo/errore,16righe isolate. Tutte le flags CPU/CAN/RX_COMPARE OFF e simboli diagnostici assenti. ConfigSDK byteidentica; statica0B di crescita, ReceiverState9728B/CanSource16B e framecan_receive_round928B invariati; flash+128B.75casiCAN/clock normali e75sanitizzati, can_threads sanitizzato superati sul ricevitoreottimizzato realmente compilato, inclusa regressione della generazione vincente.

Installata e lasciata sullaB **3c601cb1612a48b77edf18e953649b01d5bd3a5c08d1f51f1cb4548a0c9f175d**,1440448B, source481261f; confermaavvioOTA osservata, nessun SDKreadback nuovo. RiferimentoOFF salvato **df57fe633018c88871687797fa8a1f4d4d37360576c09466e6666a8d57de599a**,1440320B/source51590a1. OTA109,41s riferimento e116,95s candidato. Nessuna tabella livelli cambiata da questi controllerOFF; quella originale era stata ripristinata nel confrontoON. CandidatoOFF letto esplicitamente prima/dopo:32byte tuttiINFO2. Sul riferimentoOFF è verificato solo livelloCAN12 nel controllerinstallazione, senza rilettura completa32byte in quel segmento; non attestare una rilettura32byte di entrambe le versioni.

[ConfrontoOFF](evidence/2026-12-19-core0-rx-default-off/comparison.json) · [Audit memoria/stack/flag](evidence/2026-12-19-core0-rx-default-off/audit-candidate.json) · [Regressioni sul candidato](evidence/2026-12-19-core0-rx-default-off/checks.json) · [Stato finale](evidence/2026-12-19-core0-rx-default-off/bench-state.json). L’aumentoCore1 precedente fra binari differenti rimane un dato storico, non una causa isolata. I valori percore51,66/38,00% appartengono alla provaON stessaimmagine: non vengono attribuiti all’immagineOFF.
