# Diagnosi del risveglio VM — conclusa, nessuna correzione promossa

Piano DEC-VM-WAKE-LATENCY-DIAG approvato con «ok procedi». Sola schedaB/USB,
240MHz,SDK protettoDebugOg,Performance,R2 soltanto di banco e flagVM_TIMING
esclusivo. Immaginedb7a29cdbddcc9e3ad1a7061ba84b04221e13b44a37515ce4e5dc49e8fdf0513,
1417248B. Il programma diagnostico wake_and_work haPT0temporizzato ePT1calcolo
intero; pubblica contatore+iterazioni. Differisce dall’originaleVM07: non è
accettazione né prova di tutti gli eventi/carichi. Fase ricavata dai locali
sospesi, non dalla prima pubblicazione osservata.

## Stesso boot189, stessa immagine/carico, programma non riavviato

| Finestra60s | GateOFF | GateON |
|---|---:|---:|
| Eventi previsti/osservati |600/600|600/600|
| Oltre±1000µs |18|26|
| Massimoµs |1571|1616|
| Lavoro utile iter/s |53421,21|52438,73|
| CPUaggregata media% |73,1935|73,8387|

Perturbazione dinamica della sonda:−1,8391% lavoro utile,+0,6452puntiCPUaggregata.
Il confronto non isola il costo fisso della sonda compilata e non misuraCPU
per-core. Le finestre sono consecutive, non un worst-case. Nessuna perdita log
nel segmento; decoder senza issue e senza marker di osservazioni mancanti.
GateOFF: zero record di sonda. Livelli32INFO ripristinati e verificati.

59intervalli completi selezionano la ripresaPT0 con peggior ritardo PRIMA della
VM in ciascun intervallo1s: non sono tutte le600pubblicazioni. In56/59la
scadenza è già passata prima di entrare nella coda; in2cade nella manutenzione
precedente, in1nel percorso scheduler. Tutte le6riprese osservate oltre1ms
prima dellaVM appartengono al primo gruppo. Fra le pubblicazioni sono26gli
outlier: il campionamento del peggior dispatch non li rappresenta tutti.

| Tratto dei campioni selezionati | Minµs | Maxµs | Mediaµs |
|---|---:|---:|---:|
| Coda |6|39|17,17|
| Manutenzione prima dello scheduler |175|717|259,54|
| Chiamata scheduler |0|5|1,17|
| Scheduler prima diPT0 |87|1329|185,29|
| TurnoPT0 |407|716|569,92|

Nel peggior dispatch: scadenza già superata di683µs all’entrata coda, poi34µs
coda+366manutenzione+1chiamata+255scheduler →1339µs prima dellaVM.
Il tratto scheduler può comprendere lavoro utile di un altro protothread
prima della scadenza: non chiamarlo interamente overhead. Ogni durata include
preemption/IRQ/lock, non è CPU esclusiva. La parte precedente alla coda include
il lavoro del giro precedente e altre attese: non è ancora attribuita a una
singola funzione. Questi dati escludono una lunga attesa della coda come causa
di quei campioni busy, non di ogni possibile carico o del caso timer-only.

## Risorse e verifiche

7gruppi normali+8sanitizzati,12casi decoder; dopo rimozione della variante,
7gruppi ordinariOFF passati. SDK/config/IRAM/immagine passati. Statica+88B,
testo+2680B,frame nel budget96B rispetto25d53. TUOFF senza simboli/corpo sonda.
Il margineRuntime è letto separatamente DOPO misure/cleanup, senza chiamate
firmware o breakpoint: stack16377B osservabili su16KiB allocati,13032Bwatermark
liberi,halt0,170483s,core ripresi e server chiuso. Non è timing no-debug.
DumpRAM e loggrezzi debugger restano PRIVATI; qui solo hash/metadati.

Preparazioni fallite preservate: prima sceltaID già occupati corretta PRIMA
della build; primo audit con vecchi flag dell’ancora vuotaSDK, risolto generando
baselineDebug con flag correnti senza cambiare checker/SDK; percorsoGDB locale
errato, corretto prima dell’attach. Nessuna di queste è una prova hardware
negativa. SessioneUSB16fallisce prima di azioni; unica verifica read-only
recupera l’accesso con scheda in avvio; sessione17successiva misura e ripristina.
Non attribuire autonomamente la causa del riavvio aDTR,cavo o firmware.

## Ripristino e continuità

Ripristinata esattamente25d53 viaOTA,confermaavvio,60s/31campioni CPUaggregata
30,0645%,programma10s/cleanup passati,boot190 invariato,EMPTY/Idle/16righe isolate.
USB17chiusa regolarmente dal comando4. Nessun readback finale flash/journal,
nessun tag,main invariato,VM07 resta aperto e limite1ms invariato.

CodiceR2/sonda tolto dal prodotto,conservato in experiment.patch+file nuovi:
app/entry/vm_timing_probe.c/.h,test/vm_timing/test_vm_timing.c+test.cmake,
fixture timed_round.sbs/timed_clock.sbs. Per ricostruire usare una copia isolata
della base3024a63,applicare patch e aggiungere i file nelle cartelle indicate;
portare anche decoder/test dal commit che contiene queste prove. La patch è
archivio, non una promozione o entrypoint hardware automatico. I controller
hanno path/UID/hash locali e richiedono revisione prima di esecuzione.

Nel codice corrente rimangono soltanto decoder/test e IDlog append-only
F094–F097 riservati. Formato16B: header(meta,due32),queue(t0,t1),scheduler(t2,t3),
turn(t4,t5). Metadata:sequence17bit in15..31,missing in14,attesa12bit in2..13,
esito2bit in0..1. Decoder gestisce argomenti signed come bit32,wrap/boot/perdite/
ordine e separa campioni mancanti. Nessun nuovo servizio o scheduling operativo.

[Proposta successiva, non approvata](../../../docs/architecture/PROPOSED_VM_REGISTRY_EMPTY_TIMING_2026-12-20.md):
misurare uno snellimento locale delle scansioni vuote del registro, senza
spostare servizi o ridurre frequenze. Vecchi tentativiCPU restano respinti.
