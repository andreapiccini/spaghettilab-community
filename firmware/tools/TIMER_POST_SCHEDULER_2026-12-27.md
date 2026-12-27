# Timer: controllo dopo il turno ordinario

La nuova traccia localizza tutti gli otto eventi maggiori nel passaggio dal turno VM al servizio dispositivi. Il callback è già arrivato; manca un controllo della scadenza fra le due attività. È stato aggiunto il checkpoint esistente, mantenendo il servizio successivo. [Cause accertate, TODO, piani e limiti](../docs/architecture/TIMER_CAUSES_AND_PLAN_2026-12-27.md).

| Due finestre fisiche da 60 s | Prima: recorder ottimizzato | Dopo: checkpoint aggiunto |
|---|---:|---:|
| Attese | 77.414 | 77.407 |
| Extra medio µs | 7,149779 | 7,096632 |
| Massimo osservato µs | 64 | 55 |
| Oltre 10 µs | 1.645 (2,125%) | 1.326 (1,713%) |
| Oltre 40 µs | 12 | 7 |
| Oltre 60 µs | 1 | 0 |
| Lavoro utile, giri/s | 38.413,95 | 38.447,64 |
| CPU aggregata % | 89,887 | 89,648 |

Le singole prove danno media 7,093651/max55 e media 7,099613/max46. Zero anticipi o crash. CPU aggregata sui due core, non per-core; differenza piccola. Stessa fixture fd32c056, due radio READY senza traffico radio né ADC, nessuna sonda nelle misure normali. Il limite di tutti i picchi sotto 10 µs resta aperto: non attribuire i sette eventi oltre 40 a una causa senza nuova traccia.

BIN `3dab8419487f40cf34d6f5d2eff7d06a5aa6f7501d90605ffae254526457ed6a`, stessa SDK e solo flag POST_SCHEDULER_CHECKPOINT aggiunta rispetto ad a6c54747. RAM statica aggiunta 0 B, blocco IRAM selezionato 8.007/8.192 B invariato, frame Runtime 48 B invariato. Preset `timer-post-scheduler-candidate`; flag OFF nei default. Patch sul checkpoint 1b082c8 e piano precedente alla prova conservati nelle evidenze.

75 casi UBSan di scheduler/Registry/debug passati; Entry 9/10 nel profilo compatto, con il medesimo fallimento della memoria minima anche con flag OFF. Entry nel profilo di allocazione originale passa 10/10 con flag ON. Test e soglie non modificati: limite del test compatto esplicito, non un PASS totale del gruppo. Otto casi fisici di debug e cattura correlata passati. Sono regressioni mirate, non qualifica integrale.

Guard finale 10 s PASS: boot723/crash0/Standby/vuoto/16FREE/radioOFF/INFO, conferma SDK osservata e nessun JTAG dopo l'ultimo ripristino normale e caricamento R3. Owner156 dopo7, prossimo8. Rollback esatto a6c54747 disponibile. USB precedente recuperata tramite ricollegamento fisico; fallimenti conservati.

[Evidenze normali](evidence/2026-12-27-post-scheduler) · [diagnosi precedente](evidence/2026-12-27-recorder-residual). Stime conservative di padding non PASS conservate; budget effettivo verificato separatamente su sezioni ELF/mappa, senza aumentare il tetto.
