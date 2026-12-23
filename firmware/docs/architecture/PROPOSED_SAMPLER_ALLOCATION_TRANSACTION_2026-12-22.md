# DEC-SAMPLER-ALLOCATION-TRANSACTION-20261222 — prova del percorso di errore

Stato: esperimento autorizzato dalla delega architetturale del22 dicembre,
registrato prima del codice. Non adozione v1 né chiusura MEAS-03/T15.

## Problema e requisito

MEAS-03, HAL sampler, D9 e validazione del campionamento richiedono capacità
preservate e rilascio certo delle risorse al fallimento. `sampler_digital.c`
alloca8×4032B interni più descrittori e pubblica ogni puntatore prima di sapere
se il gruppo completo entra. Un OOM parziale trattiene i blocchi e può impedire
funzioni successive. La DRAM ordinaria del bitmap misurata prima dei worker è
12659B; il limite suggerito dal codice va verificato, senza ripetere OOM che
consumino progressivamente memoria.

## Modifica e confini

Flag sperimentale defaultOFF `SBB_EXPERIMENT_SAMPLER_ALLOC_TRANSACTION`.
Solo Platform ESP32-S3: costruire descrittori e8buffer in variabili locali,
liberare tutti i nuovi blocchi se una qualsiasi allocazione fallisce e pubblicare
il gruppo solo dopo successo completo. Il percorso dopo avvio GDMA e la cache
fra acquisizioni riuscite restano invariati in questo esperimento: non liberare
buffer mentre hardware potrebbe possederli. Il difetto distinto del cleanup
SDK bloccante resta aperto e non è attestato risolto da questa modifica.

Nessun nuovo task, ISR, formato, protocollo, capacità o soglia. Stessi8blocchi,
4032B, FIFO8192campioni e1MS/s. Massimo40B locali per i puntatori, nessun heap
aggiuntivo permanente; costo solo sul primo avvio. SIM non cambia perché non
usa il backend SDK. Alternative DMA/PSRAM o migrazione di metadati rinviate al
dato fisico e al confronto sul rischio cache/flash.

## Verifica e ripristino

Compilazione SDK una volta con configurazione identica al candidato bitmap;
controlli immagine/IRAM e sorgenti. Sulla scheda sola USB: fixture normale riga2
INPUT; prima analogico1000campioni, poi tentativo digitale e ricezione esplicita
del risultato, quindi analogico di nuovo senza reset per verificare recupero.
Non chiamare OOM una qualifica digitale. Verificare Stop/Delete, isolamento,
boot/archivio invariati e nessun errore nuovo. Osservare i puntatori e contatori
heap con il metodo metadata già usato, fuori da finestre temporali.
Conservare esiti negativi. Ripristino SDK tramite normale OTA del bitmap
fc5e5817969760edf6753f77401a96fdbff1faf8c66daa9281ba58512c1d4f42.
Non attivare UART non qualificata né dispositivi estranei. Nessun main/tag.
