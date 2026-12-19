# Core 1: registro vuoto, beneficio insufficiente

Prova fisica del 19 dicembre 2026 sulla scheda B, UID30962499065124: USB singola, nessun peer CAN, nessun applicativo, 240MHz. Piano [AUTO_CORE1_REGISTRY_IDLE](../docs/architecture/AUTO_CORE1_REGISTRY_IDLE_2026-12-19.md), source b9cb185; immagine ON667eef060ee754654446c2baa430102411e3d78f7eea0c400a1c2942eb0f25b7, 1447760 byte. Due segmenti da60s nello stesso binario e boot; tutte le altre sonde restano attive. Il campo storico JSON `snapshot` indica la guardia Registry, non il tentativo Flow precedente.

| Misura | Percorso originale | Guardia registro vuoto | Differenza |
|---|---:|---:|---:|
| Core0 occupato |46,2753%|46,2444%|−0,0309 punti|
| Core1 occupato |37,0953%|36,2317%|−0,8636 punti|
| Media dei due core |41,6853%|41,2380%|−0,4473 punti|
| Giri Runtime/s campionati |501,20|772,34|+54,1%|
| Registro prima+dopo, tempo lordo/giro |248,95µs|43,69µs|−205,26µs|
| Attesa coda, tempo lordo medio |1239,79µs|847,10µs|−392,69µs|

**Scartata**: non raggiunge il filtro fissato prima della prova (oltre1punto Core1 e almeno0,5punti medi, con limite di peggioramento Core0). Nessuna soglia modificata dopo il risultato. Sono stati osservati93760 passaggi rapidi; testimoni F08E29/30, tabella32 livelli ripristinata. Idle/16righe isolate, controlli del segmento superati. L’attesa richiesta rimane1000µs. I tempi delle fasi includono attese/interruzioni: non sono quote CPU esclusive e non vanno sommati come percentuali CPU. Il lavoro per giro diminuisce molto, ma aumentano i giri; la causa temporale precisa resta da verificare.

Nessuna nuova RAM produttiva;24byte solo selettore del banco, RegistryState15888byte invariato. Frame delle funzioni esistenti invariati; extra annidato massimo64byte. Nessuna modifica alle frequenze richieste, capacità, deadline, protezioni o servizi. Regressioni nuove predisposte per questa variante **non applicate né eseguite** dopo il mancato beneficio. I5gruppi host Flow/update/entry/remote/registry, normali e ASan/UBSan, sono passati come diagnosi di correttezza dopo il timeout OTA; non sono evidenza delle prestazioni sulla scheda.

Il primo controllo è fallito prima del flash. Dopo recupero USB, un trasferimento ha ricevuto ACK per tutti2828blocchi ma nessuna risposta finale entro30s, mentre arrivavano pong: immagine attiva non attestata da quel tentativo. Una nuova sola lettura ha trovato Idle/righe isolate. Nel tentativo successivo il banco ha ritrasmesso al massimo due volte lo stesso comando finale, identico ID/corpo e scadenza complessiva: la deduplicazione COM-04 evita una seconda esecuzione. OTA77,43s e conferma avvio osservata; questa modifica riguarda solo il controller di prova, non la CLI o il firmware produttivo. Non dichiarare risolto il problema USB né attribuirgli una causa certa.

Dopo il confronto il riferimento diagnostico ONf504 è stato ripristinato con conferma avvio. Il codice della variante Registry è tornato alla versione precedente; F08E rimane riservato nella documentazione storica. Prodotto ordinario OFF2716e7eaff649078942ad70e2d4db136a10b6d8b2827846b06001958d3cb315e ripristinato con OTA83,41s e conferma avvio osservata: Idle,16righe isolate, sonde temporanee OFF. Collegamento esclusivo del banco chiuso regolarmente e porta libera. Non è stato ripetuto un benchmark60s dopo questo ripristino: nessuna nuova modifica funzionale è mantenuta; il59% nello stato iniziale dopo avvio non è una media stabilizzata. Il precedente41,9677% aggregato OFF resta una misura storica del relativo segmento. [Ripristino finale](evidence/2026-12-19-core1-registry-idle-rejected/final-off-restoration.json). Nessun nuovo readback SDK o slot/seq attestato. Nessun ticket originale chiuso e nessuna ottimizzazione Core1 selezionata.

[Confronto](evidence/2026-12-19-core1-registry-idle-rejected/comparison.json) · [Audit](evidence/2026-12-19-core1-registry-idle-rejected/comm-audit.json) · [Ripristino diagnostico](evidence/2026-12-19-core1-registry-idle-rejected/bench-state.json).

Passo successivo: indagare la relazione fra attesa richiesta, risvegli e giri al secondo prima di altri interventi sui singoli servizi. Non introdurre rallentamenti o modifiche ai risvegli senza un piano che preservi deadline e completamenti. Valutare sulla scheda,60s per segmento; regressioni dopo beneficio. I task160MHz/clock adattivo restano rinviati.
