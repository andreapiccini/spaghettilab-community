# DEC-OTA-FINALIZE-20261216 — proposta da approvare

**Stato: approvata il16 dicembre2026; implementazione in corso, prove non ancora concluse.** L’utente risponde «si procedi» alla richiesta esplicita di approvazione di questo piano. Il consenso riguarda questo perimetro e i gate, non ulteriori cambi architetturali. [Esito e limiti delle prove](../../tools/SYSTEM_FAIRNESS_2026-12-16.md).

## Obiettivo e perimetro

Tenere Comm disponibile mentre termina un aggiornamento interamente ricevuto e verificato. Il fault osservato riguarda Comm durante FirmwareEnd; il punto esatto resta incerto. Spostare la finalizzazione può risolvere la perdita del battito, ma il risultato deve essere dimostrato sulla scheda e non esclude un problema interno SDK.

Introdurre un solo worker privato HAL di storage, creato alla prima richiesta e poi riutilizzato: core0, priorità3, stack4096B. Budget aggiuntivo previsto entro5KiB di RAM interna per stack, TCB e descrittore; controllare il consumo effettivo e il margine di stack. Snapshot attuale: blocco contiguo ordinario7440B, non una riserva garantita. Se il budget non basta, fermarsi per un nuovo piano senza ridurre altre risorse.

Un solo lavoro in corso, descrittore fino a96B, senza copia dell’immagine né nuova coda applicativa. Il middleware mantiene l’encoding FWC1 e consegna al HAL una copia immutabile del record48B, chiave e slot; il worker salva il record con le API NVS esistenti e poi invoca esp_ota_set_boot_partition. Nessun callback dal HAL verso middleware. API asincrona con token, avvio e lettura esito: Comm continua a gestire protocollo, heartbeat e stato senza attendere la chiamata SDK. Serializzare anche le vecchie chiamate sincrone rispetto al lavoro in corso.

Conservare la verifica completa SDK e il suo journal; nessuna selezione manuale, bypass, patch SDK o modifica a eFuse. Applicare la stessa semantica sia all’aggiornamento locale USB sia al ricevitore CAN, con regressioni separate; il CAN fisico richiede altre schede.

## Contratto di finalizzazione e cancellazione da approvare

La selezione SDK non è cancellabile dopo l’avvio. Il nuovo confine irrevocabile è l’ammissione del lavoro dopo verifica integrale dell’immagine e disponibilità del fallback: prima si può annullare, dopo il lavoro deve terminare mantenendo la proprietà di record e slot. È una modifica esplicita al confine di cancellazione, non soltanto un dettaglio interno.

Disconnessione o nuovo Hello non liberano un lavoro ammesso né autorizzano una seconda selezione; una vecchia sessione non riceve risposte nella nuova. Segnalare successo soltanto dopo esito positivo SDK, poi applicare la sequenza di risposta e riavvio esistente. Una sessione persa recupera l’esito interrogando la versione al riavvio, senza annullamenti fittizi.

Deadline totale30s da FirmwareEnd, inclusa verifica finale e lavoro: non estendere watchdog o timeout esistenti. Se scade prima dell’ammissione, annullare senza selezione; se scade durante il lavoro irrevocabile, conservare il blocco contro riuso e procedere a isolamento e riavvio controllato secondo il percorso di sicurezza. L’esito host può essere indeterminato e va verificato dopo l’avvio. Non rispondere che lo slot non è selezionato mentre il worker potrebbe ancora selezionarlo. Errori di creazione o memoria precedono qualsiasi effetto del lavoro; errore NVS impedisce la selezione.

## Invarianti

Cinque contesti applicativi invariati. System e LED3, Safety5, I2C4, Runtime/core1, stack e code esistenti,16 lavori RMT, campionamento1ms, freschezza3ms, watchdog1s e soglie heartbeat invariati. USB30ms, CPU240MHz, formato FWC1, messaggi Flow e trasferimento CAN invariati. Nessun retry automatico aggiunto. CPU sotto5% e CAN senza peer restano problemi distinti.

## Gate e arresto

Test reali del backend su proprietà del descrittore, capacità singola, fallimenti creazione/NVS/SDK, token obsoleti, conclusione unica e disconnessioni durante lavoro. Test di protocollo con finalizzazione ritardata oltre2s e heartbeat realmente prodotti da Comm. Suite complete SIM e concorrenti, normali e ASan/UBSan, quattro build SDK, configurazioni e IRAM, budget RAM e margine stack effettivo. Aggiornare ticket, guida e decisioni senza riscrivere le fonti storiche.

Poi CI e dieci minuti sulla scheda senza debugger. OTA sana intera con versione distinguibile, conferma e persistenza al riavvio; solo dopo immagine bloccata, rollback automatico e FW_BOOT_FAILED. Ripristinare il firmware completo previsto, verificare60s di stato isolato/programma fermo e registri. Nessun ticket chiuso per sola CI; nessuna promozione prima di tutti i gate applicabili.

Preservare immagine precedente, backup privato e NVS. Per recupero controllare prima il journal e lo slot attivo; usare ROM/JTAG solo con selezione coerente, senza cancellazione generale. Se il worker non risolve, supera il budget o richiede altri contratti, fermarsi e presentare un altro piano. L’approvazione richiesta riguarda esattamente questo worker, le risorse e il confine irrevocabile qui descritti.
