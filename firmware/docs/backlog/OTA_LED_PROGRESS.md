# LED-OTA-01 — progresso aggiornamento stabile e passo successivo pulsante

Richiesta e osservazione Andrea23 dicembre 2026 durante gli upload reali: la barra blu talvolta sfarfalla anche suiLED successivi alla percentuale completata; dalla barra ferma non è chiaro se l'aggiornamento avanza. **Ordine esplicito: implementare dopo aver risolto Bluetooth e ADC**, senza interrompere il lavoro radio. Requisito raccolto, nessuna modifica al driver/firmware con questa nota. Raccordo LED-01/02, HAL-13, FW-01/02.

## Comportamento richiesto

- Tutti i passi effettivamente completati sono blu fissi.
- Soltanto ilLED del passo successivo pulsa in blu; diventa fisso quando il passo è completato e la pulsazione passa al successivo.
- ILED successivi restano spenti; nessun lampo o colore spurio durante trasferimento, erase/scrittura/verifica flash o cambio percentuale.
- La pulsazione indica attività della fase, **non** inventa avanzamento. Derivare progresso da dati confermati del percorso OTA; esplicitare nello schema di indicazione le fasi dopo il100%trasferito (verifica/conferma/riavvio), senza anticipare un esito positivo. Su errore conservare la segnalazione prevista dal sistema; non mostrare progresso falso o successo.

## Indagine e implementazione

Verificare il percorso LedManager→HAL→driverLED durante scrittura flash. Non attribuire lo sfarfallio a soli pixel non azzerati senza osservare: possibili frame incompleti, tempistiche del driver/ISR/cache o arbitraggio delle risorse vanno separati. Inviare uno stato coerente dell'intera striscia, conservando priorità delle indicazioni di errore/sicurezza e ownership esistenti. Animazione con clock/servizio non bloccante già previsto, senza nuovi task o attese nel caricatore. Frequenza/curva della pulsazione da scegliere e documentare; niente promesse di watchdog o rete basate su un LED animato.

Prima di modificare, rivedere contratto esistente e presentare un piano se servono cambi di task/core/priorità, buffer/DMA/RMT, sincronizzazione o tempi architetturali secondo AGENTS.md. L'esempio utente definisce l'effetto visivo, non approva un nuovo uso arbitrario di risorse condivise. Nessuna riduzione della banda o delle capacità per nascondere il difetto.

## Accettazione

Osservazione fisica durante un vero aggiornamento:0%,primi passi, percentuale intermedia,99/100%, verifica e riavvio; solo unLED pulsa, quelli completati rimangono fissi e gli altri spenti. Fermare per pochi secondi il trasferimento in modo controllato entro i timeout esistenti: nessun avanzamento fittizio, fase ancora rappresentata correttamente. Ripetere durante scrittura flash, errore/rifiuto immagine e ripristino normale. Nessun disturbo alle segnalazioniSafety/errore, agli altri canaliRMT, a USB/radio, ai limitiOTA, timer e marginiRAM/CPU. Conservare immagine e riscontro visivo dell'utente; la simulazione non attesta l'assenza di flicker fisico.

## Piano pronto dopo le prove radio/ADC

Il23 dicembre i casi radio/ADC della candidata5a666 passano gli screening riportati in tools/RADIO_SERVICE_POWER_PAIR_2026-12-23.md. Preparato [DEC-LED-OTA-CACHE-SAFE](../architecture/PROPOSED_LED_OTA_CACHE_SAFE_2026-12-23.md), da confermare prima di SDK/IRAM: il flagTX condiviso richiede anche audit del percorsoTXPulse; non applicarlo soltanto alLED. Nessun codiceLED modificato.

## Esito e pausa23dicembre2026

Implementata variante52eb con cache-safeTX, pulso1,2s e cap stabile. Andrea conferma il replayOTA: «Sì, comportamento corretto e senza lampi». Costo reale512BIRAM, non6KiB. Tre cattureADC15000campioni con WiFiTCP+BLEready/60s e timer60s passano; i limiti sono nel [rapportoLED/RAM](../../tools/LED_OTA_RAM_2026-12-23.md). Non chiudere qualifica negativaOTA/periferiche dalla sola conferma normale. Successivo recupero cacheFlow682e solo compilato, non caricato: pausaesplicita, ownerUSBchiuso.
