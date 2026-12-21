# Finestra critica R2 — diagnosi fisica del 21 dicembre 2026

DEC-R2-CRITICAL-WINDOW-TRACE approvata con «approvo». Nuova sonda implementata,
**default OFF**; nessuna modifica della politica di scheduling. Richiede R2,
deadline_trace e syscall_context_trace. Una scheda B30962499065124, sola USB,
240 MHz, worker core0/4 KiB, esecutore core1, quantum16. Nessun peer/carico/matrice.

## Artefatti e verifiche

| Artefatto | SHA-256 | Uso |
|---|---|---|
| ON,1431456B | `56208880a7d73de113f6d2dd5371b8fff4a3d7a047ed1dfd85ad1ca08206345e` | Caricato e confermato SDK,boot275 |
| ELF ON | `a66051d06994782300feded886b19d8672cc66d0ab04ec55b7f387df3eab4968` | Lettura aggregata,nessun dump RAM |
| Nuova sonda OFF,1430176B | `044a4764846760e0a06be226ddc6a84c82151d06b032246869eff72d2f7f5359` | Compilato,nuovi simboli/hook assenti; non caricato |

Sorgente base eaea005 + modifiche diagnostiche registrate file per file nel
[candidate-build](candidate-build.json), non build del solo commit eaea005.
Comandi e audit SDK conservati; profilo Performance dei componenti progetto,
SDK protetto invariato. Incremento contro la sonda syscall precedente:
**256B statici,1280B testo,zero IRAM e zero crescita riserva DRAM alias**.
Frame esistenti entro+32B; tetti R2 rispettati. Quattro gruppi ASan/UBSan
(critical_window,deadline_syscall,interpreter,scheduler), due pthread nativi
(syscall_publication_threads,runtime_services_threads), due gruppi OFF passati.
Queste sono regressioni software,non prove di precisione fisica.

## Risultato della finestra completa

Una cattura diagnostica18s del pacchetto di banco con pubblicazioni aggiuntive;
1250 campioni validi e ordinati,nessun anticipo. Con sonda ON:1/1000,4/200,2/50
oltre+1ms nei percorsi1/10/100ms. Non confrontare queste latenze con sonda OFF.

La finestra peggiore conservata con identità propria ha **929µs** fra scadenza
e hook della prima istruzione:225µs fino a Ready,704µs dopo Ready.

| Attribuzione nella stessa finestra | Durata | Relazione |
|---|---:|---|
| Fase device_registry |122µs|Fasi disgiunte |
| Fase deadline_checkpoint |807µs|Fasi disgiunte; totale929µs |
| Altro contesto PT2,un frammento |526µs|Contenuto nelle fasi |
| Tre syscall |396µs|Contenute nel frammento, tutte dopo Ready |
| Massima syscall:publish,PT2,PC226 |289µs|Contenuta nei396µs |

Non sommare fasi,frammenti e syscall. Sono durate di parete,che possono includere
attesa/preemption e strumentazione: non sono CPU esclusiva e non dimostrano che
un singolo lock consumi quei tempi. Il lock massimo796µs appartiene a un'altra
scadenza e non viene usato come causa di questa finestra. PC226 corrisponde alla
pubblicazione nel callback100ms del pacchetto noto di prova (mappa conservata).

[Readout aggregato](aggregate-readout.json),[decodifica](analysis-capture1.json),
[controller e risultati](diagnostic-trace/result.json). Dopo Delete,l'epoch
corrente è2,il record epoch1 è **ritirato per il programma corrente** ma resta
associato all'artefatto di banco originario. Nessuna associazione a un nuovo utente.

## Contratto diagnostico

Runtime è unico proprietario. Record corrente104B,stato32B,pubblico120B:256B
complessivi. Nessun heap,task,coda,lock,log o nuovo lavoro IRQ. Lettura aggregata
solo dopo Stop/Delete e Idle con entrambi i core temporaneamente fermati/resi
operativi; nessun breakpoint,chiamata firmware o dump. Non leggere il record
volatile come snapshot coerente mentre Runtime lo scrive.

L'intervallo osservato è deadline→Ready→resume. Clip al confine della scadenza,
wrap32bit ammesso solo per intervalli inferiori a2^31µs.14bin di fase uint16,
con saturazione esplicita; fase5 attualmente non usata. Frammenti/syscall hanno
massimi,inizio/fine e identità PT/servizio/PC,senza contenuto utente. Contatori
saturano;flags8/16 segnalano attribuzione limitata/invalida. Cancel e cambio
programma non producono una falsa ripresa. Versione1;ID32bit per attesa più epoch
Scheduler,non identità globale o hash artefatto. Il record completato peggiore
viene sostituito al primo campione di un nuovo epoch,anche se più breve.

Il decoder [decode_critical_window_trace.py](../../decode_critical_window_trace.py)
verifica versione,limiti e sovrapposizioni; eseguito sul readout reale e con
versione/intervallo malformati rifiutati. Non accede al dispositivo.
Costi clock:[dettaglio](clock-overhead.md). L'hook resume precede chiusura/copia
sonda e opcode effettivo: non promette la precisione del programma senza sonda.

Worker:watermark3188B liberi,Runtime13256B dopo questo carico; memoria di avvio
interna libera14147B/blocco7680B. Sono snapshot aggregati,non minimi garantiti
per ogni programma. Task4456B+coda1224B+timer248B entro12KiB.

## Esito e stato finale

Diagnosi utile: altro frammento con syscall contribuisce al ritardo misurato.
Il confronto Q8 già previsto dal piano R2 è stato quindi eseguito separatamente,
[ma ha mostrato una regressione periodica](../2026-12-21-r2-quantum8/README.md).
Nessuna nuova politica adottata,nessuna garanzia generale1ms/100µs/10µs.

Riferimento esatto25d53 ricaricato,confermato SDK **boot278**,60s senza riavvii,
CPU aggregata media30,0323% (non misura per-core),funzionali10s e Stop/Delete,
INFO,16righe isolate. Archivio conservato. [Prove finali](final-reference/).
Sessione44 completata,porta USB chiusa. Nessun main/tag o criterio originale
chiuso;49righe fisiche ePRG-01 restano aperti,nessuna nuova CI attestata.
