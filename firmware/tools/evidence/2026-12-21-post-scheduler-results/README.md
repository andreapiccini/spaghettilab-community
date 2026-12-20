# Misura Runtime/Core1 del21dicembre2026

DEC-VM-POST-SCHEDULER-PROFILE-20261220 approvata. Ripresa dopo «Riprova adesso»: sessione25 esclusiva, schedaB UID30962499065124, solaUSB, nessun dispositivo/carico. Stessa immagine e boot204 nelle due finestre60s. VM ordinaria con registro sperimentale, CPU/RX/RUNTIME compilatiON e altri quattro osservatoriOFF; SDK protetto/240MHz. RXfast1 verificato da record dell’avvio corrente. [Build/budget e tentativi precedenti](../2026-12-20-post-scheduler-profile/README.md) conservati, non sostituiti.

## Esito della misura

| Fase dopo scheduler, suCore1 | Tempo trascorso medio per giro campionato |
|---|---:|
| Gestione righe |117,71µs|
| Registro dopo scheduler |76,52µs|
| Gestione programma |71,25µs|
| Misure |70,46µs|
| I/O |31,43µs|
| Generatore |17,77µs|

Prima dello scheduler: registro63,49µs e debug98,32µs. Scheduler761,30µs comprende anche lavoro utile dei programmi: non considerarlo tutto inefficienza. Policy36,18µs include manutenzione finale del suggerimentoidle; coda9,93µs; completion/shutdown/IRQ28,73µs. Le medie includono costo della sonda, lock, interruzioni e preemption: non sono CPU esclusiva, massimi o causa certa di ogni ritardo. Non moltiplicarle indiscriminatamente per i giri per ricavare percentuali: campionamento1/16 e possibile correlazione con le attività periodiche.

29finestre complete,2813giri campionati, nessuna perdita trasporto e nessun errore del decoder fasi. Contatore indipendenteF081:767,62giri/sOFF e762,41ON; contatore fasi762,34ON. Il confronto stessa immagine/boot misura il costo incrementale della sonda:69777,55→69308,80iterazioni utili/s,−0,6718%. Non isola il costo fisso dei profilatori compilati. CPUaggregata77% in entrambe le finestre sotto calcolo intenzionalmente intenso, non nuove percentuali per core a riposo.

Programma combinato wake_and_work:600/600eventi ordinati in ciascuna finestra. OFF181oltre±1000µs,max2118µs; ON189,max2299µs. Requisito1ms NON superato; questo non è il collaudo originaleVM07 e non sostituisce le sue prove. Nessuna tolleranza, frequenza, capacità o protezione modificata.

La diagnostica per-task CPU presenta10errori in ciascuna finestra, owner3 HAL_IO/detail1, come già noto sotto saturazione. `cpu-off.json` e `cpu-on.json` conservano esito incomplete/false: non usare finestre invalide o queste medie delle fasi per attribuire percentuali ai task. Il decoder fasi e il contatoregiri sono osservatori indipendenti, validati con i loro record.

## Memoria e riproduzione

Snapshot stack separato DOPO tempi e cleanup:16377B osservabili su16KiB allocati,13112B di watermark libero. Core sospesi0,1685s, poi ripresi; nessuna lettura debugger durante le finestre. Valori riferiti solo al carico provato. Nessun dumpRAM, NVS o flash pubblicato.

`bench.json` conserva ancore, eventi, finestre, pulizia e boot; binari `*-logs.bin` sono record diagnostici e `*-recorder.bin` dati del programma acquisiti, non dumpRAM. Manifest sorgente e hash immagine collegano la variante. `summarize.py` si riesegue conPython standard da questo checkout: ricontrolla i log tramite il decoder corrente e rigenera `summary.json`. `collector-reference.py.txt` conserva il metodo di acquisizione per revisione, con percorsi della sessione originale: non eseguirlo direttamente da questa cartella. Per nuovi collaudi creare una sessione/risultati nuovi, rispettare la guidaOTA e non riusare i vecchi comandiUSB.

## Interpretazione e seguito

Il tempo dopo scheduler è distribuito fra più servizi; le righe sono la maggiore singola fase di questo gruppo, circa118µs, non un’unica causa dimostrata del limite1ms. Prima di cambiare: distinguere lavoro necessario e controlli di servizi inattivi, inventariare scrittori/risvegli e presentare un piano mirato con invarianti e ripristino. Nessuna nuova modifica funzionale è qui approvata o adottata. Test periferiche, CANmulti-scheda, stabilità/worstcase e tagv1 rimangono separati.

## Ripristino

Ripristinata immagine esatta25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91, confermaSDK osservata. Boot205 stabile:60s idle,31campioni,30,0645% CPUaggregata (30–31%), più prova programma10s e comandi FREE/capture invalida. Stop/Delete completati:Empty/Idle,16righe isolate, livelli32INFO ripristinati. Nessun nuovo readback flash/journal completo attestato. Nessuna modifica funzionale sperimentale adottata, nessun tag/main. SessioneUSB25 chiusa al termine, come verificato nel riepilogo di chiusura.
