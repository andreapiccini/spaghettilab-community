# DEC-DEADLINE-LEAD192-DIAGNOSTIC — 27 dicembre 2026

Delega utente vigente per prove reversibili; proposta B di CLAUDE-081.
Checkpoint codice303349a, riferimento BIN63a e b6 conservati. La fixture A sul
BIN63a misura8,246µs medi,max104,2897/35746 oltre10. Le dieci fasi normalizzate
non isolano da sole una causa: circa6,2–13,3% di casi tardivi per fase.
Prima leggere la sonda ack per separare arrivo tardivo e lavoro successivo.

## Esperimento

Flag OFF di default, esclusivamente board/R2/timer/profilo lead64: override
sperimentale a192µs dell’anticipo, lasciando invariata la scadenza vera e il
controllo che vieta riprese anticipate. Zero RAM aggiuntiva. Nessun cambiamento
ISR/priorità/soglie/capacità/ordine dei completamenti. Confronto di60s stessa
fixture A, due radio READY e peer compute. Nessuna suite lunga per diagnostica.

È soltanto una prova causale, NON una soluzione da adottare: può occupare fino
a128µs aggiuntivi per attesa, circa12,8 punti percentuali a1kHz. Il peer e i
servizi conservano codice e protezioni, ma il loro margine può peggiorare;
per questo la variante non viene promossa a preset né resa permanente.
Un beneficio indicherebbe di preparare la VM prima, lavorando utilmente nel
frattempo (C), anziché semplicemente aumentare il busy-wait.

## Ripristino

Dopo la lettura debugger della sonda ack occorre OTA ordinaria confermata prima
della misuraB. Verificare hash/codice/IRAM,zero anticipi e crash; conservare
anche fallimenti. Poi ripristinare il BIN63a ordinario, oppure una varianteC
solo dopo piano e checkpoint. Nessun cambiamento al bootloader in questa prova.
