# R63: sonda fisica, non ottimizzazione adottata

Base1653b724 Flow readback conservato. Riferimento normale60s e R63diagnostico
in due finestre, dati grezzi completi39348/39348,count/somma/max/oltre10 coincidenti,
0invalidi/anticipi/crash.32record peggiori. Elf/bin/config privati congelati nel
banco timer-r63-stall-partition-2026-12-28/sdk-accepted; sdk-board riusabile come
workspace NON come immagine R63 futura. Hash e sorgenti nel manifest.

Unico evento>20:37µs a0.330487s, stallo I_STALL_ALL livello0 nell'intervallo
87.35..93.35µs, contributo IRQ/critiche0..7.35µs. Togliendo conservativamente
il readerTail6µs, almeno17.20µs di quella classe oltre la scadenza. Non è
attribuzione esclusiva a cachemiss: I_STALL_ALL comprende anche RAM/ROM busy,
RunStall esterno,fastL32R e aritmetica iterativa. Altri eventi richiedono
classi ulteriori; non attribuire tutti297oltre10 a questa sola causa.

Questi numeri non provano beneficio del codice della sonda o un limite di picco.
Nessuna nuova funzione produzione promossa. Preparazioni respinte per budget
8221/8245/8193 e fallimenti di compilazione restano nel banco locale,nessunflash
per quelle varianti. R63 finale8187B selezionati,1696B dati temporanei,
callback32B/helper80B, nessun task/coda/heap o stackallocato aggiuntivo.
