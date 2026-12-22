# DEC-R2-SAFETY-RECHECK-ATOMIC-20261222 — piano prima del codice

Sessione timing delegata dall'utente, nessun altro consenso necessario nel
perimetro già definito. ROW-02/SAF-04/VM-03, manuale 7–8 e TIMING_CONSOLIDATION.
La prova recovery-empty è separata: esito e selezione vanno registrati prima di
scegliere il riferimento di questo confronto. Un solo nuovo flag per confronto.

## Contratto proposto

Il getter esistente safety_supervisor_recheck_epoch prende Safety.lock ad ogni
giro Runtime e anche nell'idle detector. Restituisce soltanto un contatore di
richiesta di nuova verifica dell'isolamento. Il solo writer, oltre a Init, è il
ramo di Recover rifiutato per mancanza di conferma fisica dell'isolamento.

Aggiungere un mirror atomic_uint allineato: zero in Init, store release subito
dopo ogni incremento protetto del contatore autorevole. Nel profilo sperimentale
il getter conserva controllo di inizializzazione e restituisce il mirror acquire.
La versione OFF resta byte-per-byte logica originale. Conservare il contatore
originale, tutti i rifiuti, errori, GPIO e lock nelle operazioni reali.

RowManager vede un nuovo numero e deve comunque chiamare locked_rows, acquisire
Safety.lock e attraversare le operazioni originali di isolamento/readback: il
numero NON è una prova di sicurezza o un permesso. Se la pubblicazione precede
l'unlock Safety, il lettore vede conservativamente lavoro e poi attende il lock
per i dati autorevoli. L'idle detector confronta con recheck_seen e resta sveglio
se c'è nuovo lavoro; non può autorizzare il recupero con questa cache. Nessun
nuovo task/core/priorità/rate e nessun ritardo programmato. Wrap mantiene uint32
originale; Init prima dei contesti. Nessun nuovo endpoint/ISA/formato persistente.

Flag default OFF SBB_EXPERIMENT_R2_SAFETY_RECHECK_ATOMIC, richiede R2 first-resume.
Safety resta proprietaria, nessun accesso a privati di altri moduli e nessun
nuovo header pubblico necessario. File CMakeLists, Safety.c, test Safety/Row.

## Budget e verifica

Massimo 8 byte statici con padding (4 oggetto), nessun heap/IRAM, frame +32 byte
massimo, testo +1 KiB; budget globali R2 invariati. SDK config e protezioni
identici. Audit di tutti i writer, indirizzo DRAM allineato e getter senza helper
atomico o lock. Host ASan/UBSan Safety/Row/VM/Scheduler/entry/debug, nativi, OFF.
Controllare incremento solo nel rifiuto che richiede verifica, nessun incremento
nel rifiuto a scheda sana, nuova verifica dopo readback inizialmente fallito.
Il controllo negativo che omette la pubblicazione deve perdere quella nuova
verifica e fallire i casi esistenti; mai caricare mutanti sul dispositivo.

Un caricamento e 60 s fisici identici 1/10/100 ms con compute; se beneficio,
60 s sostenuti, VM07 originale, 32 contesti, risorse/avvio. Non adottare una
mediana migliore con nuovi sforamenti oltre +1 ms, anticipi o regressioni.
Non chiamare throughput una percentuale di CPU libera. Ripristinare il
riferimento qualificato selezionato, hash/SDK/salute, se negativo. Nessun nuovo
main/tag/release/CI o criterio originale chiuso. Nessuna tolleranza allargata.

## Stato

Piano non implementato. Rimandato dopo la prova recovery-empty negativa: prima
valutare la collocazione del servizio FreeRTOS sulla CPU di sistema.
