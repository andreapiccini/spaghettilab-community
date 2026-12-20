# Ripresa del confronto compilatore già approvato

## Autorizzazione e perimetro

L’utente ha approvato esplicitamente «Approvo il confronto e la scelta qualificata», «Approvo la revisione R2» (SDK protetto, ottimizzazione PRIVATE dei soli componenti) e «Approvo il piano SDK Size». Queste decisioni sono nella conversazione e nei piani storici importati da 52ff827. Non sono una nuova delega generica: questo passo riusa esattamente il meccanismo e i profili già approvati.

Il branch attuale deriva dal riferimento precedente a quei file sperimentali e compila ancora il codice progetto e SDK con -Og. Il precedente Size aveva dato un miglioramento limitato sul firmware di allora; SDK Size non era qualificato per un errore iniziale. Non promuovere o reinterpretare quelle prove come successi del codice corrente.

## Applicazione corrente

Ripristinare dal commit 52ff827 il solo helper cmake/firmware_optimization.cmake, i controlli/test e i documenti dei piani. Collegare l’helper dopo project(backbone), come nella revisione R2 approvata; registrare il test di guardia nella suite host. Default sdk-default invariato: nessuna scelta di produzione finché non qualificata. Codice C funzionale fermo al checkpoint scelto dopo l’esperimento delle copie remote; un solo profilo alla volta, senza altre ottimizzazioni funzionali nello stesso confronto.

Primo confronto Performance (-O2 solo progetto), poi Size (-Os solo progetto) se utile per CPU/flash/risorse. SDK Debug -Og, wrapper dei task, assertion level2, watchdog, clock240, stack/buffer, task/core, tempi e capacità restano identici. size-with-sdk è nel meccanismo storico già approvato ma non è applicato al primo confronto; una prova eventuale deve mantenere esattamente il perimetro e i gate del piano SDK Size. Nessuna patch SDK o flag matematico non standard.

Verificare comandi effettivi e response file, metadati SDK, configurazione completa, simboli wrapper/IRAM, memoria statica/stack e dimensione slot. Non rilassare il verificatore per ottenere un esito verde. Confronti fisici di 60 s per variante secondo l’istruzione utente successiva ai piani storici; mantenere i collaudi completi al consolidamento dopo un beneficio, senza usare test host come stima CPU.

## Carico e scelta

Usare lo stesso firmware funzionale, sonde, configurazione e programma per i confronti. Banco singola scheda USB senza carichi: misure a riposo e programma intero realmente eseguito dalla MCU. Con un programma di calcolo continuo è normale occupare Core1: confrontare anche lavoro utile per secondo, precisione dei programmi temporizzati, risposte Flow e margine Core0, non pretendere una CPU bassa durante il lavoro utile.

Se c’è beneficio, completare regressioni normali/sanitizzate/native e profili SDK coinvolti, controlli delle protezioni/risorse, OTA e programma fisico; verificare il prodotto finale sonde OFF prima di cambiare default. Se fallisce, ripristinare il riferimento qualificato e conservare il tentativo. I requisiti originali aperti (CPU<5%, VM-07/2, rete e collaudi elettrici, PRG-01) non cambiano. Nessun tag o rilascio integrale prima della verifica dei criteri e delle limitazioni. [Lista del secondo giro](../../tools/CPU_SECOND_PASS_2026-12-20.md).
