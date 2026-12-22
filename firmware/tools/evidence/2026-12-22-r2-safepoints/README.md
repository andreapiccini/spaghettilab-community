# R2 — controllo ai confini delle istruzioni: provato e scartato

22dicembre2026. Approvazione nella delega sul timing; piano scritto prima del
codice:DEC-R2-DEADLINE-SAFEPOINTS. DefaultOFF,nessuna adozione.
Prima dell'ordinario fra gruppi riarmava la scadenza;controllava pending dopo
ogni istruzione ordinaria,garantendo almeno una istruzione anche su continuazione.
Servizi sincroni indivisibili,priorità,frequenze,buffer,protezioni eD10 invariati.

## Confronto fisico omogeneo

B30962499065124,solaUSB,240MHz,R2/Q16/core0worker4KiB. Row-owner compilataON,
gatefinestraOFF durante le misure,come entrambi gli artefatti. Stessi pacchetti,
30s singolo1ms +30s concorrente1/10/100ms per versione;nessun debugger nei tempi.

| Metrica | Riferimento8310 | Safepoints412213 |
|---|---:|---:|
| Singolo1ms:mediana/P99/maxextraµs |246/505/758|240/536/689|
| Compute iterazioni/s nel singolo |27584,16|26243,60|
| Concorrente1ms:oltre+1ms /1000 |1|8|
| Concorrente1ms:maxextraµs |1018|4597|
| Concorrente10ms:oltre+1ms /200 |0|3|
| Concorrente10ms:maxextraµs |961|4389|
| Concorrente100ms:oltre+1ms /50 |0|2|
| Concorrente100ms:maxextraµs |831|1080|

Nessun anticipo o campione perso/fuoriordine. Pause/resume del compute,Stop/Delete,
16righe isolate,stesso boot durante ogni prova,archivio diagnostico invariato e
livelliINFO ripristinati. Boot308riferimento,309candidato. Dati di parete interni
alla VM;non qualifica GPIO né percentuali CPUpercore. Throughput compute−4,86%:
il piccolo miglioramento del massimo singolo non compensa la regressione.
**Candidato scartato.** VM07/32contesti/watermark non eseguiti sulla variante già
esclusa;non necessari per promuoverla perché non verrà promossa.

## Verifiche e risorse

4gruppi ASan/UBSanON e2OFF pertinenti passati;SDKON/OFF,protezione SDK/IRAM/
compilatore e budget passati. Rispetto all'immagine8310:0Bstatici,zeroIRAM,
+20Btesto,frameentro+32B;nessun heap/task/coda. ConfigSDKidentica.
Immagine412213675422f43b6daae5a4aedb0ad9b599a63532d7c3c68e104321c659243d,
1433312B;confermaSDK osservata. HashELF e sorgenti nel manifest. Nessuna nuova
CI o criterio originale chiuso. Build e host non qualificano il timing.

## Fallimenti di banco conservati

Il primo tentativo baseline-screen non ha risposto a RecorderStop/cleanup:
nessun risultato temporale valido,nessun boot finale attestato. Al ritorno,
Hello/status/archivio leggibili;programma temporaneo ancora attivo. Stop esplicito
confermato,poi rimossa solo la copia temporanea relative.sbp dopo verifica della
provenienza e backup locale. La precedente pulizia generica non-Idle era stata
respinta dal controllo automatico e non eseguita;mai cancellato un progetto utente.
La ripetizione baseline-screen2 è invece completa. Non sostituire i fallimenti
con il tentativo riuscito né attribuire tutte le interruzioni al debugger.

Il server di banco ora svuota i byte disponibili,anziché un byte per5ms:correzione
utile,ma non prova di risoluzione di ogni faultUSB. LogROM alle riaperture60..65:
USB_UART_CHIP_RESET;aprire/chiudere la porta può riavviare il micro. L'altro
adattatore USB-seriale appartiene al lavoro camera diClaude e NON va toccato.
Selezionare solo303a:1001/seriale1C:29:04:C2:15:24 e verificareHelloUID B.

## Ripristino e seguito

Ripristino esatto25d53 avviato nella sessione65,comando5;al momento della stesura
non ancora attestati confermaSDK e collaudo finale. Consultare checkpoint di ripresa
aggiornato,non dedurre l'immagine corrente da questa nota. Sourceflag restaOFF.
Il confronto non dimostra che aumentare i controlli possa eliminare le chiamate
lunghe. La prossima ipotesi deve ridurre lavoro delle chiamate o separarlo dal
percorso della VM,preservando ordine,errori,notifiche e sicurezze.
