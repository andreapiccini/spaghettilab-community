# DEC-RUNTIME-PHASE-20261222 — diagnosi prima dei giri leggeri

Autorizzata dalla delega temporale e CPU della sessione. Confronto CPU concluso:
lead16 Core0 62,0191%, Core1 94,0152%; lead32 retry 59,1611% e92,0791%.
La variazione fra catture della stessa immagine32 arriva a3,45 punti suCore1:
non attribuire la differenza16/32 all'anticipo. Un programma1kHz lascia poco
margine in questo profilo strumentato. Non è CPU idle o produzione qualificata.

Prima di cambiare cadenze, compilare gli osservatori esistenti
SBB_DIAG_RUNTIME_PROFILE eSBB_DIAG_RX_COMPARE insieme al profiloCPU senza
tabella task. Nessun nuovo codice, API, task o modifica funzionale. Baselead16,
22IRAM, bitmapPSRAM e recorder10B. Stesso programma congelato e60s steady.
Attivare il gate DeviceRegistry9 INFO soltanto nella finestra. Decodificare
12 fasi campionate1/16: tempo trascorso, include lock/IRQ e non è CPU pura.
Conservare CPU, frequenza giri, copertura, perdite, progresso e cleanup.

Limite aggiuntivo massimo1024Bstatici diagnostici eIRAMR2<=8192B; SDKconfig,
protezioni, stack, buffer e capacità invariati. In caso di budget/avvio/USB non
validi, fermare la propagazione e ripristinare il410a senza osservatori già
congelato. Nessun allentamento criteri o qualifica di tutte lefunzioni.

IpotesiClaude023/024: ogni timer ripassa i servizi; contare costo e giri prima
di adottare giri leggeri. Una eventuale variante successiva deve conservare
polling rapido durante misure continue, catture, frequenza, generatori, impulsi,
recorder e debug; le scadenze1ms non possono diventare2ms perdendo campioni.
Questo piano autorizza solo diagnosi, non implementa ancora la variante.
