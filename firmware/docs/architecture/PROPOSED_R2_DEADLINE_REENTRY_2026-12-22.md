# DEC-R2-DEADLINE-REENTRY-20261222

Piano registrato prima del codice22dicembre, autorizzato dalla delega timing
ribadita dall’utente: «sarò via quindi hai sempre il mio permesso per risolvere».
Esperimento defaultOFF, nessuna adozione o precisione garantita.

## Motivazione e contratto

SCH-01/02/04,VM-03/07,D10/D11/D12/D85; scheduler modello/giro/attese,
RuntimeR2 e TIMING_CONSOLIDATION. First-step1+15 provato e scartato: singolo
max648→1099µs,concorrente1ms1059→1292µs e1→2oltre+1ms/1000;compute−3,39%.
Cattura diagnostica separata18s:wait557/epoch5,deadline→Ready450µs,
Ready→ripresa1210µs; alcune fasi di manutenzione e altri frammenti nel mezzo.
Questo da solo non attribuisce ogni microsecondo alla nuova ipotesi.

Ispezione del codice: served esclude un PT per l’intero gruppo, anche se il PT
ha concluso quella attesa, impostato una nuova attesa e quest’ultima è già
scaduta. wake_waits pubblica una nuova urgenza, ma il predicato served la esclude.
Il lavoro ordinario preferisce inoltre contesti non ancora serviti. Un timer
nuovo può dunque restare pronto fino al checkpoint successivo oltre manutenzione.

Sotto SBB_EXPERIMENT_R2_DEADLINE_REENTRY togliere il solo filtro served dalla
selezione urgente. Cancellare il bit urgent PRIMA del turno rimane obbligatorio:
solo una nuova scadenza finita, effettivamente trascorsa e osservata dal percorso
wake_waits, può reinserirlo. Un contesto ancora Ready per calcolo non si reinserisce.
Mantenere EDF,rotazione tra pari,drain comandi,epoch,Safety/righe/debug e limite
count<=32 turni urgenti da16istruzioni, più un frammento ordinario come prima.
served resta per la preferenza equa ordinaria. Non aumentare istruzioni o turni.

La distinzione tra programma e singola attesa è già nello stato VM esistente:
non aggiungere generazioni o copie del contesto. Le scadenze degli altri PT già
scadute sono anteriori al nuovo wait e mantengono precedenza EDF; nessun servizio
è saltato. A gruppo esaurito eventuale urgenza resta pending per il prossimo
checkpoint; non promette limite hard real time o tutte le latenze eliminate.

## Impatto e verifica

Solo predicato nel dispatcher scheduler.c,flagCMake e regressione che richiede
il secondo risveglio dello stesso PT prima di altra manutenzione. RichiedeR2/Q16,
first-step/continuation/safepoints OFF. IndicebusOFF,finalizer1ON,osservatori come
controllo1faafe/boot318. Nessuna API,ISA,syscall,task,ISR,priorità,memoria persistente,
RAMstatica/heap/IRAM nuova; budgettesto<=1KiB/frame<=16B contro controllo reale.

Testhost sono regressioni: ripetizione solo a nuovo wait,limite count,Stop/pausa/
epoch e progresso ordinario; servizi/debug/programma come richiesto. SDK ON/OFF
oggetti e audit,poi un caricamento e confrontoMCU60s con stessi asset/controlli.
First-step rimaneOFF; non sommare modifiche non migliorative. Se beneficio,
VM07originale600/60s e32contesti. Se regressione,escludere e conservare prove.
Prima di altro OTA dopo la breve lettura diagnostica, reset normale controllato
conUSB mantenuta e10s salutari. Ripristino25d53esatto/confermaSDK alla fine;
nessun main/tag,nuova tolleranza o chiusura di criteri originali.

## Esito e limite

Screen60s:concorrente1ms1→0/1000oltre+1ms,max1059→927µs;10ms2→1/200,max1071µs ancora oltre1ms. VM07originale600/600,max972µs;32/32contesti avanzano. Nessuna adozione prodotto o soluzione completa. [Prove](../../tools/evidence/2026-12-22-r2-reentry/README.md).
