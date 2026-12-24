# DEC-FLOW-REPLY-CACHE-PSRAM-20261223

## Approvazione e perimetro

Andrea approva «procedi poi push e per il momento ci fermiamo» dopo la proposta concreta di spostare in PSRAM le otto risposte ricordate da Flow, circa4,9KiB, senza ridurre capacità o funzioni. È autorizzato **questo solo recupero**, seguito da confronto fisico, push sul branch di lavoro e stop. Non estendere ad altri array/radio/stack o a tag/main/release. Raccordo COM-03/04/05, HAL-03, D48/D49, RAD-02/03 e guidaAGENTS.

## Stato e motivazione

52eb, boot433: con Wi-FiTCP, BLEready e3cattureADC da15000campioni, minimi conservativi5159B interni ordinari e120116B PSRAM. RMT/LED corretto e confermato dall'utente, costo512BIRAM. Restano alcuni dati nonDMA interni: Remembered replies[8] occupa4992B. Cache duplicati/status degli ultimi comandi, distinta dalla codaTX4096B e dai16pending. Non è memoria degli interrupt o della periferica.

Audit tx.c: send_encoded copia nel cache con il mutexTX; reply_status legge sotto lo stesso mutex; begin_target copia dal cache alla codaTX esistente; flush copia dalla coda al proprio scratch interno prima di chiamareHAL. Nessun puntatorecache va aDMA/ISR o sopravvive al lock. Logical clear azzera i contenuti, non cambia proprietà. USB/CAN/radio e tuple(channel,board,id), codifica/firma/sessioni e semantica dei duplicati rimangono identiche.

## Cambiamento

Nuovo flag sperimentale defaultOFF SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM, subordinato al già approvato allocatore persistente SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM. Con flagON, una sola riserva startup-owned da sizeof(Remembered[8]) prima di inizializzarepubblicareTX/Flow; puntatore statico con identità propria. Stessa tabella, conteggi, capacitàpacchetto e lock. OFF conserva l'arrayDRAM.

Usare hal_big_static_alloc, già presente: **ottavo e ultimo degli8slot** del profilo corrente. Non aumentare il limite. Nessuna liberazione/allocazione duranteStart/Stop/Delete,Hello,clear/reconnect/retire. Rilascio soltanto su init fallita tramite helperprivato di rollback chiamato dal contenitoreFlow; fallimento lasciaframes_ready0 e ogni accesso al cache non pronto rifiutato, nessunNULLderef. Retry startup idempotente e nessun dato/puntatore condiviso ancora attivo al rilascio. Nessun ISR/callbackSDK nuovo, SDK/header pubblici/wire/persistenza e sicurezza invariati.

File: rootCMake, middleware/flow_channel/tx.c, flow_private.h e cleanup di flow_channel.c; regressioni mirate. Il nuovo helper è privato di avvio, non un'API di comando né una modifica al protocollo. BufferTXwire,framePSRAMgiàapprovati,stack eRMT restano come52eb.

## Budget e rischi

Riserva PSRAM4992B più overhead allocatore, massimo5120B; massimo16Bstatici nuovi perpuntatore/guardie; recupero interno atteso circa4988B, da misurare. NessunaIRAM/coda/task nuovi, stack non aumentati (tetto128B per funzione coinvolta), gli8record e16pending restano. Stima indicativa: minimo interno circa10KiB, PSRAMcirca112KiB, non una promessa. Non usare laPSRAM fino alla soglia: conservare limite95% e fallire il confronto se uno dei pool lo supera.

Rischi: accessi/cachemissPSRAM sotto mutex possono allungare il turno, init parziale e consumo dell'ultimo slotpersistente. Tenere solo con recupero reale e senza violazioni funzionali/timing; non modificare soglie, frequenze, stack, buffer o protezioni. Non toccare cifratura, autenticazione, chiavi o provisioning.

Alternative esaminate: spostare topics8192B è più invasivo sul percorso dati/eventi; rinviato. CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP non è un interruttore gratuito: nelSDK5.5.4 rende indisponibile DynamicTX e modifica la strategia/preset buffer; non applicarlo alla cieca né ridurre capacità. mallocPSRAM-first e NimBLEhost esterno sono già attivi. La riserva interna32768B è strategia d'allocazione, non32768B occupati da recuperare tagliandola.

## Verifica e rollback

Congelare52eb; build nuova con unico flagaggiunto e sdkconfigidentico. Controllare sizeof/placement/stack e8/8slot prima del flash. Sulla scheda una installazione normale, poi60s dello stessoTCP+BOTHready+3×15000ADC, con letture heap dopo isolamento e minimi conservativi. Stessa prova timer1ms60s/compute; confrontare media/picchi e nessun anticipo o ritardo oltre il criterio esistente. OTA in uscita dal nuovo profilo usando immagine/versione ammessa dai controlli esistenti: testa cache inPSRAM durante flash, completamento/duplicati e LEDgiàconfermati; non aggirare antirollback o controlloimmagine.

Dopo beneficio: testFlow duplicati/8slot/wrap/channel/board/status,16pending,clear/reconnect/retire, errori init/rollback/riprova; firmware_update, radio_flow, codec e flow_threads come pertinente, defaultOFF. ASan della sessione è bloccato anche su mainvuoto, non rivendicareesiti positivi non eseguiti. Conservare fallimenti. Se non migliora o rompe contratti, ripristinare52eb conOTA normale e conservare dati. Alla fine:radioOFF,VMferma,16righe isolate, push branch e stop come richiesto; niente ulteriori ottimizzazioni autonome.

## Pausa richiesta prima delle prove fisiche

Andrea interrompe: «pusha intanto che ci fermiamo e riprendiamo devo uscire». Codice sperimentale compilato come682e1013, SDK invariato, delta statico−4992B/IRAM0; nativeFlow39/39PASS inclusi i nuovi casi di capacità8 e init parziale/rollback. **Nessun flash o prova fisica del recupero eseguiti. Non adottato.** L’immagine installata resta52eb e i5KiB minimi misurati si riferiscono a quella. Prima del caricamento riprendere review/audit/budget/stack, poi il confronto fisico già approvato. Nessuna autorizzazione a continuare durante la pausa.

## Esito fisico del 24 dicembre 2026

Ripresa esplicita di Andrea; perimetro invariato. [Rapporto e prove](../../tools/FLOW_REPLY_CACHE_RAM_2026-12-24.md): immagine 682e, collocazione cache PSRAM e 8/8 owner verificati, capacità heap ordinario +4992 B; TCP/BLE READY/ADC grande e timer 60 s positivi, OTA in uscita positiva. Interna minima conservativa 9403 B, PSRAM 115144 B. Sei gruppi deterministici ON/OFF e flow_threads dedicato ON passati, limiti threaded/sanitizer conservati nel rapporto. Flag resta default OFF; mantenuto nel profilo di banco verificato, nessuna promozione generale/v1. Board finale437/crash0/Idle/16isolate/radioOFF; owner95 chiuso13. La sezione di pausa sopra è cronologia, non stato corrente.
