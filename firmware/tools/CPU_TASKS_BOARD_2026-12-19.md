# CPU per attività — prova fisica del 19 dicembre 2026

DEC-CPU-TASK-ATTRIBUTION-20261219 implementata e misura temporanea qualificata. Scheda ESP32-S3 240 MHz, sola USB, senza matrice, programma vuoto/fermo e 16 righe isolate. Nessun peer CAN: questa prova non rappresenta il carico della rete a due schede.

| Core | Occupato | Libero |
|---|---:|---:|
| 0, sistema | 81,43% | 18,57% |
| 1, Runtime | 39,35% | 60,65% |

Percentuali per attività riferite alla capacità di **un core**: CAN applicativo 57,02%; Comm 14,17%; CAN HAL 3,02%; Safety 3,00%; System 1,45%; LED 0,80%; USB 0,63%; I2C interno 0,57%. Runtime sul core1 39,32%. Timer ESP 0,77% e timer FreeRTOS 0,008% hanno affinità non identificata dalla misura: non assegnarli arbitrariamente al core0. Finalizzatore OTA assente, non 0% misurato. Le 12 voci non esauriscono necessariamente ogni attività SDK/interrupt; il kernel può addebitare ISR al task interrotto.

## Identità, controllo dell'osservatore e ripristino

Sorgenti diagnostica 0714c64 (correzione asserzione del toolchain dopo 3da97dd); immagine ON SHA a678a0d053a372489c2a2dc0aa6e12cc4b071e61ec985ea0c878203cf3d10394, 1443056 B. Configurazione SDK identica, nessuna modifica SDK/protezioni/priorità/stack. ON aggiunge 224 B statici interni, entro 256 B; flag predefinito OFF.

Acquisizione reale 600,080 s più 60,031 s senza Flow, 301 Status, 284 finestre task valide su 597,594 s. Nessuna incoerenza attiva, errore Power, reset o nuovo archivio (generazione 516). CPU aggregata media ON 60,734%; riferimento OFF 600 s 61,246%: differenza −0,512 punti. Non dimostra che la diagnostica acceleri il firmware; non si osserva incremento oltre il limite di 1 punto. Entrambi i confronti sono sul medesimo banco senza peer, con arrotondamento dello Status e finestre distinte.

Ripristinata e riletta esattamente OFF SHA79ab8ac811048440c39da35c50db65d46bf649635d581f98702a01c3769afb5c, slot0/seq17/SDK VALID. Controllo finale 60,018 s, programma EMPTY/Idle e righe isolate; archivio516 invariato. La media del breve controllo finale 61,903% include avvio e non è un secondo benchmark600s. Backup flash privati conservati localmente, non pubblicati.

## Prossimo passo e limiti

Punto2 concluso; punto3 in preparazione: programmare la seconda scheda della stessa revisione e misurare traffico CAN reale con bus terminato, poi valutare DMA/hardware/algoritmi al punto4 e scegliere insieme al punto5. Nessuna ottimizzazione CAN/Comm/Runtime è approvata da questa misura. Nessun ticket fisico completo è chiuso e CPU sotto5% resta aperta. Campagne software/native/CI di consolidamento ancora da completare dopo l'utilità fisica, secondo istruzione utente.

[Dati misurati](evidence/2026-12-19-cpu-tasks/summary.json), [CSV attività](evidence/2026-12-19-cpu-tasks/tasks.csv), [piano approvato](../docs/architecture/PROPOSED_CPU_TASK_ATTRIBUTION.md).

[Finestre decodificate del segmento attivo](evidence/2026-12-19-cpu-tasks/decoded-active.json), [Status campionati](evidence/2026-12-19-cpu-tasks/cpu-status.csv), [record diagnostici filtrati con preambolo](evidence/2026-12-19-cpu-tasks/records-manifest.json). Il flusso include finestre di confine; per riprodurre le medie usare il segmento attivo dichiarato, senza includere le finestre iniziali.
