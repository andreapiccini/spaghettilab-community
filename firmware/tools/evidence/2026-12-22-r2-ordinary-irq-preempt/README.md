# Ordinary IRQ preemption — scartato

Esito corrente: scartato per picchi fino a+8105µs; ripristino e10confermato boot339.
La preparazione sotto precede le prove; esiti e ripristino sono in fondo.

Piano registrato prima del codice e controllo scelto e10qualificato. Un solo nuovo
flag effettivo: SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT. HintON,indice/IRAM/
osservatoriOFF. Immagine15b6c52790b0198f24c08257e062d0a9fd2998524963dd359843fca9dd2c3d9f,
ELF2e75d372eca8b04fe8766f936d94c1bf7df0fcb0b44a6521510be32c0c7d7f8a.

La VM ordinaria interrompibile controlla pending dopo ogni istruzione, almeno
una per ingresso; il checkpoint arma la prossima scadenza prima del frammento
ordinario. Nessuna syscall o mutex interrotti a metà, nessuna ricorsione o callback
aggiunto ai servizi; istruzioni/PC/stack/budgetD10 conservati. Frammenti urgenti,
frequenze, task/core/priorità, ISR e protezioni invariati. Nessun vantaggio MCU
ancora attestato o garanzia sotto100µs; costo potenziale di polling da misurare.

Funzionali:10gruppi ASan/UBSan,2nativi,2defaultOFF passati. Due nuovi casi creano
una scadenza fra due publish e verificano l'armamento prima del lavoro ordinario.
Vecchi Scheduler+Interpreter esatti dd8edb1 contro nuovi test:entrambi falliscono
come previsto. Controllo negativo mai firmware o CTest positivo. Il primo giro
host falliva una vecchia attesa fissa di16istruzioni; aggiornata la condizione
per il nuovo policy1, conservando esattamente ripresa/stato/budget e avanzamento
1→2conpending persistente. Nessun limite funzionale allargato per passare.

SDK/audit:0nuovi statici/IRAM/frame,+20Btesto controe10;SDKconfig identica,
frameverificati senza crescita,IRQ solo notifica. TotaleR2+1192Bstatici,
+13256Btesto,+1280BIRAM,entrobudget. RowManager byteperbyte invariato rispetto
al riferimento. OTA richiesta sessione71/comando28,SDKconfirmation e screen
fisico ancora da verificare. Non trasferire tempi/heap/watermark di e10.

DefaultOFF,nessunmain/tag/nuovaCI o criteriooriginale chiuso. Source overlay in
source/ controdd8edb1 conhash. Nessunrawdispositivo. Log testo normalizzati nei
soli spazi finali; originali privati e metadata in log-format.json.


## Esito fisico — scartato

SDK confermato,boot338. Stessiasset/USB/INFO,60s,nessun anticipo/drop/reset.
Singolo1000:mediana210,p99459,max527µs extra,compute34104,80iter/s(−0,35%contro
primo e10). Concorrente1ms1000:mediana196,p99526,max3708µs,1oltre+1ms.
10ms200:mediana212,p994411,max8105µs,6oltre+1ms;100ms50:mediana232,5,max739,
zerooltre. Stato/lifecycle/cleanup/INFO/righe/archive conservati.

**Scartato**: la correttezza funzionale del punto di preemption non compensa
il peggioramento fisico dei picchi. Non attribuire senza altra prova questi
8,1ms al solo polling o al timer hardware; la causa reale resta aperta.
VM07/32/nuova sonda non ripetuti su variante esclusa. Ripristino ordinario
esatto e10 richiesto nella sessione71/comando30; non attestare completato senza
result/SDKconfirmation. Opzione sperimentale restaOFF,nessuna adozione.

Ripristino ordinario e10 successivamente SDKconfermato,boot339/10s salutari,INFO/righe/archive invariati. L’etichetta ereditata nel campo scope di health.json dice cc2f:erratum separato la corregge senza alterare dati o criteri; installer/hash e controlli riguardano effettivamentee10.
