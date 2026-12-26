# Timer da 1 ms: consolidamento e obiettivo aggiuntivo 1,1 ms

**Obiettivo aggiuntivo non raggiunto:** il firmware consolidato misura 1,037254 ms
medi e 1,322 ms massimi, con 35341 attese in 60 s. Il 94,73% rimane entro 1,1 ms;
1863 misure (5,27%) superano quel limite. Nessuna supera 1,5 ms e nessun anticipo
è osservato. Sono misure di questo carico, non un worst-case garantito.
La checklist USB/rete storica 20/20 sul `0626` rimane distinta: il nuovo limite 100 µs
è una richiesta successiva e non viene dichiarato superato.

## Firmware e cambi conservati

BIN `1bb48e23120b4997ae1c690010c32193dded9381853c33236155f1db71694e81`,
1.0.0, ESP-IDF 5.5.4, CPU 240 MHz, Flash/PSRAM 80 MHz, medesima configurazione SDK,
protezioni, capacità, stack e buffer. Due token epoch atomici (bus e sessione Flow)
evitano il mutex per leggere soltanto il numero di generazione. Due riepiloghi
privati autorevoli consentono di saltare la gestione manuale delle righe e la
riconfigurazione soltanto quando realmente inattive. Se esiste lavoro, resta
l'intero percorso precedente. Costo linker **24 byte statici interni**, nessuna
nuova allocazione PSRAM, task o coda; nessuna IRAM aggiuntiva.

Gli indici, il polling per istruzione e gli ulteriori spostamenti IRAM sono
**scartati e OFF**; i loro sorgenti/configurazioni sperimentali sono conservati
nelle evidenze, non nel profilo corrente. Non sono state cambiate frequenze,
soglie o timeout per ottenere un PASS.

## Confronto normale, stessa fixture

| Variante | Misure | Extra medio (µs) | Extra massimo (µs) | Oltre 100 µs | Decisione |
|---|---:|---:|---:|---:|---|
| Riferimento `0626` |33183|47,802|930|3753 (11,31%)|confronto|
| Bus epoch isolato |32186|48,905|631|3104|non scelto isolato|
| Poll dopo ogni istruzione |31477|47,998|1432|3188|scartato|
| Epoch bus + quiet ProgramManager |34080|40,741|311|1820|parte del consolidamento|
| Anche epoch Flow `899f` |35291|36,817|287|1745|miglior screening leggero|
| Indice PSRAM |34534|47,267|303|3064|scartato|
| Indice DRAM |33998|43,238|285|2823|scartato|
| Pubblicazione IRAM estesa |36003|41,032|174|1473|inammissibile: oltre 8 KiB|
| Helper IRAM ridotti |36061|39,420|281|1403|scartato|
| Helper IRAM + indice DRAM |35809|40,408|201|1572|scartato|
| **Consolidato `1bb4`, conferma** |**35341**|**37,254**|**322**|**1863**|**conservato**|

Per avere il tempo totale aggiungere 1000 µs. Media confermata ridotta del 22,1%
rispetto al riferimento, nessun incremento RAM oltre 24 B. Il programma aritmetico
concorrente compie 2450187 giri contro 2292713 nella finestra
comparabile (6,87% in più); non è
una misura della CPU libera per core. Non sommare miglioramenti fra prove né
presentare un singolo massimo come garanzia. Numero di occorrenze esatte del
massimo non registrato: non dire che 322 µs sia accaduto una volta sola.

La fixture usa `time_now+1000 → wait_until → time_now`, con un secondo PT che
calcola e pubblica ogni 1000 iterazioni, una sola scheda USB e Wi-Fi e BLE READY.
Nessun traffico GATT/TCP o ADC nella finestra temporale. Scheduler log WARN durante
la misura, INFO ripristinato dopo. I nuovi contatori locali contano oltre 100/500/800/
1000 µs: la fixture statistica è modificata rispetto alle 66253 misure storiche;
per questo è stato eseguito un nuovo riferimento, non mescolate le due serie.

## Causa residua misurata

Nei casi correlati l'interrupt hardware arriva puntuale (con il lead di 32 µs già
esistente). Le prime contese nei getter sono state eliminate dal percorso di
lettura. La sonda corretta sul solo Runtime rileva un massimo lock di 29 µs in una finestra,
ma un altro programma trattiene l'esecutore nella syscall publish: 242 µs annidati
in 311 µs di frammento, nello stesso evento. Una sonda successiva separa 319 µs di
publish in [121,27,101,13,7,32,18,0] µs: preparazione, attesa, corpo, callback, forward,
wake, ritorno. Sono tempi trascorsi **strumentati**, includono l'osservatore e non
si sommano ai tempi del frammento che li contiene. Non sono i tempi normali.

Le sonde iniziali dei lock erano filtrate per Core 1, non per task: non attribuire
automaticamente un blocco al Runtime dalla sola fase o coincidenza temporale.
La versione corretta usa il proprietario Runtime già registrato e il flag 16
per indicare un IRQ sullo stesso task; i dati vecchi restano Core 1-wide.
Il publish è una causa residua osservata, non la spiegazione dimostrata di
ogni 1863 campioni oltre 100 µs. Nessuna garanzia di latenza per carichi arbitrari,
32 scadenze simultanee o periferiche non provate.

## Controlli di consolidamento

20 casi fisici su manual rows, cancellazione/ripristino di sessione, breakpoint,
step, watchpoint con cattura, upload parziale, rollback di programma e riconnessione
senza Start: passati sull'immagine `1bb4`. Con entrambe le radio READY: tre acquisizioni ADC1 da
15000 campioni/10 kHz e tre catture digitali da 150000 campioni/1 MHz, senza riduzione
di capacità/frequenza; leggere gli esiti definitivi nel manifesto.
Queste sono verifiche di percorso/dati/capacità, non accuratezza elettrica senza
strumenti. Nessun nuovo crash o variazione dell'archivio diagnostico durante i
controlli completati.

Host: 10/11 gruppi selezionati passano; firmware_usb riproduce gli stessi 7 fallimenti
anche nel riferimento `18926dd` con lo stesso profilo R2. Non sono nuovi fallimenti
attribuibili alla patch e non vengono rinominati PASS; la compatibilità del test
con R2 è da chiarire (il drive non avanza Service, osservazione non spiegazione
provata di tutti i sette). I 3 gruppi nativi concorrenti (Flow, bus/log, programmi) passano. OTA finale
in uscita completata e SDK confermato, guardia di 10 s PASS: boot 561/crash 0, slot FF,
16 righe isolate, radio OFF, log INFO e porta chiusa; archivio invariato.
[Riepilogo finale](evidence/2026-12-25-timer-100us-followup/final-board-state.json).
Nessuna nuova qualifica di un'ora, CI o tag dichiarati da questa sessione.

## Budget IRAM: errore corretto e guardia futura

La variante estesa d916 era già caricata quando è emerso che il controllo
iniziale sommava soltanto i corpi: 8036 B + 568 B letterali = 8604 B prima del padding,
oltre 8192. Non adottata indipendentemente dal risultato. La selezione ridotta
rispetta7515 B come limite conservativo, ma non migliora abbastanza da conservarla.
Il consolidato torna al gruppo22 simboli originale:5599 B codice+460 B letterali,
con upperbound6659 B comprensivo di padding conservativo.

Prima di futuri cambi di collocazione usare `tools/check_r2_iram.py` conELF,map e
frammenti effettivi. La guardia è verificata sui tre artefatti reali: riferimento
PASS, variante fuori budget FAIL, ridotta PASS. Non alzare il limite per farla passare.
Una collocazione in IRAM non rende da sola il codice utilizzabile daISR o durante
cache OFF. [Contratti da preservare](../docs/architecture/NONBLOCKING_EPOCHS_AND_MANAGER_QUIET.md).

## Ripresa

Resta **aperto soltanto il nuovo obiettivo100 µs per il carico definito**, senza
aggiungere altre condizioni alla checklist 20 righe. Il prossimo intervento deve
ridurre il costo dei servizi sincroni o proporre una continuazione esplicitamente
compatibile con ordine,commit,debug,cancellazioni e consegna: non saltare notifiche,
non dichiarare successo anticipato e non differire silenziosamente pubblicazioni
per mascherare il timer. Sono ipotesi da dimostrare, non funzionalità già implementate.
CAN e misure elettriche su due schede restano in pausa; nessuna nuova provaCAN.

Evidenze normalizzate in [manifesto e confronto](evidence/2026-12-25-timer-100us-followup/comparison.json).
Nessun binario,ELF,credenziale o loggrezzo caricato; sorgenti,hash,fixture e piani
consentono una ricompilazione, che non eredita automaticamente la misura fisica.


Esempio audit da `firmware/`, con ambienteESP-IDF attivo e `SBB_BUILD_DIR`
impostata alla propria cartella di build:

```sh
python3 tools/check_r2_iram.py --elf "$SBB_BUILD_DIR/backbone.elf" \
  --map "$SBB_BUILD_DIR/backbone.map" \
  --fragment platform/esp32s3/r2_wake_cluster_extended.lf
```

Aggiungere tutti gli ulteriori frammenti di collocazione effettivamente attivi.
Un FAIL per paddingrichiede analisi esatta del layout, non l'aumento automatico del
cap. Gli archivi fuori budget non sono candidati da caricare.
