# Diagnosi dei percorsi CPU interrotta

Il tentativo successivo al commit8476915 prevedeva600 campioni statistici per core, senza modifiche firmware. La verifica iniziale ha riletto l'immagine343, slot1/seq12/SDKVALID, e confermato60,250s con programma vuoto, Idle1, righe libere e archivio515. È una verifica preliminare, non il recupero finale.

La raccolta si è interrotta dopo203 campioni completi: il nome del task Runtime non era più valido. Il log OpenOCD registra reset software di entrambi i core prima della lettura invalida. Non attribuire automaticamente quei byte a corruzione RAM o quei reset a una causa firmware: la sessione con debugger altera l'esecuzione e la causa resta da determinare. Nessuna nuova percentuale CPU o frequenza dei risvegli viene qualificata.

Il cleanup ha tentato una normale rilettura/reset SDK, ma la porta non ha risposto. Un successivo normale reset tramite OpenOCD è fallito all'apertura USB, prima di eseguire il comando sul target. Entrambi i processi sono terminati; nessuna sessione diagnostica rimane intenzionalmente attiva. Richiesto all'utente di togliere la USB per5s e ricollegarla. **Stato successivo della scheda non ancora verificato: attendere la risposta e recuperare l'accesso prima di altre prove.** Non riprendere automaticamente il campionamento fallito.

[Manifest e hash delle evidenze private](evidence/2026-12-18-cpu-path-interrupted/summary.json). Nessuna scrittura flash, variazione di watchdog o modifica architetturale in questo tentativo. I dati precedenti rimangono distinti; nessun ticket viene chiuso.
