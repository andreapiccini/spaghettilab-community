# DEC-R2-INSTRUCTION-BOUNDARY-RETEST-20261225

Perimetro timing autorizzato: prima picchi100us, poi media10us; prove60s.
La sonda cambi task identifica il massimo249us nel Runtime senza alcun cambio
di task o vTaskSwitchContext fra IRQ e lettura. Non esclude interrupt/cachemiss.
Milestone: pubblicazione ritorna+229us, frammento termina+250us; READY+274us.

Prova: sul riferimento post-SVC0778 abilitare la variante esistente
SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT. Dopo una istruzione completa, se
IRQ pending, conservarePC/stack/contatoreD10 e cedere al checkpoint; mai
interrompere una syscall o ripeterla. Riarmare il successore prima del
frammento ordinario come già implementato. Stesso totaleD10, fairness
(almeno una istruzione), errori/debug/permessi e completamenti.

Non nuovo timer/task/API/heap; nessun limite/frequenza/soglia cambiati.
Macro già sperimentata22dicembre, qui confronto distinto con abbinamento
orologi corretto e poll post-SVC; non si ricicla il vecchio PASS.
ControllareSDKidentico e dati/IRAM; limite cumulativo8192B inclletterali
e padding. Se compilazione eccede cap non caricare. Le sonde tutteOFF.
Rischi: costo polling/riarmo e minore throughput; scartare senza beneficio
complessivo. Un minuto fisico stessoasset/radioREADY, statistiche complete.
Solo dopo beneficio, regressioni scheduler/VM/debug/lifecycle pertinenti.
Ripristino riferimento congelato28669 o0778 viaOTA normale e confermaSDK.
QuestaOTA è anche ripristino watchdog dopo il precedente debugger.
