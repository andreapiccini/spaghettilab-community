> Esito: screening completato,non adottato; [confronto,limiti e ripristino](../../tools/TIMER_SERVICE_ADMISSION_2026-12-27.md). Codice conservato come patch,non attivo nel sorgente normale.

# A2 — ammortizzare i frammenti di ammissione

Revisione del medesimo piano approvato: A1 migliora poco media8,270→8,019µs/max112→107,compute96,41% eCPU91,434→91,057%; quotaoltre10 ancora7,70%. Non adottata dallo screening. Una sola variazione per A2: quantum dell’esecuzione utile16→64,controllo IRQ per istruzione invariato. Si ammortizzano r2_run,guardie e snapshot fra frammenti; tutti i controlli restano,si ripetono per frammento64 invece16. D10 reale1000 resta invariato e verificato daStatic_assert sul valore64,non sul valore predefinito16.

Restano finestra65..192,lead64,unaIRQ,target/epoch una volta,due per giro,esclusioni I/O/topic/debug/comandi e servizio successivo nella stessa posizione. Eventuali comandi sono osservati al confine del frammento: rischio maggior intervallo fra verifiche,sempre entro la finestra hardware più istruzione/syscall in corso; IRQcontrollata ogni istruzione. Nessuna nuova risorsa rispettoA1,32Bstatici,stackcap128B aggiunti,IRAMcap8192,nessun cambio API/ISA/boot.

Delega temporale e approvazione esplicita sul meccanismo in vigore,documento prima del codice. Screening60s identicoCPU_LOAD1Hz,pacchettofd32c056,confronto riferimento eA1. Se non migliora nettamente o regredisce,ripristino63a/guard; se utile resta sperimentale fino alle regressioni pertinenti. CheckpointA1 sorgente eBIN congelati,nessunoverwrite delle prove.
