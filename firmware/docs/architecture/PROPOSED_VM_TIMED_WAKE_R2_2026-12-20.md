# DEC-VM-TIMED-WAKE-R2-20261220 — controllo dell’ora adattato alla distanza

**APPROVATA il20dicembre2026 («ok procedi»), provata e NON PROMOSSA.**
Limite±1000µs invariato. Candidata cef2f3da:100/100 entro1ms,max954µs; nella
finestra successiva dello stesso programma600/600ordinati,9oltre,max1308µs.
Calcolo utile56192,18contro69703,20iter/s del riferimentoOFF:−19,38%.
11gruppi normali+11sanitizzati passati,statica0B,text+1516B,frame entro budget.
Codice ordinario ripristinato; ripristino fisico e prova timer-only documentati
nelle [evidenze](../../tools/evidence/2026-12-20-vm-timed-r2/README.md).
Una prova bytecode separata indica che negli eventi peggiori gran parte del
ritardo precede il primo time_now; non distingue ancora dispatch/guardie,
manutenzione,lock o IRQ e non è il programma originale di accettazione.

## Motivo e prove

La [R1 approvata](PROPOSED_VM_TIMED_WAKE_2026-12-20.md) riduce i ritardi ma non
passa:16→1eventi fuori limite su100,max1551→1005µs. Controllare l’ora a ogni
istruzione con un altro timer pendente costa molto:69703,20→37839,57iter/s
(−45,71%) nel calcolo reale con osservazione100ms, entrambiOFF,240MHz.
Finestre brevi su boot diversi: non sono garanzie di worst-case né una prova
che tutto il costo dipenda esclusivamente dalla lettura dell’orologio.
La R1 è stata rimossa dal codice ordinario e il riferimento25d53 ripristinato.
[Evidenze](../../tools/evidence/2026-12-20-vm-timed-r1/README.md).

L’utente conferma di tentare la correzione prima di valutare tolleranze:
nessun allargamento di1ms è autorizzato o previsto.

## Secondo tentativo concreto

Reimpiegare i contratti R1: ingresso Runtime-only temporizzato, timer scaduti
prima degli altri pronti, ordine circolare nei gruppi, massimo un turno per
contesto/giro. Conservare guardie, epoch, debug, comandi e attese originali.

Nel solo percorso temporizzato:

1. Leggere subito l’ora prima della prima istruzione; se scaduto, READY con
   zero istruzioni, nessun progresso né evento debug fittizio.
2. Quando mancano più di256µs, leggere l’ora ogni8istruzioni complete.
3. Appena una lettura trova al massimo256µs residui, leggere l’ora prima di
   ogni istruzione fino alla fine del turno. I256µs non anticipano né ritardano
   il timer: stabiliscono soltanto quando infittire il controllo.
4. Alla scadenza osservata, cedere prima dell’istruzione successiva; preservare
   il massimo1000 e i confini atomici di SYSCALL/opcode. Il percorso legacy
   senza timer non acquista controlli dell’ora per istruzione.

Differenza esplicita rispetto a R1: lontano dalla scadenza possono passare fino
a8istruzioni fra letture. Un’istruzione/servizio lento può ancora oltrepassare
la scadenza; anche R1 non interrompe un servizio a metà.256µs non è una prova
della durata massima di8istruzioni arbitrarie. Nessuna garanzia microsecondo o
nuova precisione universale per programmi/periferiche/carichi non qualificati.
La prova invariata sul programma originale decide se il tentativo basta.

## Perimetro e risorse

VM-03,VM-07,SCH-01/02/04,DBG-01/03,D10,D11,D12,D85/D86; stessi riferimenti
originali immutabili del pianoR1. File: interpreter.h,interpreter.c,turn_loop.inc,
scheduler.c, test interpreter/scheduler/debug e documenti correnti.

Nuove variabili solo automatiche; zero nuovaRAM statica/heap/task/code; fino a
64B aggiuntivi per frame coinvolto, confrontando i nuovi ingressi temporizzati
con quelli legacy equivalenti; fino a8KiB di testo rispetto a25d53.
Budget invariati dalla R1, non sommati fra tentativi. Nessuna nuova priorità,
IRQ, timer hardware, risorsaDMA, clock/core, stack allocato o variazione SDK.
Power10Hz/refresh, protezioni, capacità, ISA, Flow e persistenza invariati.
Cambiano cessioni e interleaving rispetto al round-robin puro, come in R1;
non promettere l’identico ordine delle applicazioni con globali condivisi.

## Prove e decisione

Controlli mirati di R1 più confini8istruzioni/256µs, transizione al controllo
fitto, zero-op/debug, wrap32/64,1000legacy,32contesti,wait0,Stop/Pause/epoch e
attese con token. Poi buildSDK/IRAM/config/budget e prova fisica originale
100eventi/10s±1000µs. Non modificare la fase indipendente o scartare outlier.

Se passa: finestra60s/600eventi senza riavvio del programma, stesso limite,
misura del lavoro utile con stesso pacchetto e sondeOFF, idle e integrità.
Riutilizzare il riferimento se il banco resta identico, indicando boot e
finestra; un confronto numerico breve non qualifica tutte le funzioni.
Riportare il costo prima della scelta definitiva, senza nasconderlo dietroCPU.
Un beneficio non equivale a conformità; un’altra finestra verde non cancella
fallimenti della stessa variante.

Se non passa o regredisce: preservare tentativo e ripristinare25d53; non cambiare
soglie o ricercare un campione fortunato. Prima di ulteriori cambi fuori piano,
misurare dove resta il ritardo (dispatch, manutenzione, lock o servizio), senza
attribuirlo automaticamente all’interprete o all’ottimizzazione precedente.
Dopo beneficio fisico e scelta: suite complete normali/sanitizzate/native,
quattroSDK, risorse,OTA/rollback/stabilità e CI della sorgente effettiva.
Vecchi hash non qualificano il nuovo prodotto, nessun tag automatico.

Alternative: conservare R1 e accettarne il costo (non scelta); tolleranza più
larga (rinviata dall’utente); modifiche RTOS/priorità/IRQ o spostamenti di core
(esclusi da questa proposta). Questo consenso non autorizza tali alternative.
