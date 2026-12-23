# DEC-RECORDER-COMPACT-STORAGE-20261222 — stesso recorder, meno RAM

Stato: esperimento autorizzato dalla delega del22 dicembre; piano prima del
codice. Collegato LOG-04, D58/D59 e MEAS-03. Non chiusura dei criteri originali.

## Problema misurato e alternativa

Bitmap PSRAM recupera8028B ordinari ma porta PSRAM a95,364336%:97216B liberi
su2097132. Non adottare e non alzare95%. Il recorder alloca524288B per43690
record da12B. Di ogni record, due byte sono sempre scritti zero (`put(p+6,0,2)`)
e non rappresentano informazione. Si possono omettere nella sola RAM privata,
ricostruendoli zero all'uscita, senza ridurre il numero di record o la fedeltà.
Questo precede nuovi trasferimenti DRAM→PSRAM e il rischio DMA/cache/flash.

## Contratto, implementazione e compatibilità

Flag defaultOFF `SBB_EXPERIMENT_RECORDER_COMPACT_STORAGE`. Memoria privata:
10B (timestamp32, network16, valore32) per gli stessi43690record =436900B.
Risparmio previsto87388B PSRAM contro allocazione attuale524288B.
D58 resta budget512KiB e capacità logica invariata: record trasportato12B,
stessi bit timestamp/valore/network e due byte riservati zero. Non riutilizzare
lo spazio risparmiato per aumentare il numero di record. Nessun formato flash,
ISA, schema Flow, versione pacchetto o migrazione: il ring è volatile e
ricreato all'avvio. Log ring, buffer VM, capture e recorder logico non ridotti.

Solo `middleware/meter/recorder.c` e opzione radice. Stesso observer publisher,
lock, ordine, finestre/download da512B, slot e controllo epoch/cancel. Scrittura
usa10B; download ricostruisce al massimo512B nel frame già posseduto, anche se
inizia/finisce a metà record e attraversa il giro ring. Nessun nuovo task,
ISR, allocazione per giro, o scratch512B aggiuntivo. Il costo di ricostruzione
è solo durante download; mantenerlo limitato al budget512B e misurare il timer.
Non attribuire riduzioni CPU o latenza alla sola stima dei byte.

## Prove e ripristino

Test pertinenti recorder: download completo e parziale, byte riservati zero,
riavvolgimento, timestamp wrap, selezione multirete, cancellazione e coda piena.
Una build SDK con config invariata e flag bitmap+17IRAM. Sulla scheda: recorder
su topic di sistema, download e validazione wire12B; metadata PSRAM e ordinaria;
prova timer60s e nuova verifica analogica/rilascio. Se non funziona ripristinare
il riferimento f0 già confermato, senza bitmap. Nessuna promozione con D59 oltre
soglia. Il candidato compilato transazione2f6cc7c4 non è stato caricato.
