# Registry attivo / escluso / attivo — diagnosi del 22 dicembre 2026

Stessa immagine diagnostica, stesso asset, tre finestre fisiche da 60 secondi.
A prima: 22617 campioni, media extra 237,152938 µs; B escluso: 26434 campioni,
212,585420 µs; A dopo: 22619 campioni, 236,339891 µs.
A pesata: 236,746397 µs. Differenza A−B: 24,160976 µs in questo banco.
Nessun anticipo. B ha 3 IRQ non correlati: questi rimangono nel totale VM,
ma non nei tratti che richiedono un IRQ correlato. Nessun invalido/mismatch.

Esclusione solo diagnostica, mai scelta come ottimizzazione funzionale.
Non trasferire la differenza al riferimento e10 come risparmio garantito:
strumentazione e layout sono diversi. Le migrazioni funzionali successive
non hanno riprodotto un beneficio medio. Le ricevute originali sono nei tre
sottodirettori; source-overlay conserva gli input della versione misurata.
