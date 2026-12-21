# DEC-R2-PUBLISH-COST-TRACE-20261221 — approvato

## Requisito e motivo

TIM-01/TIM-02 rimangono aperti. Il confronto fisico della continuazione prioritaria
approvata non soddisfa entrambi i percorsi temporali:

| Variante | Singolo1ms oltre+1ms / maxextra | Concorrente oltre+1ms (1/10/100ms) | VM07originale oltre±1ms / maxerrore |
|---|---|---|---|
| Q8continuazione |0/1000 /977µs|5/1000,8/200,0/50|30/600 /1299µs |
| Q16continuazione |1/1000 /1644µs|4/1000,4/200,0/50|0/600 /698µs |

Nessun anticipo o evento perso nelle catture; entrambe le varianti escluse,
non adottate. Non cambiare tolleranze o programmi per promuoverle. La precedente
finestra critica mostrava526µs in un altro frammento,396µs in syscall annidate,
massima publish289µs. **Non prova che tutti gli outlier nuovi abbiano tale causa.**

Il sorgente publish esegue controllo proprietario,acquisizione lock bus,aggiornamento
valori/scansione fino256iscrizioni,copie e filtri,callback/observer,hook remoti e
risvegli. La tabella fredda è inPSRAM. Nessuno di questi costi è stato separato
fisicamente: non attribuire adesso289µs alla sola CPU,PSRAM o attesa del mutex.
Prima di spostare servizi o cambiare il modello sincrono,misurare le parti.

## Piano: sola diagnosi, nessuna nuova politica

Nuovo flag sperimentale/defaultOFF richiede R2,sonda syscall e finestra critica.
Durante una syscall publish0x0400 Runtime già osservata,distinguere:

1. Ingresso,controlli del pacchetto/proprietario e preparazione argomenti.
2. Intervallo prima/dopo acquisizione del lock bus (comprende eventuale preemption,
   non è una misura esclusiva della sospensione sul mutex).
3. Corpo sotto lock:validazione,aggiornamento,filtri/copie/scansioni.
4. Percorso dopo unlock e callback/observer di sistema.
5. Hook remoti/CAN.
6. Risvegli e log di overflow.
7. Ritorno al servizio/dispatcher. Ottavo bin riservato,versionato.

Bin disgiunti all'interno della stessa pubblicazione; clip alla stessa finestra
PT0deadline→Ready→primaistruzione. Restano sottoinsiemi dei tempi syscall/fasi
esistenti: NON sommarli ai loro contenitori. Memorizzare la pubblicazione più
lunga sovrapposta alla **stessa finestra peggiore conservata**,non il massimo di
un'altra cattura. Se quella finestra non contiene publish,marcare assente.

Record versionato con waitID,epoch,PT,PC,serviceID,inizio/fine,bin uint16 saturanti,
flag/countinvalid/cancel. Nessun valore del topic,buffer utente o programma letto.
Cambio programma/gate,cancel e wrap<2^31µs seguono il contratto della finestra;
record ritirati mai attribuiti a un nuovo programma. Saturazione/record parziali
espliciti,nessuna attribuzione completa inventata.

Solo Runtime scrive la misura. Gli hook inInternalBus possono essere chiamati da
Core0: prima di leggere/scrivere lo stato diagnostico verificare il **task Runtime
corrente**,non soltanto il numero di core o un flag globale di syscall attiva.
HALESP usa il ricevitore Runtime già registrato; backend nativo verifica identità
thread eSIM il contesto deterministico. Pubblicazioni da altri task/ISR ignorate.
Questa nuova query di proprietà e gli hook sono contratti condivisi:richiedono
conferma prima del codice. Nessun contatore non atomico scritto daCore0.

## File, budget, compatibilità

HALplatform_services:query diagnostica di proprietà Runtime e hook di fase;
backendESP/SIM/native;platform critical_window/syscall trace;svc_bus e
internal_bus/publish_at. Nuovi test mirati e decoder,documenti/ticket aggiornati.
Nessun nuovo task,core,priorità,coda,heap,lock o lavoro ISR. Nessuna modifica di
ordine/contenuti/errori di publish,completamenti,permessi,subscription/filter,
registrazione,CAN o guardie. Nessuna riscrittura di InternalBus/VM/Scheduler.

Massimo **192B statici aggiuntivi** oltre la finestra256B,frame esistenti≤+32B,
testo≤4KiB,IRAM invariata,entro i tettiR2 complessivi4KiBstatici/12KiBheap/
64KiBtesto/4KiBIRAM/app1536KiB. Riutilizzare timestamp ingresso/uscita syscall;
al massimo8 nuove letture clock per publish osservata. Dichiarare esattamente
costi/clock effettivi dopo l'implementazione. Non dedurre tempi senza sonda da
quelliON. Nessun clock,watchdog,timeout,stack o buffer ridotto.

## Verifiche e ripristino

- Casi:correlazione alla stessa finestra,clip,bin/saturazione,cancel/epoch/assenza
  publish; errori owner/topic; callback che pubblica annidata deve essere marcata
  senza corrompere il record (ignorare la nested e contare il suo tempo nella
  callback esterna,non riavviare la misura). Nessuna somma doppia.
- Due publisher nativi concorrenti:Runtime osservato eworker escluso,nessun dato
  scritto dal thread sbagliato; regressioni bus/VM/Scheduler pertinenti.
- SDKON/OFF,audit192B/stack/IRAM/configurazione. FlagOFF elimina gli hook.
- Una cattura MCU diagnostica18s del pacchetto noto concorrente,non una promessa
  di precisione. Rileggere solo aggregati inIdle,senza dump RAM/flash o funzioni
  firmware chiamate dal debugger. Identificare immagine e stato prima della prova.
- Dopo attribuzione,proporre la correzione concreta. Nessuna autorizzazione qui
  ad asincronia,spostamento suCore0,nuovo indice/cache/sincronizzazione o cambio
  di capacità/semantica. Se resta non attribuito,dirlo e conservare la prova.
- Ripristino25d53esatto,confermaSDK,60s+funzionali/StopDelete/INFO/righeisolate,
  archivio invariato eUSBchiusa. Nessun main/tag o criteriooriginale chiuso.

Alternativa:ulteriori cambi di quantum senza attribuzione,già insufficienti;
profilo hardware esterno richiede strumenti/contratti diversi. Il piano sceglie
la diagnosi locale riproducibile e non implementa preventivamente una soluzione.

**Approvazione esplicita21dicembre2026:** «si prosegui». Implementazione solo
diagnostica nel perimetro descritto; nessuna correzione funzionale approvata qui.

## Esito21dicembre

Implementata/defaultOFF e provata. Nel worstid202 non compare publish;non è
possibile quantificare le fasi in questa cattura. Acquisizione rm.lock1001µs
correlata alla stessa finestra1511µs. [Prove e limiti](../../tools/evidence/2026-12-21-r2-publish-cost/README.md).
Riferimento25d53/SDKboot292,60s+funzionali passati,USBchiusa. Nessuna correzione
funzionale adottata. Nuova sonda lock-owner solo proposta,non approvata.
