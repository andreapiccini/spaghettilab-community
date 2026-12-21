# R2 — confronto 8/16 istruzioni, Q8 non adottato

21 dicembre2026. L'alternativa8istruzioni è autorizzata esplicitamente nel piano
R2 originale ([provenienza](authorization.md)). Non è stata modificata la politica
Scheduler; cambiato solo il parametro privato del confronto. Default sorgente16.

Una scheda B30962499065124,USB sola,240MHz,worker core0/4KiB,esecutore core1,
Performance progetto/SDK protetto. Nuove sonde syscall e finestra compilate OFF;
vecchia deadline_trace compilata ma gate OFF durante le prove prestazionali.
Nessun peer/carico/matrice; nessuna precisione elettrica attestata.

Q8:`dbe92182123453443d31e5179d86ad480b85122b48d67bf2eb5ed6e16732d6e7`,
1429216B,SDKconfermato boot276. Build/comandi/hash sorgenti e audit conservati.
Nessun cambiamento C fra Q16 osservatore e Q8,solo flag. Nuovi simboli assenti,
risorse entro tettiR2 e SDKconfig protetta invariata;4gruppi ASan/UBSan mirati
(debug_control,entry,interpreter,scheduler) passati. Queste prove host non attestano
i tempi MCU. Nessun watermark fisico specifico Q8 rilevato: non trasferire quello
della sonda precedente come misura di questo artefatto. Variante comunque esclusa.

## Ripresa relativa: miglioramento nello screening di 60s

30s singolo1ms+calcolo,30s tre callback1/10/100ms+calcolo; stessi pacchetti e
criteri del Q16 core0 già misurato e riusato come autorizzato.

| Prova | Q16 precedente | Q8 |
|---|---:|---:|
| Singolo1ms mediana/max extra |206,5/637µs|196/475µs |
| Concorrente1ms max extra / oltre+1ms |1271µs /1su1000|555µs /0su1000 |
| Concorrente10ms oltre+1ms |0su200|0su200,max653µs |
| Concorrente100ms oltre+1ms |0su50|0su50,max494µs |
| Calcolo singolo,iterazioni/s |30713,9134|30942,2940 |

Nessun anticipo,evento mancante o fuori ordine. Sono singoli screening,non una
significatività statistica della differenza di throughput né uso CPU per core.
32contesti fisici eseguiti10s,Pause/lettura di tutti/progresso e Stop/Delete
verificati; minimo incremento11020. Lifecycle e integrità rispettati.

## Evento periodico originale: regressione dimostrata

Per beneficio preliminare è stato eseguito anche VM07 originale:pubblicazione
ogni100ms più calcolo,600eventi in60s,±1000µs. Fase indipendente ricavata da
contatore/scadenza del programma di prova in pausa,non dal primo evento ricevuto.
Stesso pacchetto,controllo Q16 esatto ricaricato e confermatoSDK boot277.

| Variante | Eventi ordinati | Fuori±1000µs | Max errore |
|---|---:|---:|---:|
| Q8 |600/600|**432/600**|**2479µs** |
| Q16 controllo esatto |600/600|**0/600**|**684µs** |

[Q8 fallito](vm07/result.json),[Q16 passato](q16-control/vm07.json).
Nessun evento perso o duplicato; nessun riavvio,fault o modifica delle soglie.
Non eliminare il fallimento dal rapporto né cambiare fase/tolleranza per promuoverlo.

Nel pacchetto noto, dopo wait_until seguono JMP,LOAD,PUSH,ADD,DUP,STORE,PUSH,SWAP,
poi publish alla **nona istruzione**. Q8 termina prima; Scheduler attuale consuma
urgent_mask al primo frammento e la continuazione perde precedenza. Q16 include
publish e supera il controllo. È un problema di continuazione del turno,non una
perdita del timer o una prova che basti riprendere velocemente la prima istruzione.
Non attribuire ogniµs a questa causa senza ulteriore strumentazione: il controllo
fisico e l'ordine degli opcode dimostrano la regressione pertinente da preservare.

## Decisione

**Q8 escluso,nessuna adozione.** Q16 conserva un outlier relativo e non è una
soluzione completa. Nuova [proposta di continuazione prioritaria](../../../docs/architecture/PROPOSED_R2_DEADLINE_CONTINUATION_2026-12-21.md)
preparata ma non implementata: richiede conferma esplicita per la nuova durata
dello stato di scheduling,non coperta dal confronto8/16 originario.

Riferimento prodotto25d53 esatto ripristinato/confermatoSDK boot278,60s+funzionali
passati,programma fermo/righeisolate,USBchiusa:[prove](../2026-12-21-r2-critical-window/final-reference/).
CacheSDK condivisa conserva Q8 sperimentale,**non flasharla come produzione**;
riconfigurare e usare artefatti/hash espliciti. Nessun main/tag/criterio chiuso.
