# Recorder: prova sotto carico non superata e recupero

Tentativo fisico distinto dalla [prova riuscita di 60 secondi a tre segnali](RECORDER60_USB_2026-12-18.md). Firmware baseline 0.0.0/immagine343, sola USB, senza matrice e senza risorse di uscita dichiarate dal programma di banco. Nessuna modifica firmware o SDK.

Il programma finito prevedeva 50000 pubblicazioni nominali a 1 kHz, dopo un'attesa iniziale, per superare la capacità del recorder. Durante l'attesa/richieste diagnostiche la CPU aggregata è arrivata al 95% e Status ha riportato un turno massimo di 2504 µs. Una lettura black box non ha ricevuto risposta entro il timeout; anche lo stato richiesto dal cleanup è andato in timeout. Questi dati non provano che il buffer si sia riempito, che la pubblicazione abbia raggiunto 1 kHz o che la causa sia il recorder. Il traffico diagnostico fa parte del carico di questa prova.

Il recupero successivo ha riaperto la USB e osservato un reset USB_UART_CHIP_RESET. Il programma risultava in esecuzione; Stop e Delete sono stati confermati. Stato finale EMPTY/Idle1, tutte le righe libere, archivio guasti ancora generazione515. Il recupero dopo reset non dimostra continuità del funzionamento precedente e l'archivio invariato non esclude un problema transitorio.

Non è stata scaricata la traccia completa. Riempimento circolare, cursori, conservazione e riuso restano aperti; nessun ticket viene chiuso. Prima di ripetere il carico separare pubblicazione, recorder e richieste black box, conservando questo tentativo fallito. Non ridurre requisiti o protezioni per ottenere un pass.

[Manifest con campioni Status, errori, recupero e hash delle evidenze locali](evidence/2026-12-18-recorder-ring-failed/summary.json). Dump flash e log grezzi privati non sono pubblicati.
