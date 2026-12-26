# Prove publish — 25 dicembre2026

Sei finestre fisiche da60s: riferimento e cinque candidati scartati. Stesso
programma, due radio READY, nessun traffico radio/ADC nella misura. comparison.json
contiene tempi extra, conteggi completi e avanzamento del programma concorrente.
Le patch sono archivi di esperimenti, NON modifiche adottate o da riattivare come
prodotto. Nessun nuovo limite temporale garantito o criterio rinominato PASS.

Ogni JSON riporta hash BIN, RAM aggiuntiva, boot/crash e pulizia. Gli hash sorgenti
legano le prove ai rispettivi overlay; la base sorgente è0b985b2. I file host
attestano soltanto i controlli logici mirati, mai prestazioni MCU o suite completa.
Gli errori iniziali nel banco sono conservati in harness-corrections.json.

final-state.json attesta il ripristino esatto1bb4 con OTA/conferma SDK, guardia10s,
programma assente/slotFF,16righe isolate,radioOFF,logINFO e porta USB chiusa.
La checklist20/20 storica resta distinta. Nessuna nuova ora o CI dichiarata.
CAN resta in pausa. Nessuna identità reale, credenziale, BIN/ELF, dato black-box
o cattura seriale grezza viene pubblicata. Manifesto SHA256 escluso se stesso.
