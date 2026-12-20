# DEC-VM-TIMED-WAKE-20261220 — proposta da approvare

**Stato: approvata dall’utente il20dicembre2026 («ok prova!»), R1 provata e
NON PROMOSSA.** L’esperimento è conservato come patch, codice ordinario
ripristinato. La richiesta successiva «proviamo a risolvere prima e poi se mai
la tolleranza» mantiene±1000µs invariato.

R1:100/100valori ordinati,1oltrelimite,max1005µs; prima16/max1551µs.
Calcolo utile37839,57 contro69703,20iter/s sul riferimentoOFF ripristinato:
−45,71%, finestre brevi su boot diversi.11gruppi mirati passati, nessuna nuova
RAM statica, testo+1372B; stack entro incremento64B confrontato con i percorsi
equivalenti. Il primo checker dei frame confrontava erroneamente80B assoluti
del nuovo ingresso col limite incrementale64B: ingresso legacy già80B, delta0.
Non è stata cambiata la soglia per accettare un aumento oltre il budget.
Riferimento25d53 ripristinato/confermato,60s e programma/cleanup passati,boot182.
[Prove, patch e limiti](../../tools/evidence/2026-12-20-vm-timed-r1/README.md).

## Requisito e dati reali

VM-07/2 richiede la sequenza del contatore ogni100ms, entro±1ms, mentre un secondo
protothread esegue un ciclo infinito. Stessa scheda B,240MHz, SDKDebugOg protetto,
sondeOFF, stesso codice funzionale e identico pacchetto. Fase ricavata dai locali
VM sospesi prima della finestra, non dalla prima pubblicazione osservata.

| Immagine | Valori previsti/osservati | Fuori±1000µs | Errore massimo |
|---|---:|---:|---:|
| Performance25d53db1 |100/100, ordinati|16|1551µs|
| RiferimentoSDKdefault489db567 |100/100, ordinati|51|1976µs|

Sono finestre brevi su boot differenti, non una dimostrazione di worst-case o
un’attribuzione causale esclusiva al compilatore. Entrambe non superano il
criterio: non basta togliere Performance. Nessun dato perso nelle finestre.
[Evidenze](../../tools/evidence/2026-12-20-v1-timing-screen/README.md).

## Comportamento attuale e ipotesi

`scheduler_round` rivaluta le attese all’inizio e poi visita i contesti pronti.
Un contesto può eseguire fino a1000istruzioni prima della restituzione. Se una
scadenza arriva durante quel turno, il protothread temporizzato può dover
aspettare anche il passaggio successivo attraverso la manutenzione Runtime.
Questa è una spiegazione compatibile con codice e misure, non una prova che
ogni ritardo provenga esclusivamente da quel percorso.

Riferimenti: VM-03,VM-07,SCH-01/02/04,DBG-01/03; D10,D11,D12,D85/D86.
[VM originale](reference/08_interno/interno_1_vm.md),
[scheduler originale](reference/08_interno/interno_2_scheduler.md),
[backlog originale](reference/12_backlog/backlog_e3_interprete_scheduler.md).
D11 oggi prescrive solo round-robin in v1: il trattamento dei timer scaduti
proposto sotto è una revisione esplicita, non un’ottimizzazione invisibile.

## Modifica proposta

1. Mantenere `interpreter_run_turn` e il percorso senza limite temporale per
   tutti i chiamanti esistenti. Aggiungere un ingresso Runtime-only
   `interpreter_run_turn_until(pt, stop_us, result)` con scadenza assoluta64bit.
   La nuova funzione può restituire READY prima delle1000istruzioni, soltanto
   tra istruzioni complete; PC,pila,locali e risultati già prodotti restano
   coerenti. Nessuna interruzione a metàSYSCALL o accesso hardware. La funzione
   originale non introduce letture dell’orologio a ogni istruzione.
2. Scheduler determina una scadenza solo quando esiste un altro contesto
   temporizzato in attesa di un’ora (`WAIT_TIME`) e ancora da servire nel giro.
   Se non esiste, usa il percorso originale. La VM limitata ricontrolla l’ora
   tra istruzioni. Separare esplicitamente «nessuna scadenza» da un valore64bit
   valido: non usareUINT64_MAX come sentinella che rompa il wrap-around.
3. Rivalutare i timer tra i turni e permettere a un timer appena scaduto di
   essere servito nello stesso giro. Tra timer scaduti usare ordine circolare;
   dopo di essi continuare con gli altri pronti. Questo cambia l’ordine relativo
   rispetto al round-robin puro, senza introdurre priorità configurabili.
4. Garantire al massimo un turno per contesto per giro con maschere locali
   limitate a32bit. Un contesto già servito che usa `wait_us(0)` non monopolizza
   il giro e non impone una scadenza già scaduta agli altri. Contesti in pausa
   debug non impongono limiti che impediscano agli altri di avanzare.
5. Conservare comandi ai confini dei turni, epoch,Stop/Pause/configurazione,
   run-guard e distacco delle righe; ricontrollare le inibizioni prima di ogni
   nuovo turno. Un ritorno anticipato senza istruzioni non costituisce da solo
   progresso per confermare un trial e non genera uno Step/StoppedAt fittizio.
   Le attese di topic/operazioni, token, timeout e cleanup restano nei percorsi
   originali; nessun risultato è consumato da una semplice query temporale.

## Perimetro e invarianti

File previsti: `app/interpreter/include/interpreter.h`, `interpreter.c`,
`turn_loop.inc`; `app/scheduler/scheduler.c`; test interpreter/scheduler/debug
pertinenti. Nuovi documenti normativi e note di decisione solo dopo approvazione.
Nessun cambiamento a reference/,ISA,SBBP,Flow,CAN,impostazioni o partizioni.

D10 resta un massimo di1000istruzioni, non un obbligo di consumarle tutte quando
scade un altro timer. Il percorso legacy continua a soddisfare il test delle
1000istruzioni. D12 resta10ms. Nessuna modifica a clock240MHz, core/priorità,
numero di contesti, stack allocati, buffer, capacità, Power10Hz/refresh,
watchdog,IRQ,DMA o protezioni. L’attesaR2 fino a2ms con tutti i servizi inattivi
rimane invariata; il caso fallito ha invece due protothread attivi.

Budget: zero nuovaRAM statica/heap/task/code; fino a64byte aggiuntivi di frame
nelle funzioni coinvolte e fino a8KiB di testo rispetto alla candidata, sempre
entro lo slot esistente. Verificare dai comandi reali e dagli ELF; un superamento
richiede revisione del piano. Le maschere sono locali al giro e non persistenti.

## Compatibilità e costi da verificare

I pacchetti esistenti restano caricabili senza migrazione. Cambiano le occasioni
in cui il codice cede e l’ordine relativo dei contesti temporizzati: applicazioni
che usano dati globali condivisi possono osservare interleaving diversi. Non
promettere identico ordine temporale mentre si corregge la risposta ai timer.
Le operazioni complete e le protezioni restano indivisibili nei loro confini.

Leggere l’orologio tra istruzioni può diminuire il lavoro utile al secondo quando
coesistono timer e calcolo continuo. Misurare e riportare questo costo, senza
nasconderlo dietro una percentualeCPU più bassa. A riposo o senza timer pendenti
resta il percorso originale. Nessuna promessa di eventiVM a pochi microsecondi
né di±1ms universale con qualsiasi servizio o carico: il requisito di banco va
provato e le latenze dei singoli servizi/periferiche rimangono da qualificare.

## Alternative considerate

- Ridurre globalmente il numero di istruzioni o rallentare i timer: escluso,
  cambia capacità o il requisito invece di rispettarlo.
- Solo rivalutare i timer tra i turni: meno costo, ma un turno non limitato può
  ancora oltrepassare la scadenza; non fornisce il confine proposto.
- RTOS task aggiuntivi, nuovi interrupt o spostamenti di core: esclusi da questo
  piano per impatto e risorse maggiori.
- Accettare un requisito temporale diverso: decisione distinta dell’utente;
  non è ciò che questa proposta implementa.

## Prove e scelta

Prima prova della candidata: controlli mirati interpreter/scheduler/debug e
protezioneSDK/IRAM/immagine, poi lo stesso programma reale100valori/10s sulla
scheda senza uscite attive. Fase indipendente, tutti i valori e limite±1000µs
invariati. Confrontare anche il lavoro utile del programma di calcolo e il
comportamento idle. Non abilitare sonde o cambiare configurazione nello stesso
confronto senza dichiararlo.

Casi di regressione: limite1000legacy; scadenza già raggiunta senza istruzioni;
cessione prima dell’opcode successivo senza PC/pila alterati; wrap32/64bit;
timer scaduto durante un altro turno,32contesti,zero contesti; fairness senza
timer; `wait_us(0)` senza starvation; Step/Pause/Stop e snapshot; attese reali,
risultati/timeout/cancellazioni e sessioni vecchie; trial e riconfigurazione.
Modellare l’avanzamento del tempo nei fixture, senza stimare laCPU MCU sulPC.

Se c’è beneficio fisico e nessuna regressione, completare suite normali e
ASan/UBSan, native nei due profili, quattro buildSDK, risorse,OTA/rollback,
stabilità e CI della nuova sorgente prima della promozione. Ogni hash ha esiti
propri; i dati della candidata25d53 non si trasferiscono automaticamente.
Se il criterio non passa o compaiono regressioni, conservare tutto e ripristinare
25d53 come candidata precedente (con VM-07 ancora aperto), senza allargare soglie.
Non creare il tag stabile per la sola approvazione del piano.

## Richiesta di approvazione

Approva esclusivamente la revisione Runtime descritta e i relativi collaudi.
Non approva altre ottimizzazioni, tag con criteri aperti, clock adattivo,
applicativi suCore0, MCP o modifiche hardware. Senza conferma esplicita il
codice di scheduler/interprete resta invariato; sono ammessi i collaudi
indipendenti e il ripristino della candidata precedente.
