> **Rettifica23dicembre2026:** `TOPIC_MEMORY_USED` è il massimo fra occupazione heap interno e PSRAM. Nel fallimento simultaneo95,65562% il log3331 riporta `arg1=0`: è **RAM interna**, non PSRAM. La precedente attribuzione e la stima13,43KiB PSRAM sotto sono errate e conservate come cronologia. Con pool interno239911B il deficit nominale per la sola soglia è circa1573B, senza margine di carico. Il recupero recorder resta valido, ma non risolve da solo questo limite. Nessuna qualifica radio simultanea da quei risultati.

# DEC-RECORDER-NIBBLE-STORAGE-20261223

Stato: proposta da confermare, non implementata.

## Problema misurato

Dopo lo spostamento delle tabelle approvato, Wi-Fi e Bluetooth raggiungono entrambi LISTENING. La PSRAM arriva però al95,65562%, oltre D59=95%: la prova si ferma correttamente, senza reset. Su un pool di2097132byte servono circa13749byte (13,43KiB) soltanto per rientrare nella soglia. Restano da verificare scambio dati e margine sotto carico.

## Modifica proposta

Mantenere gli stessi43690record, al massimo16segnali, timestamp a32bit e valore a32bit. Conservare l'indice del segnale in4bit anziché8bit.

Una sola allocazione privata contiene due zone:

-43690×8byte per timestamp e valore;
-ceil(43690/2)byte per gli indici, due per byte.

Totale371365byte contro393210attuali: **21845byte (21,33KiB) recuperabili**. Il formato verso Flow resta esattamente12byte per record, con identificativo del segnale a16bit e i due byte riservati a zero. Non cambia alcun formato persistente.

Il publisher conserva il lock esistente e aggiorna solo i quattro bit dello slot interessato, preservando quelli del record vicino. La tabella dei16segnali resta immutabile fino a un nuovo Start riuscito che svuota il ring. Stop, Start fallito e cambio programma non devono riassegnarla. Start resta vietato durante il download. Il downloader ricostruisce i record anche ai confini dei pacchetti da512byte e al riavvolgimento del ring.

Nuovo flag sperimentale disattivato per default, dipendente da RECORDER_INDEX_STORAGE. La variante attuale da9byte resta disponibile per confronto e ripristino. Nessuna modifica SDK, task, lock, capacità o precisione. File: recorder.c, CMakeLists.txt e test_recorder.c.

## Rischi e verifiche

L'aggiornamento dei quattro bit e la seconda zona aggiungono accessi alla cache e istruzioni. Misurare CPU e timer; non dichiarare gratuito il costo. Un errore di mascheratura potrebbe alterare il record vicino. Non comprimere timestamp o valore per ottenere il risultato.

Prima dell'adozione:

- regressioni sui16identificativi di rete alti, ring completo e riavvolgimento, cursori, download spezzato, riavvio e Start fallito;
- recorder e acquisizioni fisiche;
- timer da1ms per60secondi e misure di memoria;
- radio insieme per60secondi, poi dati TCP/Bluetooth autenticati e acquisizioni concorrenti.

Fermare la prova se D59 supera95%, oppure emergono errori o reset. Non allargare le soglie né ridurre le capacità. Il guadagno stimato porterebbe il profilo attuale a circa94,61%, ma lascerebbe solo circa8KiB prima della soglia: **non garantisce margine per i carichi o le periferiche future**. Va misurata anche la RAM interna durante il lavoro reale.

## Ripristino e approvazione

Flag disattivato e immagine ae01 congelata, tramite normale OTA e protezioni SDK. Radio spente al ripristino. Nessuna eFuse, cancellazione, chiave, release, main o tag coinvolti.

Serve conferma del piano prima del codice perché cambia la rappresentazione e la proprietà delle due zone del recorder condivise fra publisher e downloader. Se non basta, presentare un nuovo bilancio; non iterare tagliando capacità.

## Approvazione

Il23dicembre2026 Andrea risponde «approvo» al piano esplicito. Autorizzata implementazione sperimentale e prove indicate, mantenendo capacità, precisione, soglie e protezioni. Registrato prima del codice.
