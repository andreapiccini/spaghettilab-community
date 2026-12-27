# Timer normale: attribuzione del picco e prova pronta

## Stato finale verificato

La variante sulla ricezione è installata,SDKconfermato: BIN `caff0e79`,boot662,
crash0,Standby,programma rimosso,16righeFREE,radioOFF. Gli8controlli fisici su
programma/sessione/debug/rollback e la guardia finale10s sono passati. Owner152
chiuso,USB libera,nessun comando in attesa. Il bloccoUSB intermedio è stato
risolto dal ricollegamento fisico;il firmware ritrovato era il fast-tail36441611.

**Risultato:** due finestre60s senza sonda,75910attese,extra medio7,692965µs,
max86µs,zeroanticipi o extra>100µs. Media leggermente migliore del riferimento
7,824120µs e progresso concorrente+8,2%circa. **Il picco85µs non è eliminato:**
86µs è sostanzialmente equivalente,non una riduzione dimostrata. La correzione
è conservata per il seguito della campagna;non è una promozioneV1/main/tag.

Non è un limite hardware fisso di85µs. Quel valore era il massimo di una singola
finestra senza sonda; le nuove sonde cambiano il carico e non ricostruiscono
retroattivamente quel campione. Nessuna soglia è stata allargata.

## Misure sulla scheda

Stessa fixture: programma con attese da1ms, programma concorrente di calcolo e
publish, due radioREADY. Nessun traffico dati radio/ADC concomitante. Clock del
programma letto prima di registrare la sonda. L'allarme interno precede di64µs
la scadenza, ma l'istruzione utente deve sempre attendere la scadenza reale.

| Sonda60s | Campioni | Media extraµs | Max extraµs | >100µs | Risultato del picco |
|---|---:|---:|---:|---:|---|
|v1,fase|34013|9,176286|113|6|IRQ−66µs;IRQ→ready173µs;ready→clock6µs|
|v2,uscita callback|34016|9,251235|130|7|IRQ−71µs;callback2µs;uscita→ready194µs;ready→clock5µs|
|v3,task interrotto|33960|9,264105|133|5|Runtime già in esecuzione all'IRQ;woken=false;IRQ→ready196µs|
|v4,prefisso|34998|9,052517|124|1|Accumulo su più passaggi,tabella sotto|

Zero anticipi,reset/crash,unmatched o extra>500µs in queste finestre. Ogni
conteggio/max della struct è confrontato con la fixture. La sonda non prova
prestazioni normali né assenza di preemption successiva. Il flag woken=false
non è un errore: al momento dell'IRQ Runtime era già il task corrente.

### Scomposizione del massimo v4

| Passaggio | Tempo trascorsoµs |
|---|---:|
|IRQ rispetto alla scadenza reale|−65|
|IRQ→ingresso del giro Runtime|22|
|Controllo di vitalità/heartbeat|22|
|Aggiornamento allarme|7|
|Calcolo prossima attesa|34|
|Ricezione completamenti|46|
|Dopo ricezione→programma pronto|52|
|Programma pronto→clock originale|6|
|Totale extra rispetto alla scadenza|124|

Sono intervalli trascorsi, comprensivi di cache,interrupt e preemption; non
misure CPU pure e non una prova che un mutex occupi da solo46µs. La callback di
notifica non domina il picco v2. Il controllo di vitalità Runtime è già atomico:
nessun motivo per eliminare il supervisore. La fase11 identifica una zona del
ciclo,non attribuisce da sola il ritardo a una funzione.

## Confronti senza sonda

Stesso programma,due radioREADY,nessun trafficoADC/radio concomitante;nessun
campione iniziale rimosso. Ogni riga è una prova fisica60s distinta.

| Variante | Campioni | Media extraµs | Maxµs | >100µs | Iterazioni programma concorrente |
|---|---:|---:|---:|---:|---:|
|Riferimento fast-tail36441611|35439|7,824120|85|0|2407697|
|R5:heartbeat/attesa/loop,1|37519|7,526240|94|0|2565998|
|R5:heartbeat/attesa/loop,2|37473|7,549462|96|0|2563546|
|R6:aggiunge checkpoint|36468|8,573791|118|8|2483223|
|R7:ricezione/eventi/loop,1|37948|7,712185|86|0|2605366|
|R7:ricezione/eventi/loop,2|37962|7,673753|81|0|2605973|

R6scartato. R5 è il confronto con media minima,ma non ha ridotto il picco.
R7mantiene massimi vicini al riferimento e lascia avanzare maggiormente il
programma concorrente. Non sono percentuali di CPU libera né una prova di
superiorità statistica del massimo. Nessuna finestra prova un limite assoluto
per ogni carico. Il totale di un'attesa1ms nel massimoR7 è1,086ms.

## Modifica conservata

Flag sperimentale `SBB_EXPERIMENT_RUNTIME_PREFIX_IRAM`,OFF per default e nelle
preset. Tre funzioni **identiche** vengono collocate nella RAM per il codice:
`hal_runtime_receive`, `hal_irq_take`, `context_task`.
Nessun servizio spostato o diradato,nessun controllo saltato,nessun nuovo dato
statico,task,stack o buffer. Ordine completamenti/timeout preservato. I rami
generali mantengono lock e chiamate originali;non è una garanzia cache-off-safe.
Gli altri gruppiR5/R6 sono esperimenti separati,non modifiche sommate.

Candidato locale finale: `work/timer-runtime-receive-iram-2026-12-26`.
BIN SHA256 `caff0e79f781598f6281aa531d8699018dbe19454bba172610544256f1855939`.
SDKinvariato rispetto al fast-tail36441611,sondeOFF;unica macro aggiuntiva il
collocamento. Immagine1442448B,DRAM statica invariata,IRAM immagine+512B. GruppoR2:
7392Bcodice+696Bliteral+44Bpadding=**8132B≤8192B**. Non confondere delta dell'intera
immagine e conteggio dei simboli selezionati:anche il resto del layout cambia.
AuditLED cache-safe passato. RAM dinamica e CPU libera per core non rimisurate.

Il beneficio è lieve su media e lavoro concorrente;il collocamento inRAM da
solo **non elimina il picco**. Le misure circoscrivono il tratto software dopo
l'IRQ,ma non separano ancora completamente cache,preemption e sezioni critiche.
Non attribuire tutti i46µs al mutex della coda né presentare85µs come limite
fisico del microcontrollore. La callback di notifica era2µs nella cattura v2.

## Verifiche e ripresa

8casi fisici passati:trasferimento parziale nello slot inattivo mentre il
programma avanza;nuova sessione non completa upload abbandonato;Hello annulla
ricezione senza deploy/Start;due snapshot obsoleti rifiutati;nuova sessione
rimuove pausa debug e conserva progresso;trap dopo1s ripristina programma
precedente;riconnessione a programma fermo non causa deploy/reset/Start.
Guardia10s finale:nessunfault,boot/crash/archivio invariati,programma vuoto,
radioOFF,16righeFREE. NessunJTAG dopo l'OTA confermata del candidato finale.
Non è una nuova qualifica completa delle radio o delle funzioni elettriche.

Prossimo passo,solo per ridurre ancora il picco:separare la preemption/sezione
critica dal costo cache nel prefisso già localizzato,prima di cambiare di nuovo
lo scheduling. Nessuna nuova lista di collaudi. I picchi durante scritture flash
restano distinti e aperti;queste finestre non li qualificano.

Prima di ripartire,aprire un nuovo owner USB esclusivo e verificare identità,
stato,righe,boot e archivio. Non riusare i risultati presenti né caricare la
cacheSDK senza controllarne manifest/flag. Il riferimento3ca è ancora congelato
in `work/timer-deadline-lead64-2026-12-25`;l'installer normale di ritorno già
preparato e non usato è `work/timer-normal-peak-stable-2026-12-26/install/`.
Gli script del candidato conservano artefatti/configurazione/overlay sorgenti e
le guardie di caricamento nella cartella locale indicata;SDK5.5.4 immutato.

Per una ricompilazione distinta usare la preset `timer-precision-candidate`,
abilitare esplicitamente `SBB_EXPERIMENT_VM_CODE_FAST_TAIL` e
`SBB_EXPERIMENT_RUNTIME_PREFIX_IRAM`,sondeOFF;il profiloSDK del confrontoB usa
`CONFIG_SPI_FLASH_AUTO_SUSPEND=y`,
`CONFIG_SPI_FLASH_AUTO_CHECK_SUSPEND_STATUS=y`,
`CONFIG_SPI_FLASH_SUSPEND_TSUS_VAL_US=50`. Non forzare chip o ridurre tSUS.
Confrontare configurazione e macro effettive con il manifest,non presumere
identico l'hash di una nuova build. Non è la presetV1 né una promozione del
profiloSDK sperimentaleB.

[Piano autorizzato prima del codice e revisioniR1–R7](../docs/architecture/PROPOSED_NORMAL_PEAK_TRACE_2026-12-26.md).
[Evidenze filtrate,hash dei raw e stato finale](evidence/2026-12-26-normal-peak/outcome.json).
Raw privati ed ELF restano immutati nei root locali. Nessuna nuovaCI dichiarata.
