# Prova aggiuntiva delle attese 1 ms sostenute

22 dicembre, banco una B / sola USB / nessun carico. Prova fisica sul firmware
qualificato e10, senza nuovi flag o modifica all'immagine. Non sostituisce le
campagne precedenti, VM07 originale o il collaudo con strumenti.

Gli asset precedenti hanno conteggi fissi (1000/200/50) e un warmup iniziale10s
all'interno della cattura30s; il tempo restante mantiene il carico compute.
Sono confronti validi sugli stessi campioni, non50mila attese lungo tutto il minuto.
Per cercare eventi rari aggiungiamo60s di attese1ms continue con lo stesso loop
compute in un secondo protothread. I due tipi di prova restano distinti.

Il programma misura timestamp appena prima/dopo wait_until su un target di1ms
ricalcolato per chiamata. Sono attese ripetute, NON un timer cadenzato1kHz:
il lavoro fra attese allunga il periodo, senza falsare il target per chiamata.
Le statistiche sono locali VM:conteggio,minimo,massimo,somma,anticipo,sforamenti
oltre10/100/1000µs,timestamp del massimo e richieste già scadute prima della call.
Nessun recorder o lettura host durante la raccolta; soltanto keepalive. Le
istruzioni di statistiche fanno parte del carico; non confrontare direttamente
la media nuova con le mediane precedenti e non inventare p99 senza campioni.
Non è precisione GPIO o costo CPU libero. Nessuna tolleranza allargata.

Solo pacchetto di test noto,boardUIDverificato,Idle e16righe isolate,nessun altro
programma caricato. Prima salvare hash immagine/config/programma,boot,livelliINFO,
archivio diagnostico e crash_count(pubblico). Poi Load/Start della sola prova,
attendere che il protothread temporizzato completi60s di tempoMCU, leggere la
sua snapshot DONE, fermare e leggere compute, Stop/Delete soltanto del test,
ripristinare livelli e verificare boot/archivio/righe. Non cancellare diagnosi,
counter Safe o dati di programmi estranei. Nessun deploy automatico al reconnect.

Validare count>0,tempo finale>=60s,min<=somma/count<=max,conteggi coerenti,
count*1000+somma<=tempoMCU (intervalli non sovrapposti) e timestamp del massimo
nel periodo. Zero anticipi richiesto. Documentare eventuale persistenza del
contatore crash durante NORMAL60s:il firmware può azzerarlo e ciò non va nascosto
né rimosso per promuovere i tempi. Esito di questa prova non chiude i256criteri.
