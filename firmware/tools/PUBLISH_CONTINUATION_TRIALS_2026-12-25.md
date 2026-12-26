# Timer 1 ms — cinque prove mirate su publish

**Nessuna variante adottata. Obiettivo extra sotto 100 µs ancora aperto.**
Cinque versioni caricate sulla scheda e misurate per 60 secondi ciascuna non
migliorano insieme media e frequenza degli sforamenti del riferimento `1bb4`.
I sorgenti sperimentali sono ripristinati; le patch rimangono nelle evidenze.
Il ripristino fisico e lo stato conclusivo sono attestati separatamente nel
manifesto finale, non dedotti da questa pagina.

## Banco e criterio

Una sola scheda collegata via USB, senza strumenti, periferiche o altre schede.
CPU 240 MHz, Flash/PSRAM 80 MHz, SDK/protezioni invariati. Wi-Fi e Bluetooth READY,
nessun traffico radio o ADC durante queste finestre. Stessa fixture pubblica:
un PT misura `time_now+1000 → wait_until → time_now`, un altro calcola e pubblica
ogni 1000 iterazioni. MCU misura 60 s; guardia host 62 s. Scheduler WARN solo
nella misura, tutti i livelli INFO ripristinati dopo; Stop/Delete e radio OFF.
Non sono misure di CPU libera per core, accuratezza elettrica, stabilità di
un'ora o worst case per ogni programma. Nessun debugger/JTAG usato nella sessione.

L'utente approva la separazione commit/consegna, passaggi brevi e riduzione delle
contese, mantenendo tutte le funzionalità. Il [piano](../docs/architecture/PROPOSED_VM_PUBLISH_CONTINUATION_2026-12-25.md)
registra contratti, memoria, varianti e annullamento prima di ogni implementazione.
Il criterio nuovo non viene allargato: tutti i campioni entro +100 µs. Non basta
un massimo più basso in una finestra se media e frequenza peggiorano.

## Risultati fisici

Extra da aggiungere ai 1000 µs richiesti. Ogni riga è una finestra autonoma;
non sommare miglioramenti né trattare questi massimi come garanzie.

| Variante | Attese | Extra medio µs | Extra max µs | Oltre 100 µs | RAM interna in più |
|---|---:|---:|---:|---:|---:|
| Riferimento fresco `1bb4` |35325|37,277|353|1813 (5,13%)|0 B|
| R1: commit, poi consegna |34330|44,131|289|2061 (6,00%)|520 B|
| R2: R1 + presenza iscrizioni |35235|37,727|243|2131 (6,05%)|552 B|
| R3: sola presenza iscrizioni |35254|42,931|286|3402 (9,65%)|32 B|
| R4: sola dichiarazione memorizzata |34805|40,947|285|2664 (7,65%)|8 B|
| R5: le due scorciatoie leggere |34223|43,139|284|2760 (8,06%)|40 B|

Zero anticipi, extra oltre 500/800/1000 µs o attese già scadute prima della syscall
in tutte queste finestre. Nessun nuovo crash/reset durante le misure; archivio
diagnostico invariato e pulizia completata. Nessun campione rimosso per migliorare
l'esito. Il 94,87% del riferimento fresco è entro 1,1 ms; non il 100%.

## Che cosa è stato provato

R1 conserva sotto il mutex originale commit, filtri, eventi, timestamp e ordine
dei destinatari. Un descrittore privato conserva gli snapshot per eseguire le
callback successivamente, nello stesso Runtime. Il PT cede il turno e non passa
all'istruzione successiva finché la consegna non è completa. Niente successo
anticipato o perdita volontaria di notifiche; un solo descrittore, gli altri
publisher cedono con il percorso retry. Stop/reset/unload drenano il lavoro
commesso. Il costo del turno aggiuntivo non produce il beneficio cercato.

R2/R3 mantengono una bitmap conservativa: un bit zero prova l'assenza di
iscrizioni e permette di saltare la scansione dei 256 posti. Un bit uno esegue
il ciclo originale. Unsubscribe può lasciare soltanto falsi positivi, mai
notifiche mancanti; il ritiro del programma ricostruisce la bitmap. Nessun
beneficio temporale netto dimostrato sul carico provato.

R4 riusa una sola prova positiva esatta `(capitolo, segnale)` relativa alla
tabella immutabile del pacchetto; ogni cambio/init/load/unload/reset invalida
la prova. Il bus controlla comunque il proprietario effettivo a ogni commit;
il mapping delle istanze driver resta eseguito. R5 combina soltanto questa
prova con la bitmap, senza consegna differita. Anche queste versioni sono scartate.

## Verifiche proporzionate e limiti

Tutte le build SDK completate, configurazione SDK identica al riferimento,
nessuna nuova IRAM, nessun task/coda/heap aggiunto. Layout LED/ISR controllato
prima dei caricamenti; OTA e conferma SDK osservate per ogni candidato.
I test logici mirati bus passano; R1/R2 includono commit unico, snapshot e drain;
R4/R5 includono separazione dei capitoli, argomento oltre 16 bit, nuova ownership
alla stessa chiave e invalidazione al load fallito. Due errori iniziali nel
banco host sono registrati nelle evidenze: assert 32 bit applicata all'host a
64 bit e hook non registrato nel nuovo test. Corretto il banco, non aumentati
limiti sul micro. Questi controlli non sono le misure di latenza.

Le varianti restano **screening scartati**, senza una nuova campagna completa di
regressione, ora di qualifica o CI dichiarata. Non sono soluzioni da riattivare
come prodotto sulla base delle sole patch. La qualifica USB/rete storica 20/20
resta distinta; CAN/misure elettriche su due schede restano in pausa.

## Conclusione tecnica e prossima indagine

Questi dati non dimostrano che differire la sola coda di publish elimini i picchi:
non ha ridotto la frequenza degli extra oltre 100 µs. Neppure le due scorciatoie
isolate o combinate giustificano una modifica permanente. I massimi inferiori
in singole finestre non provano un nuovo limite massimo.

La sonda storica aveva osservato attese dentro publish, ma non attribuiva ogni
campione oltre 100 µs a quella sola causa. Il passo successivo utile è correlare
anche gli sforamenti frequenti con fase/PC e distinguere lavoro effettivo,
preemption, contese e accessi a memoria. Solo con questa attribuzione valutare
una continuazione più profonda o il trasferimento del lavoro al worker Core 0:
richiedono contratti completi di ordine, backpressure, Stop/unload/epoch e consegna.
**Nessun trasferimento al worker o nuovo contratto di produzione implementato.**

[Evidenze, hash e patch delle cinque prove](evidence/2026-12-25-publish-continuation/comparison.json).

## Stato finale verificato

Ripristinato BIN1bb4 via OTA, conferma SDK osservata; guardia10s passata.
Boot568,crash0,archivio invariato,programma assente/slotFF,16righe
isolate,radioOFF,tutti i logINFO. Sessione139 terminata dopo14comandi,porta chiusa.
Tutti gli hash sorgenti compilati del riferimento corrispondono nuovamente
al checkout. [Manifesto finale](evidence/2026-12-25-publish-continuation/manifest.json).
