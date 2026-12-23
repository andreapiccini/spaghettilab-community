# DEC-R2-READY-BREAKDOWN-20261222 — piano rapido prima del codice

Worker203,343µs eWorker+demand205,909µs non migliorano e10 173,220µs:
non selezionati,nessun testesteso prima del beneficio. Il trattoIRQ→READY rimane
il bersaglio. Estendere il solo osservatore read-only,senza modificare scheduling,
funzioni,priorità,core,Stack o protezioni:timestamp al primo pollVM che vedeIRQ,
ingressoCheckpoint conpending,uscitadrain_commands euscitadeadline_allowed.
Con IRQ esatto giàcorrelato eordineverificato,partizionare I→C,C→G,G→H,H→R;
nel sottogruppo con pollvalido dividereI→C inI→P eP→C. Conteggi dei sottogruppi
separati,nessuna media attribuita a campioni mancanti. TotaleVM e fasi restano
confrontati esattamente. Non chiamare l’APIreceive unhookkernel.

Profilo e10/Q16+SBB_DIAG_R2_CAUSAL_TIMING,Worker/A/B/ablation evecchi osservatori
OFF. Reportversion3 con quattrorecord aggiuntiviCE20..23,fineCE1F. NessunIRQnuovo
lavoro,heap/task/queue;max128Bstatici e2KiBtesto aggiuntivi controosservatoreR2,
IRAMinvariata. Solo marcatoriRuntime al ritornoIRQ,non a ogniistruzione.
Build singola inPerformance giàqualificata,flash e60s fisici stessoasset.
Per istruzione utente rinviare suite funzionali/qualifica:integrità minima del
binario/profilo e delle somme soltanto. Risultato diagnostico,non candidato
ottimizzato o nuovo riferimento. Conservare tutti i risultati negativi e
ripristinare e10 a fine diagnosi;nessunmain/tag/release/criterio chiuso.
