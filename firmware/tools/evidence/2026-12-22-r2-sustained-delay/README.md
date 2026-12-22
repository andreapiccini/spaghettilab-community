# Attese 1 ms sostenute — riferimento e10

Prova fisica aggiuntiva60s, immagine e10acd / ELFe3564f, boot341, unaB soloUSB.
26566 attese, minimo50µs, media173,241µs, massimo885µs EXTRA rispetto a1ms.
Zero anticipi, zero oltre+1000µs;21256oltre100µs. Nessuna richiesta già scaduta
prima della chiamata. FinestraMCU60001646µs, massimo a35,134439s dall'inizio.
Compute concorrente avanzato1829501iterazioni; nessuna percentuale CPU libera
attestata. Crashcounter0→0, boot341invariato, archivio22/boot311/hash invariati,
INFO e righe ripristinati; programma di prova fermato/rimosso regolarmente.

Non è un timer cadenzato1kHz: target assoluto ricalcolato per ciascuna attesa.
Le statistiche VM aggiungono lavoro fra le attese. Aggregati locali, niente
mediana/p99 ricostruiti, niente precisioneGPIO. Non confrontare direttamente
questa media con mediane degli asset precedenti a conteggio fisso. Il criterio
superato qui resta ±1ms; sotto100µs, worstcase e criteri originali rimangono aperti.

[Metodo e riuso](../../VM_DELAY_SUSTAINED_GUIDE.md). Source e manifesto qui;
assemblare col tool della repo e verificare SHA prima del Load. Controller è
archivio della sessione con percorsi locali, non eseguire alla cieca. Nessun raw
RAM/flash/NVS o segreto pubblicato. Nessun nuovo firmware caricato per questa prova.

## Ripetizione indipendente dopo i confronti del servizio timer

Stesso e10,SDKboot349,identico asset:26584attese in60s,media173,1978258µs extra,
min54,max942,zero anticipi/oltre+1000µs/giàscadute. Cleanup/INFO/righe e archivio
conservati. Due prove sostenute:53150campioni,somma9206623µs,media pesata
173,2196237µs,max942. Dati in repeat-after-timer. Il limite storico viene
riportato,ma la scelta sperimentale corrente considera prima media/distribuzione,
come richiesto dall'utente; nessuna garanzia universale o criterio originale chiuso.
