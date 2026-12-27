# DEC-DEADLINE-ACK-HISTOGRAM — prova causale, 27 dicembre 2026

Autorizzazione: delega esplicita dell’utente per prove sul timer e cambi
architetturali documentati, reversibili, senza rimuovere funzioni o allargare soglie.
Proposta tecnica CLAUDE-084; checkpoint sorgente303349a, riferimento BINb6 e
riordino BIN63a conservati. Nessuna adozione come requisito di produzione.

## Domanda

Al primo acknowledge della scadenza, il task arriva già tardi oppure perde tempo
dopo? Contare il margine target−now già disponibile nel percorso esistente,
una volta per target: >40,20..40,5..20,0..5µs di anticipo; ritardo0..10,
10..30,30..60,>60µs. Conservare il massimo ritardo.

## Contratto e costo

Flag diagnostica OFF di default, solo ESP32-S3/R2/timer con anticipo64.
Otto contatori32bit, ultimo target64bit e massimo ritardo32bit, al massimo
48 byte statici con allineamento; zero heap, zero code/task, nessuna nuova API
wire. Solo Runtime scrive. Lettura debugger esclusivamente dopo Stop; poi OTA
ordinaria protetta e confermata prima di altre misure o fine sessione.
Non toccare ISR, scadenza vera, attesa, watchdog, ordine dei completamenti,
log, soglie, frequenze o capacità. Le istruzioni aggiunte perturbano la misura:
confrontare60s con/senza, oltre10% usare solo indicazioni qualitative/proporzioni.
Verificare codice+letterali+allineamenti <=8192 byte e costo RAM reale prima OTA.

## Sequenza e ripristino

Confronto riordino senza sonda e fixture A; poi sonda60s stessa fixture;
Stop e lettura44 byte utili tramite debugger. Successiva OTA ordinaria
(B diagnostico oppure riferimento63a), senza misurare con watchdog alterati
dal debugger. Fallimento USB: un recupero documentato, poi fermare dipendenze.
BIN, hash, flag, risultati e fallimenti conservati. Il migliore rimane checkpoint
indipendente; una sonda non prova worst case o precisione GPIO.
