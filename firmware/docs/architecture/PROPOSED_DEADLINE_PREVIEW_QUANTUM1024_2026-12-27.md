# DEC-DEADLINE-PREVIEW-QUANTUM1024 — screening C7

Autorizzazione: delega temporale esplicita27dicembre; prova reversibile, non adozione.
SB-20: ridurre ritardo senza sacrificare avanzamento dei programmi. C6 con conteggio congelato dalla MCU:32099,85 iterazioni/s contro35070,05 del riferimento63a,91,53%, sotto95%. Media6,763µs e massimo64µs contro8,193µs/91µs nel rispettivo minuto.

Unica variazione daC6: quantum massimo del frammento di preparazione128→1024, entro il budget logico D10 esistente. Resta il controllo hardware prima di ogni istruzione, seconda IRQ a−20µs, finestra massima172µs e riserva aggiuntiva128µs per millisecondo. Nessuna istruzione utente in ISR, nessuna soglia/clock/capacità modificata; nessuna nuova RAM statica. Stop/debug/epoch controllati fra frammenti: rischio maggiore intervallo fra controlli, limitato dalla finestra hardware; da qualificare prima dell’adozione.

File: sola validazione CMake del parametro; Scheduler e VM invariati. Compatibilità ISA/API/persistenza invariata, flag sperimentaliOFF di default. Rischi ereditati C3–C6 su completamenti concorrenti restano aperti: non dichiarare qualifica funzionale dal solo carico puro.

Confronto: stesso pacchetto MCU-score fd32c056, due radio pronte,60s, baseline72; media/max/contatori, zero anticipi/crash, avanzamento almeno95% del riferimento. Prima SDK/config identici, budget IRAM8192B e controllo dei percorsi cache-safe; dopo beneficio, regressioni mirate. Ripristino: binario63a96de5 già verificato e relativo guard. Conservare patch e risultati anche in caso negativo.
