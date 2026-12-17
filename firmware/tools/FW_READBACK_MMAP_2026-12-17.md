# Rilettura flash mappata — verifica del17 dicembre2026

**Candidato in qualificazione; non promosso su main.** Piano DEC-FW-READBACK-MMAP-20261217 approvato dall’utente con «procedi». Codice `aae8784`; [piano e limiti](../docs/architecture/PROPOSED_FW_READBACK_MMAP.md), [manifest verificabile](evidence/2026-12-17-fw-readback-mmap/manifest.json), [ripresa](RESUME_2026-12-17.md). Il precedente [HAL_TIMEOUT](OTA_FINALIZATION_2026-12-17.md) resta documentato.

La SHA dei dati memorizzati usa ora una vista HAL fresca per giro: scratch256B, massimo4096B per chiamata, puntatore solo locale, hash di ricezione e lettura indipendenti. Nessuna nuova API, task o modifica dei timeout, delle priorità e dei buffer. Il worker approvato resta proprietario esclusivo della finalizzazione SDK/NVS.

## Prove software concluse

Sei casi sul writer reale, cinque gruppi mirati; confronto con il vecchio writer: tre fallimenti attesi. Suite complete153/153 normali e153/153 ASan/UBSan; concorrenti38/38 normali e38/38 sanitizzate. Quattro profili ESP-IDF5.5.4 compilati, opzioni SDK confrontate anche per quelle disabilitate; IRAM e immagini validi. Jobs RMT34304B invariati; tre casi di trasferimento dell’immagine completa nei due profili host.

[CI50141755737](https://github.com/andreapiccini/spaghettilab-community/actions/runs/50141755737) conclusa success: SIM153, concorrenti38, demo1, build board e tre casi immagine. L’immagine CI ha SHA diversa dalla build locale: manifest distinti, nessuna equivalenza binaria dichiarata e nessun artefatto scaricabile provato.

## Scheda USB, senza matrice

Installato il completo locale1439744B, SHA343f6ff347fc20cc31d76bdb07a21c279a6ba028945c77017451c93ef8d3673c, dopo backup privato4MiB e controllo di identità/journal. Scritto soltanto app0, preservando bootloader, partizioni, NVS/calibrazioni e archivi.

301 campioni su600.4898s connessi,591 ping, massimo intervallo1.0352s; successivi60.0109s senza traffico Flow e nuovo Hello esplicito riusciti. Programma fermo, righe isolate, matrice e riferimento bufferizzato non esposti. Archivio514 e relativo hash invariati. CPU68–74%: il requisito comune<5% resta aperto.

## Risorse: misura diagnostica separata

Dopo un trasferimento completo alla versione privata0.4.0, breakpoint successivo alla finalizzazione SDK: worker4096B+TCB352B+header8B+statici88B=4544B. Handle/lista e metadati MMU misurati conservativamente176B, inclusi entrambi i sentinella anche se preesistenti. Totale4720B su5120B; mutex MMU invariato. Vista firmware1536KiB virtuali,24 pagine64KiB, nessun buffer equivalente in RAM. Stack minimo libero osservato1424B; pausa diagnostica65.35ms. Non è una garanzia per carichi non provati.

La versione0.4.0 si è avviata, ha notificato esito positivo ed è rimasta stabile60.12s. Journal seq2,slot1,SDK VALID verificato dopo reset normale. Questa OTA con debugger non prova i tempi funzionali: la prova funzionale senza debugger è descritta sotto.

Conservati anche i tentativi non riusciti: prima Hello assente e USB recuperata con distacco dell’alimentazione; poi errore dell’osservatore che leggeva senza halt e interruzione prima di End; infine file di avanzamento vecchio che anticipava l’aggancio del debugger. Corrette soltanto le procedure private di banco, nessun limite di prodotto aumentato. Non attribuire questi eventi alla rilettura né occultarli come prove verdi.

## OTA sana senza debugger e riavvio confermato

Immagine sana0.4.1 intera1439744B, SHA d19deaea77b343cd5c5625cdbc5c6b8983ccc9509bcde1b865b6d7e00f8378de:2812 ACK, Begin39.3947s, End26.7811s sul limite30s, trasferimento totale652.6911s. Nuova versione0.4.1 realmente avviata, notifica positiva osservata e60.1121s stabili. Reset normale e ulteriori60.3846s passati: journal seq3,slot0,SDK VALID, stessa0.4.1 e archivio514 invariato. Margine End3.22s: non prova la durata di qualsiasi immagine più grande o di tutti i carichi futuri.

## Gate ancora aperti

Immagine deliberatamente bloccata/rollback automatico/FW_BOOT_FAILED in corso, poi ripristino completo e60s finali. Nessuna nuova riga originale chiusa finché la rispettiva prova non riesce. I256 criteri originali restano immutati; nessun ticket intero dichiarato completo. CAN fisico, RF, misure elettriche, CPU e altri criteri restano separati. Dump di flash, stack, USB e binari di banco rimangono privati.
