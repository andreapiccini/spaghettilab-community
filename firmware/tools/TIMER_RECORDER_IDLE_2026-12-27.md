# Recorder inattivo: primo intervento e confronto fisico

Il percorso inattivo è stato verificato prima della modifica: il claim atomico precede la coda e resta fino alla risposta; le risposte pendenti, iscrizioni e download impediscono il ritorno rapido. La guardia usa il predicato già esistente, senza nuovo stato o risorse. Dettagli, certezza delle affermazioni e TODO nel [piano](../docs/architecture/TIMER_CAUSES_AND_PLAN_2026-12-27.md).

| Due finestre60s | RiferimentoC | CandidataR1 |
|---|---:|---:|
| Attese |75591|77414|
| Extra medioµs |7,490191|7,149779|
| Massimoµs |59|64|
| Oltre10µs |2781(3,679%)|1645(2,125%)|
| Oltre40µs |154|12|
| Oltre60µs |0|1|
| Compute giri/s |37296,72|38413,95|
| CPU aggregata% |90,028|89,887|

Media e lavoro utile migliorano; il massimo no. Non è dimostrato che il64 sia la medesima causa precedente. Conservata come candidata, flagdefaultOFF; prossimo passo nuova localizzazione prima di altra modifica. Nessuna garanzia tutti<10.

BINa6c54747, soloSBB_EXPERIMENT_RECORDER_IDLE_GUARD=1 in più rispettoC, SDKidentica, RAMstatica0B aggiunta, IRAM8007B invariata. Frame recorder256B invariato, helper32B; non è una misura del massimo stack di ogni cammino. Preset timer-recorder-idle-candidate.

17casi recorderUBSanPASS, formattazione548sorgentiC/70PythonPASS. Prova fisica16reti61,1sPASS per5241record contigui,valori/cursori/download/suffisso/rifiuto futuro/riuso. Frequenza e intero firmware non qualificati da questa prova. Dati in [evidenze](evidence/2026-12-27-recorder-idle).
