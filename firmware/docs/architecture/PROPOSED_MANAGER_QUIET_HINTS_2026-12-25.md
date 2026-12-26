# DEC-MANAGER-QUIET-HINTS — piano prima del codice

TIM-01/TIM-02, PRG-03/04, TOP-02, comandi manuali Flow. Delega timing esplicita
del21dicembre ancora valida; una sola schedaUSB, CAN in pausa, nessuna nuova
funzione o modifica dei criteri della checklist20/20.

Seconda sonda1f2798 su epoch-snapshot senza instruction polling:30090wait,
extra medio74,939µs/max399µs,0anticipi. Caso peggiore correlato: IRQ−16µs,
IRQ→READY325µs, READY→resume15µs, faseIRQ10/ProgramManager. Il più lungo
hal_lock della finestra è806µs nel program_manual_round (caller4203affe),
ma appartiene a un'altra scadenza: non sommare806al worst né attribuirglielo.
Prova concreta di attesa su manager.lock e ipotesi ragionevole sul percorso
ProgramManager; la diagnostica non è una misura dei tempi normali.

## Modifica

Due hint atomici interni32bit (massimo16B dati statici complessivi compresi
allineamenti, oltre agli8B della prova epoch). Restano autorevoli sotto
manager.lock: manuale è quieto solo con stageIDLE,nessuna riga posseduta,
nessun cancel e nessun requestid; riconfigurazione è quieta solo inCONFIG_IDLE.
Pubblicazione release prima di OGNI unlock nei rispettivi file; init prima
dei contesti, manual_release pubblica anche quando chiamato sotto lock altrui.
Il Runtime legge acquire e salta il giro soltanto se il risultato è quieto.
Se non quieto, segue integralmente il vecchio percorso bloccante e tutti
controlli, invalidazioni di sessione, cancellazioni, readback e timeout.
Nessun dato della macchina a stati viene letto fuori dal mutex.

La produzione di lavoro avviene sotto lo stesso lock, conserva il comando/
risveglio esistente e pubblica il hint prima di rilasciare. Un controllo quieto
concorrente precedente alla pubblicazione può rinviare al prossimo risveglio,
come un giro concluso prima dell'arrivo; non perde o conferma alcuna richiesta.
Non dirada servizi attivi, non usa una cache a tempo e non usa try-lock che
potrebbe rinviare indefinitamente una riconfigurazione già in corso.

Files: program_manager/manual_rows.c e reconfigure.c, stato statico privato,
nessuna nuova API/formato/task/coda. Bus epoch-snapshot resta nel candidato;
instruction IRQ polling tornaOFF (scartato). Nessun cambiamento ai clock,
protezioni, frequenze, stack, buffer o tempi di isolamento.

## Prova e ripristino

Verificare tutti i writer/uscite e budget compilato, build normale senzaobserver,
60s fisici stessa fixture/radioREADY/calcolo: media,max,count100/500/800/1000,
anticipi e avanzamento concorrente. Beneficio prima delle regressioni mirate.
Se utile, prove fisiche manual rows/cancellazione sessione e configurazione,
VM/debug/swap e recorder; non chiudere altri criteri dalla sola misura.
Se non utile o regressivo: conservare patch/dati, ripristinare file e binario
06263594 congelato. Nessun allargamento di soglie né promozione anticipata.
Ogni futuro writer deve pubblicare prima di sbloccare: documentare il contratto
accanto ai due helper; nuove macchine a stati richiedono revisione architettura.

## Esito consolidato della sessione25dicembre

Conservato nel bundle finale1bb4. Manual/debug/sessioni20casi fisici passati e3ADC+3digitali con due radio passati. Nessun servizio attivo saltato; rispettare helper di pubblicazione prima degli unlock.
