# DEC-R2-FIRST-RESUME-DISPATCH-20261222

Piano registrato prima del codice22dicembre. Autorizzazione: delega timing esplicita
ribadita dall’utente assente; preservare funzioni,capacità e protezioni. DefaultOFF.

## Perché una politica completa,non sommare benefici presunti

SCH-01/02/04,VM-03/07,D10/D11/D12/D85; scheduler modello/giro/attese e RuntimeR2.
First-step1+15 in due passaggi fissi è fallito fisicamente; reentry migliora il
primo screening1ms ma10ms mantiene uno sforamento; post-wake da solo sul controllo
reentry peggiora1ms0→2/1000,max927→1291µs. Nessuna adozione dei tentativi falliti.
Le prove individuano due percorsi: una nuova attesa dello stessoPT esclusa da
served e un PT giàReady che aspetta un altro blocco diVM647µs. Il secondo è
osservato dentro scheduler_round,quindi il percorso prioritario deve essere
raggiunto dopo wake_waits. Non basta correggere un percorso lasciando nell’altro
l’esecuzione di una continuazione prima della prima ripresa di chi è scaduto.

## Contratto nuovo,locale a Runtime

Nuovo flag SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH. RichiedeR2/Q16,reentryON e
post-wakeON; oldfirst-step/continuation/safepoints e indicebusOFF nel confronto.
Resta un singolo esecutore Runtime/core1,workertelemetria e task invariati.

Nel checkpoint urgente usare una sola selezione a priorità di prima ripresa:
1. Prima scegliere perEDF/rotazione un PT con NUOVA attesa scaduta: cancellare
   il suo bit urgente PRIMA di eseguire una istruzione. Consumare un credito di
   prima ripresa,inizialmente count<=32. Solo il percorso wake_waits può inserirlo
   di nuovo per un’altra attesa scaduta; non basta restareReady per calcolo.
2. Se non ci sono prime riprese ammissibili,o i crediti sono finiti,scegliere
   perEDF/rotazione una continuazione locale che ha eseguito il primo passo:
   al massimo le altre15istruzioni dello stesso frammento. Togliere quel credito
   prima dell’esecuzione; un turno ancoraReady non si reinserisce da solo.
3. Dopo ogni frammento ricontrollare le attese. Una nuova scadenza,inclusa quella
   di un PT già servito,precede le continuazioni non ancora iniziate.

Bitmap locale delle continuazioni,nessuna copiaPC/stack/programma. Massimo count
prime riprese e al massimo altrettante continuazioni: loop<=2*count e istruzioni
<=count*(1+15),come il precedente massimo32*16. Un frammento ordinario16 resta
alla fine,con la stessa preferenza/rotazione. Nessun servizio o acquisizione viene
saltato o rallentato per scelta di frequenza. D10logico1000 resta cumulativo.

Drain comandi,epoch,Safety/isolamento/configurazione/worker/debug prima di OGNI
frammento. Stop/Swap/pausa ritirano le continuazioni;Yield/Wait/trap/debug/D10
non ottengono credito supplementare. L’ammissione delle nuove scadenze è limitata,
quindi nessuna ricorsione o attesa attiva,anche con wait0 ripetuti.

## Impatti,limiti e alternative

Solo dispatcherScheduler,CMake e test. Nessuna API pubblica,ISA,syscall,ISR,
priorità,task,coda,persistenza o migrazione. RAMstatica/heap/IRAM0; massimo+32B
frame/catena e2KiBtesto controf099,da misurare. Una syscall GIÀ iniziata rimane
cooperativa: questa politica elimina la precedenza delle continuazioni tra i
frammenti ma non interrompe la syscall o garantisce10/100µs. L’ordine interno di
ogniPT resta invariato; cambia l’interleaving già cooperativo,come approvato.

Alternativa della doppia fase fissa è insufficiente: una nuova attesa scaduta
emersa nella seconda fase deve poter ottenere la prima ripresa senza attendere
il prossimo giro. Non adottare solo perché migliora rispetto al tentativo fallito:
confrontare anche il miglior controllo precedente72f007.

## Prove e ripristino

Host solo regressioni: tutti i primi passi prima dei callback,nuovo wait dello
stessoPT,Stop/pausa/epoch tra le fasi,D10/Yield/debug,32contesti,progresso ordinario,
post-wake e entry/health. SDKON,oggettoOFF,risorse/config/IRAM/frame. Poi un upload,
60s stessiasset/USBTrueTrue/gateOFF controf099 e confronto secondario72f007.
Se beneficio: VM07originale600/60s e32contesti. Nessuna qualifica worstcase da uno
screening e nessuna tolleranza più larga. Se peggiora,flagOFF e prove conservate.
Alla fine ripristinare25d53esatto/confermaSDK,nessun main/tag o criteriooriginale chiuso.

## Esito preliminare

Due screening60s: tutti i concorrenti1/10/100ms entro+1ms,ma un singolo assoluto a+1093µs nella ripetizione. VM07originale600/600,max883µs;32/32avanzano;risorse passate. Miglioramento sostenuto dei concorrenti,non soluzione completa o adozione prodotto. [Prove](../../tools/evidence/2026-12-22-r2-first-resume/README.md).
