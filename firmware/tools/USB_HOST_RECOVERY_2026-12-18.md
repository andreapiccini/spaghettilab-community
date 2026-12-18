# Recupero USB confermato dopo la diagnosi CPU interrotta

Il recupero successivo ha identificato senza ambiguità la scheda tramite serialeUSB/MAC1C:29:04:C3:95:44,VID303a/PID1001,posizione0x02100000 e un unico dispositivo corrispondente. Una sola chiamata host libusb_reset_device ha reinizializzato la porta con successo. Nessun claim/detach di interfaccia, scrittura firmware/eFuse o reset di altri dispositivi.

Poi normali resetSDK, rilettura journal e immagine esatta343f6ff347fc20cc31d76bdb07a21c279a6ba028945c77017451c93ef8d3673c:slot1/seq12/SDKVALID. Hello confermaUID30962499163460,firmware0.0.0 e matrice/buffered_reference assenti. Verificati60,259s senza debugger,programmaEMPTY/Idle1 e tutte le righe libere. **Non serve più il distacco USB richiesto prima del recupero.** Non attribuire a questa immagine fisica i nuovi binari ricompilati in CI.

## Nuovo archivio guasti da conservare

Archivio passato da515a516,103record letti e conservati. Causa0x0d04/SYS_WATCHDOG,detail0/PART_SAFETY; nel codice di contexts_start questa parte ha limite heartbeat50ms. Gli ultimi record riportano safety_trip(SYS_WATCHDOG,0) e il successivo record Health, con isolamento confermato e cleanup_error0. La protezione ha richiesto il riavvio per mancato heartbeatSafety; non confonderla con il distinto erroreSDKtasknotfound diIDLE1 diagnosticato sulla0.7.0.

Il nuovo evento è stato osservato dopo la diagnosi interrotta e il recupero; la specifica operazione che lo ha causato non è provata. Non dichiarare normale funzionamento continuo durante il debugger né attribuire il reset a corruzione RAM. La lettura invalida dei TCB durante il boot rimane spiegata dal confronto esatto coi dati bootloader. Le pause registrate del campionatore non includevano tutto il comando halt: il massimo registrato12,122ms non esclude una pausa reale più lunga e non è una dimostrazione di margine rispetto ai50ms.

L'archivio516 è rimasto stabile durante i60s di controllo e la lettura successiva. Questo attesta il recupero osservato, non l'assenza del guasto precedente né tutti i carichi. Non ripetere automaticamente la lunga diagnosi con halt; preservare heartbeat e watchdog. Nessuna nuova soglia, timeout o correzioneSDK è autorizzata da questo esito.

[Manifest con stato,CPU aggregata della breve verifica,103record decodificati e hash](evidence/2026-12-18-usb-host-recovery/summary.json). Dump flash e log USB grezzi restano privati. Il valore CPU della breve verifica non sostituisce600s senza debugger e non è una nuova misura per core. Nessun ticket fisico viene chiuso.
