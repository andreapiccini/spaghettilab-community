# FW-PROF — profili di risorse e radio per progetto

Richiesta Andrea23dicembre2026, futura implementazione firmware+Flow. Requisito registrato, **architettura/protocollo non ancora scelti o approvati**, nessun codice o nuovo test hardware. Ticket aggiuntivi ai106originali, senza rinumerarli o chiuderli. Milestone da concordare; non condizione aggiunta retroattivamente al checkpoint v1.

Fonte e ticket Flow: [F77/FLOW-PROF-01..03](../architecture/flow/PROJECT_RESOURCE_PROFILES_2026-12-23.md), copia del vault Flow con provenienza/hash. Raccordo con [riconnessione](FLOW_RECONNECTION.md), [consolidamento CPU/RAM](RAM_CPU_CONSOLIDATION_2026-12-22.md), RAD-01..04, COM-02..05 e HAL-01/03. Il profilo di risorse è distinto dal profilo periferica USB/HID/Bluetooth e dal ruolo del controllore.

## Obiettivo

Quattro scelte iniziali: senza radio, solo Wi-Fi, solo Bluetooth, Wi-Fi+Bluetooth. Evitare le riserve non necessarie alle radio escluse e rendere la memoria riutilizzabile per programma utente, driver e buffer/periferiche come display. Le radio escluse restano funzioni supportate dal prodotto, riattivabili con un cambio profilo valido; non risparmiare riducendo silenziosamente le prestazioni delle funzioni abilitate.

## Supporto già presente e limiti (ricognizione statica c430967)

- `definitions/flow.proto` / `middleware/flow_channel/radio_flow.c`: RadioControl startWi-Fi/startBLE/STOP/STATUS, abilitazione esplicita e controller unico. Radio OFF all'avvio.
- `platform/esp32s3/hal_radio_esp32s3.c`, `radio_ble.c` e servizi radio: creazione differita, stop/deinit e alcuni worker/stati mantenuti. **OFF non significa tutte le allocazioni restituite.**
- Profili di compilazione sperimentali e allocator interno/PSRAM esistono, ma non sono un contratto di risorse per progetto. Nessun GET/SET versionato di profilo applicato individuato, né assegnazione automatica alla VM della memoria risparmiata.
- `health_supervisor/resources.c` pubblica il massimo fra due occupazioni: non è un budget utente o una misura del blocco contiguo/DMA. I test radio recenti non qualificano i nuovi profili futuri.

## FW-PROF-01 — descrizione e fotografia del profilo

**Contratto:** rendere interrogabili profili supportati, ID/versione, requisiti e profilo effettivamente applicato per UID/generazione; distinguere desired/pending/applied/failed e dati unknown/unsupported. Dettagli interrogati dopo Hello leggero. Associare profilo al piano/configurazione e al manifesto del programma dove richiesto da FLOW-REC, senza equiparare pacchetto caricato e programma attivo.

**Limiti/compatibilità:** estensione additiva da specificare in definitions prima del codice, senza inventare qui ID wire. Client/firmware legacy continuano a funzionare con comportamento precedente e assenza di supporto esplicita. Paginazione entro i limiti600B/CAN attuali; niente scansione heap o contabilità costosa per evento VM. Epoch/versioni coerenti tra pagine e cluster.

**Accettazione:**4profili riconosciuti, isolamento UID, profilo sconosciuto rifiutato, stato/pagine obsolete non presentate come applicate; interrogazione senza effetti sul programma/radio. Handshake e client legacy invariati.

## FW-PROF-02 — budget e riutilizzo effettivo della memoria

**Contratto:** allocare/riservare secondo i servizi abilitati, con budget distinti di RAM interna, memoria DMA e PSRAM, requisiti di contiguità e picchi. Documentare ciò che resta riservato fino al reboot e quanto diventa davvero assegnabile a VM, driver e buffer display. Liberare heap non aumenta implicitamente slot/limiti VM: ogni variazione delle capacità deve avere contratto e piano propri. Nessun doppio conteggio dei pool.

**Limiti/compatibilità:** non spostare DMA/ISR in PSRAM senza supporto e qualifica; non trasferire un buffer ancora posseduto da un worker/periferica. Capacità delle funzioni abilitate, watchdog, safety, timer e sicurezza restano rispettati. Nessun taglio implicito di stack/rate/catture. Evitare polling diagnostico continuo per questa funzione; stime dichiarate, ammissione rivalidata prima dell'uso.

**Accettazione:** per ciascun profilo misurare cold/warm, avvio/stop/riavvio servizi, frammentazione, blocco massimo e minimo transitorio sotto carico rappresentativo. Dimostrare con allocazione/uso reale che il budget liberato è riutilizzabile, non solo radio spenta nella UI. Prova display/driver o equivalente riproducibile, programma complesso/verificatore, ADC/digitale, radio singole/insieme e USB viva; nessuna regressione funzionale o memoria trattenuta non contabilizzata. Nessun KiB promesso finché non verificato.

## FW-PROF-03 — applicazione e transizione sicura

**Contratto:** applicazione esplicita autorizzata attraverso il percorso di controllo esistente; verifica programma, periferiche/acquisizioni e risorse in uso. Esito correlato e generazione applicata soltanto dopo completamento. Scelta al nuovo progetto o riconnessione non esegue SET, Stop/Start, reboot, deploy o flash. Se serve riavvio/Stop, comunicarlo e attendere il consenso previsto. Cambio che elimina il trasporto attivo solo con piano di gestione/recupero confermato e coerente con i futuri profili periferica F76.

**Limiti/compatibilità:** no liberazione anticipata durante job/callback; transazione atomica o rollback recuperabile da definire, compresi perdita alimentazione e vecchie risposte. Memoria/risorse insufficienti: errore motivato, non profilo parziale attestato come valido. Nessun effetto distruttivo su associazioni/credenziali, nessuna eFuse o cambio protezioni per il solo profilo. Controllo cluster e permessi non derivano dal profilo.

**Accettazione:** tutte le transizioni fra4profili con VM ferma e attiva, periferica/display in uso, acquisizione in corso e canale di gestione in uso. Risorse insufficienti, collegamento perso, reboot durante cambio e retry/duplicati non corrompono stato né lasciano job riferiti a memoria riciclata. Recovery e persistenza coerenti con la politica scelta; nessun avvio automatico per sola riconnessione.

## FW-PROF-04 — qualifica e integrazione Flow/cluster

**Contratto:** matrice condivisa con FLOW-PROF-01..03 e FLOW-REC, artefatti/versioni e budget misurati; distinzione capacità hardware/supportata, profilo abilitato e disponibilità corrente. Profili per scheda del cluster, senza dedurli dal gateway. Finestra gestione e classi USB/BLE, se implementate, sono requisiti distinti da riconciliare.

**Accettazione:** nuovo progetto e salvataggio/riapertura, scelta offline, target incompatibile, scheda legacy, membri con profili diversi, schede aggiunte/rimosse, letture parziali e riconnessione invariata/cambiata. Nessun binding obsoleto o deploy/Start implicito. Campagne fisiche RAM/CPU/timer e trasferimenti/catture per profilo, picchi e margini pubblicati con contesto; nuove prove non ereditano automaticamente attestazioni di altri profili. Suite e stress dopo screening utile.

## Decisioni architetturali da concordare prima del codice

1. Un firmware con allocazioni/runtime policy, applicazione al reboot, varianti precompilate o combinazione; confrontare risparmio reale, memoria statica non liberabile, frammentazione e costo/recupero del cambio. Nessun riflash automatico.
2. Inventario delle riserve elastiche e minime, budget VM/driver/display, riserva di sistema/picchi e proprietari/lifecycle per modulo. Non consumare arbitrariamente riserve delle funzioni abilitate.
3. Schema/ID/versioni/negoziazione, manifest/configurazione, persistenza/default/legacy, atomicità e rollback.
4. Transizione con VM o I/O attivi e con canale radio/USB di gestione coinvolto; percorso manuale o alternativo di recupero compatibile con hardware reale, F76 e requisiti esistenti.
5. Policy di cluster e chi decide l'applicazione; nessuna concessione implicita di controllo.

**Prima dell'implementazione un agente deve segnalare l'impatto e fermarsi fino alla conferma di un piano concreto**, secondo AGENTS.md. L'attuale richiesta autorizza registrare l'esigenza, non sceglie una di queste architetture.

## Dati di banco23dicembre2026 da usare nel budget

52eb con LED corretti: WiFiTCP+BLEready e3cattureADCda15000campioni/60s, minimo ordinario conservativo5159B ePSRAM120116B. RTC7788B separati, non una riservaDMA. Margine interno stretto: non dedurre ammissibilità di ulteriori periferiche dal soloHeapUsed. [Misure e condizioni](../../tools/LED_OTA_RAM_2026-12-23.md). La futura validazione dei profili deve considerare questi picchi; nessun profilo implementato qui. CacheFlow682e promette altri4992B interni al costoPSRAM ma non è stata caricata né provata, pausa utente: non usarne la stima come budget garantito.

## Misura aggiornata 24 dicembre 2026

[Cache Flow e radio/ADC](../../tools/FLOW_REPLY_CACHE_RAM_2026-12-24.md): recupero interno4992B a capacità invariata, 8/8 owner persistenti. TCP autenticato/BLE READY/3×15000ADC60s PASS, minimi conservativi9403B ordinari/115144BPSRAM. Margini dipendenti dal profilo e dalla storia degli heap: non sono un budget universale per programmi/periferiche. Il requisito di profili progetto resta futuro e richiede contratti/approvazione; nessun profilo o riduzione di buffer implementati qui.

## Digitale con radio — 24 dicembre 2026

[Variante4b09](../../tools/DIGITAL_PSRAM_2026-12-24.md): ringDMA32256B riusa coda disgiunta dell’arena512KiB, FIFO/capacità globali/frequenze invariati. Smallwindow con due radio e1MHzPASS60s, minimo ordinario11443B/PSRAM111652B. Per richieste oltre245984campioni il percorso interno mantieneD53, ma richiede risorse: non promettere massimafinestra+due radio. Profili/negoziazione budgetFlow ancora futuri, nessuna riduzione nascosta adottata.
