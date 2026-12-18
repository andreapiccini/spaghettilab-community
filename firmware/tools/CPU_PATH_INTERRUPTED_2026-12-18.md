# Diagnosi dei percorsi CPU interrotta

Il tentativo successivo al commit8476915 prevedeva600 campioni statistici per core, senza modifiche firmware. La verifica iniziale ha riletto l'immagine343, slot1/seq12/SDKVALID, e confermato60,250s con programma vuoto, Idle1, righe libere e archivio515. È una verifica preliminare, non il recupero finale.

La raccolta si è interrotta dopo203 campioni completi: il nome del task Runtime non era più valido. Il log OpenOCD registra reset software di entrambi i core prima della lettura invalida. Non attribuire automaticamente quei byte a corruzione RAM o quei reset a una causa firmware: la sessione con debugger altera l'esecuzione e la causa resta da determinare. Nessuna nuova percentuale CPU o frequenza dei risvegli viene qualificata.

Il cleanup ha tentato una normale rilettura/reset SDK, ma la porta non ha risposto. Un successivo normale reset tramite OpenOCD è fallito all'apertura USB, prima di eseguire il comando sul target. Entrambi i processi sono terminati; nessuna sessione diagnostica rimane intenzionalmente attiva. Richiesto all'utente di togliere la USB per5s e ricollegarla. **Stato successivo della scheda non ancora verificato: attendere la risposta e recuperare l'accesso prima di altre prove.** Non riprendere automaticamente il campionamento fallito.

[Manifest e hash delle evidenze private](evidence/2026-12-18-cpu-path-interrupted/summary.json). Nessuna scrittura flash, variazione di watchdog o modifica architetturale in questo tentativo. I dati precedenti rimangono distinti; nessun ticket viene chiuso.


## Analisi offline della lettura invalida

Il PC finale del core0,0x403cd9b6, è esterno ai segmenti eseguibili dell'applicazione343. Ricade nel segmento codice bootloader0x403cb700/12104B, identico byte per byte nel backup flash storico precedente alle OTA e nel binario bootloader locale (SHA256 del segmento9c0462ea0802bdf06eb36c32ca17c2d76c19660583aad269ebd350b8abe25b9d). Il bootloader locale risolve quel PC in process_segment_data. Non è stata possibile una nuova rilettura flash dopo l'interruzione: il confronto è con il backup storico, non una verifica attuale del bootloader.

La lettura a0x3fce37dc, usata come nome del task Runtime, restituisce79746520616c69676e65640a006d6f73. Gli stessi16B sono presenti esattamente a quell'indirizzo nel segmento dati bootloader del backup storico, caricato da0x3fce2820 per5360B. Il campionatore stava interpretando come TCB dell'applicazione RAM già riutilizzata dal bootloader. Questo spiega il nome invalido senza dimostrare corruzione heap dell'applicazione; non spiega il motivo del reset.

Prima di un eventuale nuovo campionamento, il controllo dell'osservatore deve rilevare reset/riavvio prima di leggere puntatori TCB e invalidare la finestra, senza tentare di proseguire durante il boot. Questa è una correzione dello strumento host, non una proposta per cambiare watchdog o startup del firmware. La raccolta rimane fallita e il recupero USB rimane da confermare.
