# DEC-SYSTEM-FAIRNESS-20261216 — revisione approvata

**Stato: approvata il16 dicembre2026; implementata nel candidato e6c306a. Regressioni e prova600s superate; OTA fallita in finalizzazione, candidato non promosso.**

[Esito completo](../../tools/SYSTEM_FAIRNESS_2026-12-16.md). [Nuovo piano separato, non approvato](PROPOSED_OTA_FINALIZATION.md).

L’utente conferma «ok! procedi con i lcambii priorità!». Il consenso riguarda soltanto System2→3 e hal_led2→3, con le verifiche e il ripristino definiti qui. Non approva altre modifiche di risorse o tempi. Le sezioni seguenti conservano il piano presentato; nessun esito di test è dedotto dal consenso.

## Problema e prova

FW-01/1 non supera l’OTA fisica: [rapporto](../../tools/OTA_BOARD_2026-12-16.md), sette pezzi confermati e watchdog System. CPU240 e filtro USB30ms risolvono il precedente perimetro di continuità ma non garantiscono margine sotto questo carico.

La successiva diagnosi sul medesimo binario fisico783e73aa usa un breakpoint hardware all’ingresso di `task_wdt_isr`, senza patch o chiamate target dal debugger. Prima raccolta: breakpoint raggiunto, strumento host non riconosce l’arresto, nessun dump valido. Seconda raccolta:26 pezzi confermati, snapshot a tick14404. System è nella listaREADY di priorità2; battito13,439,540us, ultimo controllo salute13,439,161us, battito più recente Safety14,438,730us. Ritardo rispetto a Safety999,190us. Stack salvato: `round_system → health_supervisor_heartbeat → hal_unlock → xQueueGenericSend → vPortExitCritical`. È il rilascio del mutex, non un’attesa bloccante in una periferica. Anche `hal_led`, priorità2, èREADY. Comm e i due task CAN sonoREADY a3; I2C a4 è corrente, Safety5 è in attesa temporizzata.

Questi dati sostengono la starvation dei task a2 sotto carico: System è pronto ma non arriva al proprio feed. Non identificano il costo esclusivo di ogni funzione, né dimostrano che CAN da solo causi il problema. Il debugger perturba i tempi;26 pezzi anziché7 non è una prova funzionale. [Snapshot normalizzato](../../tools/evidence/2026-12-16-ota-watchdog/manifest.json). Stack/RAM/USB grezzi privati. Il punto di arresto viene rimosso e il firmware riavviato alla fine.

## Modifica proposta, precisa e limitata

1. `app/entry/contexts.c`: priorità di **System da2 a3**, stesso gruppo/core0, stack8192, coda/timer e lavoro del giro.
2. `platform/esp32s3/hal_led_strip_esp32s3.c`: priorità del worker privato **hal_led da2 a3**, stesso core0, stack3072, stato/risorse RMT, attese e completamenti. Anche questo worker risultaREADY alla stessa priorità penalizzata; la prova OTA deve conservare l’aggiornamento LED, non solo il feed del watchdog.

System e hal_led condividono così il livello dei task Comm/CAN/USB, usando il time slicing FreeRTOS già presente. Safety5 e I2C4 continuano a precederli; Runtime rimane sul core1. La modifica non riserva una percentuale di CPU e non prova il requisito CTX-01/2 sotto5%, che resta aperto. Non promettere un limite temporale nuovo prima delle misure.

Il feed rimane nel vero contesto System, dopo i controlli salute esistenti. Si preservano watchdog1s, registrazioni50/500/2000/2000/1000ms, campionamento1ms, freschezza3ms e soglie Safety/Alert. Nessun nuovo task, buffer, coda, messaggio, API, formato persistente, IRQ o politica di retry CAN. Nessun cambio a filtri USB30ms, timeout Flow3s, clock240MHz, contesti di recupero, modalità e isolamento.

## Impatto architetturale e compatibilità

Ticket: CTX-01, HAL-03, HLT-01/02, LED-01/02, FW-01/02; gli altri carichi condividono lo stesso core e richiedono regressioni. D83/contesti e priorità è la revisione esplicita richiesta; D13 watchdog e D59 risorse restano invariati. Fonti: `reference/11_implementazione/contesti_esecuzione.md`, `scelte_implementazione.md`, backlog E0/E1/E5/E8/E11. Conservare intatta la copia storica; registrare l’eventuale approvazione in questo documento, mappa corrente e Vault.

Nessuna migrazione di programmi, Flow, NVS, slot o credenziali. Il rischio è anticipare lavoro System/LED rispetto a Comm/CAN e aumentarne la latenza: controllare che tutti i battiti e completamenti rispettino i limiti esistenti. Le misure della sola USB non certificano la rete CAN fisica, che richiede altre schede. Non introdurre ulteriori modifiche di scheduler se questa proposta non basta.

## Alternative considerate

- Aumentare watchdog, alimentarlo altrove o ignorare battiti: riduce la copertura di sicurezza; escluso.
- Spostare System su core1: cambia affinità e contesa con Runtime, impatto maggiore.
- Inserire pause fisse nei giri CAN/Comm: impone un nuovo budget/throughput e tempi di servizio, richiede misure e piano distinto.
- Ridurre costo Safety/I2C/Runtime: resta necessario per il requisito di CPU e richiede individuare il costo concreto preservando1ms/3ms. Non è incluso in questa proposta.

## Verifiche prima della promozione

- Test mirati sulla configurazione reale dei contesti e del worker LED; conservare copertura di invarianti, creazione/errori e altri profili. La nuova aspettativa3 diventa valida soltanto dopo approvazione.
- SIM e ASan/UBSan completi, test concorrenti normali/sanitizzati, quattro build ESP-IDF5.5.4, configurazioni risolte confrontate e audit immagini/IRAM. Sorgente produttivo e immagini fisiche identificati con hash.
- Candidato separato: dieci minuti continui USB con un solo Hello, programma fermo, righe isolate, letture e scatola nera stabile; nessun debugger o riconnessione automatica. Registrare CPU/memoria senza cambiare criteri.
- Trasferimento intero sano con aggiornamento LED, riavvio nella versione distinguibile, conferma effettiva e persistenza dopo riavvio. Solo dopo, fixture bloccata nello slot inattivo, ritorno automatico alla sana e FW_BOOT_FAILED a Flow. Ricostruire tutte le fixture dal nuovo sorgente approvato. Le etichette del banco restano locali.
- Ripristinare il firmware completo previsto, verificare modalità, isolamento e continuità senza debugger. Le prove CAN remote, elettriche e consumo CPU restano separate; non chiudere ticket con criteri aperti.
- CI del candidato e rapporto, prove e ticket aggiornati prima della promozione su main.

## Ripristino e arresto

Backup privato4MiB e binario completo783e73aa già disponibili. Prima di ogni selezione controllare slot attivo e immagine di ritorno; considerare i metadati OTA, non riscrivere soltanto app0 assumendolo attivo. Usare OTA se sana e confermata, altrimenti recupero JTAG/ROM verificato con immagine nota e selezione coerente, preservando calibrazioni/NVS/archivi. Nessun eFuse e nessuna cancellazione generale per mascherare errori.

Se i test falliscono, preservare esito e vecchio firmware; fermare ogni altro intervento a priorità, code, stack, retry, bus o frequenze in attesa di un nuovo piano. L’approvazione di CPU240/USB30ms non approva questa revisione. Conferma richiesta per i due cambi di priorità sopra, non per una riscrittura dell’architettura.

## Stato del banco prima della richiesta

Dopo la diagnosi, verificata separatamente senza debugger la versione0.0.0 per60.130012s/31 campioni: modalità[1], programma fermo,16 righe libere e archiviofault stabile. Porta chiusa, nessuna immagine nuova selezionata. Il registro del guasto resta conservato; questa prova non dichiara superata l’OTA.
