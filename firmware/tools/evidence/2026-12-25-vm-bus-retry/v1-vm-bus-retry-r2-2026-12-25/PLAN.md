# DEC-VM-BUS-RETRY — revisione locale R2 nello stesso piano approvato

Il primo prototipo fisico1a6b ha media60,387µs/max716,0oltre1ms: media peggiore delnormale41,397µs,non adottato. Il controllo di bitmap dopo ogni opcode introduce lavoro/pressione registri anche fuori dallepubblicazioni.

R2 mantiene identico contrattoHAL/bus, bitmap4B, lifecycle edebug; usa un marcatore privato di ritorno della syscall per il soloBUSY. Il turnloop lo verifica solo nelcaseOP_SYSCALL e lo converte immediatamente inTURN_READY. Non è un valorepubblico né passa alloScheduler,nonèISA/protocollo/persistenza. Tutti gli altriopcode evitano il controllo. Nessunnuovostato/coda/budget/protezione,stessipermessi e timestampalcommit,stesso testfisico60s. Nessuna nuova autorizzazione architetturale necessaria: è dettaglio locale dell'esito di turno giàapprovato. Restano vincoli/limiti delpianoapprovato. R1eproveconservati.
