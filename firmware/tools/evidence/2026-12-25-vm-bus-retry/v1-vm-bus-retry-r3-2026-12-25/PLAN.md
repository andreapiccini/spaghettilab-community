# DEC-VM-BUS-RETRY — R3, nessun controllo nel loop normale

Dettaglio locale dello stesso piano approvato. R1media60,387µs eR2media51,386µs nonselezionate. R3 ripristina turn_loop.inc byte-per-byte R19: BUSY ritorna il normaleTURN_READY,PC eargomenti conservati. La bitmap4B serve solo alle pubblicazioni/debug/lifecycle; nessun controllo aggiuntivo peropcode o pertime_now.

Ilbudget interno instr_count addebita il tentativo come giàfa ilretryI/O esistente, limitando il lavoro perturno; non è il conteggio dei breakpoint o delle istruzioni completate mostrateall'utente. Il debug riconosce istruzionegiàiniziata,niente conteggi passaggi ripetuti. interpreter_debug_after, soloquandoStepèattivo, nonfermalostepfinchéilbusnonhaeseguitoilcommit. Pausaesplicita rimaneprioritaria,Stop/reset/unload cancellanobitmap. NessunmarcatoreTurnResultnuovo.

StessobudgetAPIHAL/bus, nessuna nuovaAPIoltreilpiano,stessaFrameRAM4Bstaticilinkcompatibile,nessunnuovotask/coda; prima60s fisici originali/due radioREADY. ConservareR1/R2,nientepromozionesenzabeneficio e funzionalitàverificate. Nonallargaresoglie.
