# Ripetere il collaudo OTA sulla scheda

Leggere prima [CONTRIBUTING](../CONTRIBUTING.md), [architettura corrente](../docs/architecture/README.md) e le decisioni approvate collegate da quelle pagine. Questa guida descrive il banco USB; non autorizza cambiamenti a firmware, risorse o contratti. Se occorre cambiare architettura, priorità, stack, buffer, ownership o tempi, documentare un piano concreto e fermarsi fino alla conferma dell’utente. Non estendere i limiti per far passare il test.

## Identificare codice e scheda

Partire dal commit e dal ramo indicati nella nota di ripresa più recente. Conservare log, hash dell’immagine, versione SDK e configurazione completa, comprese le opzioni disabilitate. Il profilo completo è `board`; `bench` e `usb_echo` sono diagnostici distinti. Non scambiare l’hash della CI con quello di una compilazione locale: descrizione applicazione, tag e ambiente possono produrre byte differenti.

La qualificazione del17 dicembre2026 usa ESP-IDF5.5.4, ESP32-S3 a240MHz, rollback SDK abilitato e scheda alimentata soltanto dalla USB nativa, senza matrice e senza carichi esterni. Sulle altre revisioni verificare lo schematico e l’identità effettiva. L’assenza di U77/0x21 è una variante normale; non disabilitare altri dispositivi I²C. Flow deve annunciare le capacità coerenti.

Prima di scrivere salvare privatamente flash, partizioni, journal OTA, NVS/calibrazioni e archivi. Verificare MAC/UID, slot selezionato e stato SDK VALID. Non assumere slot0 a ogni ripresa. Per un recupero diretto scrivere solo lo slot noto e coerente con il journal. Non cancellare globalmente né modificare eFuse o impostazioni di sicurezza per sbloccare un test. I backup completi, le catture RAM/USB e i dati NVS non vanno caricati su GitHub.

## Gate software prima del banco

Eseguire le suite complete SIM normali e ASan/UBSan, tutte le prove concorrenti nei due profili, quattro build SDK e controlli IRAM/immagini. Per le prove host concorrenti usare la scala di tempo già documentata nei fixture, senza modificare i limiti MCU. Verificare il binario intero con `tools/check_firmware_artifact.py` nei due profili host e controllare la CI del commit esatto. Un trasferimento simulato non prova un nuovo avvio ESP32.

Conservare i test sul writer reale: hash di ricezione e lettura indipendenti, corruzione della flash, mapping rifiutato/nullo/corto, offset invalidi, budget4096B con scratch256B, vista fresca a ogni giro e nuovo upload dopo annullamento. Non conservare il puntatore mappato nel writer, nel master o oltre il singolo giro.

## Separare le prove fisiche

1. Installare il profilo completo soltanto dopo i gate; leggere lo stato e l’archivio iniziali. Verificare600s con una sola sessione Flow e nessuna riconnessione automatica, poi60s senza traffico Flow e un nuovo Hello esplicito. Programma fermo, righe isolate, assenza di nuovi riavvii/archivi. CPU e memoria misurate non equivalgono a rispetto di tutti i requisiti comuni.
2. Misurare risorse e stack in una sessione diagnostica separata. Dopo blocchi ACK del tentativo corrente collegare il debugger; non riusare file di avanzamento vecchi. Le letture diagnostiche richiedono lo stato halted; riprendere entrambi i core e rimuovere i breakpoint. Documentare ogni pausa. Un avvio SDK normale deve ripristinare lo stato dopo il debugger prima delle prove di tempo.
3. Senza debugger trasferire una seconda immagine completa, sana, con versione riconoscibile. Usare `tools/flow_cli.py`/`Client.firmware` con i timeout originali. Misurare separatamente Begin, trasferimento ed End. Conservare2812 ACK quando l’immagine1439744B richiede quel numero di blocchi; per altre dimensioni calcolarlo dal file effettivo.
4. Mantenere aperto lo stesso handle USB durante il riavvio OTA previsto. Osservare la nuova versione, la notifica positiva,60s stabili, journal SDK VALID e persistenza dopo un riavvio normale. Su questo Mac l’apertura della seriale può provocare USB_UART_CHIP_RESET; riaprire nel mezzo può cancellare la notifica positiva di boot. Non usare Hello ripetuti per nascondere una disconnessione.
5. Solo dopo un’OTA sana confermata trasferire l’immagine deliberatamente bloccata. Osservarne la versione nei messaggi di avvio, il ritorno automatico alla precedente e FW_BOOT_FAILED a Flow. Non selezionare manualmente il fallback per dichiarare riuscito il rollback.
6. Ripristinare via OTA il binario completo di produzione già verificato, confermarne hash/versione/journal e verificare almeno60s finali senza debugger. Conservare identità, programma fermo, righe isolate e stato finale. Nessuna fixture negativa deve restare selezionata o entrare in main.

## Preparare versioni di prova senza contaminare la repo

Usare una copia isolata dal commit verificato, senza remote, con tag locali di banco. Conservare un manifest con commit di origine, modifica esatta, versione, dimensione e hash di ogni immagine. Non creare tag di produzione per forzare un risultato. Configurazioni SDK e protezioni devono corrispondere al completo; confrontare tutte le opzioni.

Per la fixture negativa, nella sola copia privata sostituire `firmware_start` con il caso deliberatamente bloccato, dopo aver mantenuto le uscite sicure secondo lo schematico. Non cambiare `app_main`: il guard di avvio deve essere armato prima di chiamare la funzione bloccata. Verificare il ciclo nel disassemblato e la versione nella descrizione SDK; controllare checksum e hash prima dell’upload. Il test negativo non deve passare per una mancata ricezione, un’immagine corrotta o una selezione manuale del fallback.

La versione locale0.0.0 può dipendere dall’assenza di tag riconosciuti; registrarla esplicitamente anziché confonderla con le versioni private0.4.x usate nel banco. Un’immagine di prova sana deve contenere il firmware completo, non un’applicazione minima che aggira il carico normale.

## Memoria e diagnostica

Il piano approvato conserva worker4096B, priorità3/core0 e budget interno aggiuntivo complessivo5120B. Contare task/TCB, overhead dell’allocatore, statici, handle/lista e metadati MMU; verificare anche la disponibilità delle pagine. Mappare1536KiB virtuali non alloca un buffer di1536KiB in RAM. Nel banco del17 dicembre sono osservati4720B aggiuntivi conservativi e1424B di stack libero: questi valori valgono per il percorso provato, non per ogni modifica futura. Le finalizzazioni sane dell’immagine completa1439744B hanno richiesto26.78–27.55s sul limite30s (margine minimo osservato2.45s): registrare questo margine e ripetere il collaudo con il nuovo binario quando cresce o cambiano i carichi. Non dedurre da questo risultato un limite temporale provato per ogni immagine fino alla dimensione massima dello slot.

Ricavare simboli, indirizzi, tipi e dimensioni dal nuovo ELF: non copiare PC o indirizzi da un rapporto precedente. Non eseguire funzioni del firmware dal debugger per misurare lo stato. Conservare le catture grezze privatamente e pubblicare soltanto risultati, hash e limiti della prova. Un file di RAM tutto zero non dimostra l’assenza di eventi; controllare che la lettura diagnostica sia valida.

## Gestire un fallimento e aggiornare i ticket

Al primo timeout fermare il test e controllare lo stato prima di un altro trasferimento. Separare errori del firmware, della connessione e dell’osservatore; conservare ciascun tentativo. Se Flow, caricatore e JTAG non rispondono, può servire un distacco della sola alimentazione USB concordato con l’operatore. Non riscrivere il firmware senza sapere quale slot è attivo.

Conservare i256 criteri originali e i relativi hash. Aggiungere prove fisiche solo alle righe effettivamente dimostrate, attraverso `physical_acceptance_review`; non riscrivere le valutazioni software storiche. Aggiornare piano fisico, manifest, rapporto, architettura corrente se pertinente e nota di ripresa. Generare lo stato con `tools/render_ticket_status.py`, poi verificarlo con `--check`. Una prova USB non chiude CAN fisico, RF, misure elettriche, CPU o tutti i criteri di un ticket.
