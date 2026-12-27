# DEC-DEADLINE-PREWARM-WAITS — screening C0, 27 dicembre 2026

Delega utente vigente per prove reversibili con funzioni conservate. B192 resta
solo diagnostico; nessuna sua promozione. Checkpoint303349a/555225b e BIN63a.
La sonda ack mostra3324/35757 arrivi già scaduti,max70µs; restano da separare
anche i costi successivi. Non prova che ogni picco abbia la stessa causa.

## Esperimento locale

Prima di `hal_deadline_ack`, solo se pending, eseguire un primo `wake_waits`.
Conservare il passaggio originale dopo ack. Il primo passaggio usa già i
controlli di scadenza reali e può risolvere eventi già pronti; non esegue codice
utente, non anticipa le attese, non aggiorna PC/cursori oltre le regole esistenti.
Riscalda il percorso prima della scadenza quando c’è ancora anticipo. Non si
introducono puntatori salvati, task, code, lock o memoria persistente.

Flag OFF di default, solo R2/lead64; esclude sonda ack e override192 per confronto
isolato. Capacità, soglie, IRQ e watchdog invariati. Zero RAM aggiuntiva,
conteggio IRAM completo prima del caricamento.

## Rischi e verifica

`wake_waits` può consumare topic/completamenti o gestire timeout I/O. Un primo
passaggio cambia il momento di tale osservazione e può costare più del margine
residuo; non è qualificato come semanticamente equivalente per ogni gara.
Prima screening fisico60s stessa fixture A e peer, due radio READY. Se non
migliora ripristinare il BIN63a e conservare patch/dati. Se migliora, verificare
prima adozione: evento/timeout simultanei, Stop/debug/epoch,8PT sfalsati,
attese100µs,ordine publish e progressi altri servizi/ADC/digitale. Nessuna
adozione definitiva con questi criteri ancora aperti. Il confronto non cambia
l’obiettivo: media e picchi possibilmente sotto10µs, senza soglie allargate.
