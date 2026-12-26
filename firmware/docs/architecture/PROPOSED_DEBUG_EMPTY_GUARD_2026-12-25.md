# DEC-DEBUG-EMPTY-GUARD-20261225

Piano prima delcodice,autorizzazione timing. SondaLIGHT45/665sforamenti
conIRQdurantedebug; a riposo watch_round acquisiscerilascia8mutex per
verificare8slotdisabilitati. VecchioesperimentoA include ancheIO/remote,
qui isolareSOLTANTOdebug per attribuzione e rischio ridotti.

Nuovo DEBUG_EMPTY_GUARDdefaultOFF abilita SOLO gli stessi rami esistentiA
in debug_control.c/watchpoints.c.4Batomicomask8slot(+paddingverificato).
Tutti i controlli di epoch/disconnect/program/VM e claimed/trigger/reply/
notices/allocated/snapshot restano prima delreturnidle;condizionevuoto
uguale a quella usata per attesaidle2ms. Watchattivi conservano frequenza,
capacità8,eventqueue,budget8hit e tutte azioni/trigger/catture.

Maschera setrelease PRIMA delcutbus sottoWatchmutex: un evento postcut
non può bypassare ilnuovowatch. Rimuovebit sottolock,producer verifica
record/token/epoch protetti;ultimo remove drena solo vecchiehitinvalidated.
Nessun servizio attivo disabilitato o diradato. RamiA IO/remote restanoOFF.

Filerelativi,CMake;0nuovoheap/task/IRAM,≤16Bstaticiinclallineamento.
60soriginalefixture e radioREADY,SDK/protezioni invariati. Dopo beneficio
regressioni debug/watchpoint/capture/generation/sessione anchefisiche,
primaadozione;cap8192inclliteralipadding noncambia.
RipristinoflagOFF eimmaginecongelata,nessuna ISA/protocollo/migrazione.
