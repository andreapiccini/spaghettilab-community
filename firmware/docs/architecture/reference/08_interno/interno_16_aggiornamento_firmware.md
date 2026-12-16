---
tipo: architettura
livello: 8
area: [sistema]
aggiornato: 2026-12-14
tags: [aggiornamento, architettura, area/sistema, firmware, interno]
---

# 8.16 · Interno · Aggiornamento firmware

[[00_indice|Indice]] · [[moc_interno|Cap. 8 · Interno]] · Indietro: [[interno_15_avvio_impostazioni]] · Avanti: [[interno_17_controllo_debug]]

**Usa:** slot del firmware ([[dati_4_salvataggio]]).

**Approfondimento:** [[firmware_1_slot]] (→ cap. 9)

**Scheda del componente:** [[schede_componenti#Aggiornamento firmware|Aggiornamento firmware]] (→ cap. 11): tutte le pagine che servono per implementarlo.

## Ricezione

```mermaid
flowchart TB
    A([FirmwareBegin]) --> B{Dimensione entro lo slot?<br/>hardware compatibile?}
    B -- no --> R([Rifiuto])
    B -- sì --> C[Ferma il programma utente, righe in Hi-Z]
    C --> D[Cancella lo slot libero]
    E([FirmwareChunk]) --> F[Scrivi all'indice]
    G([FirmwareEnd]) --> H{Integrità e firma valide?<br/><small>v1: SHA-256</small>}
    H -- no --> R
    H -- sì --> I[Segna lo slot nuovo come da provare]
    I --> J([Riavvio])
```

## Primo avvio della nuova versione

```mermaid
flowchart TB
    A([Avvio da slot da provare]) --> B{Avvio completo entro il tempo?}
    B -- sì --> C[Conferma: slot nuovo definitivo]
    C --> D([Esito ok a Flow al collegamento])
    B -- no --> E[Riavvio: si torna allo slot precedente]
    E --> F([Esito errore a Flow al collegamento])
```

## Via CAN (schede senza USB)

```mermaid
flowchart TB
    A([Comando CAN: inizia aggiornamento, file, dimensione, SHA-256]) --> B{Hardware giusto e dimensione entro lo slot?}
    B -- no --> R([Rifiuto al master])
    B -- sì --> C[Ferma il programma, righe in Hi-Z, cancella lo slot libero]
    C --> D[Chiedi al master il pezzo all'offset]
    D --> E{Risposta?}
    E -- "no, tentativi finiti" --> X[Annulla: slot libero scartato]
    E -- sì --> F[Scrivi] --> G{Finito?}
    G -- no --> D
    G -- sì --> H{SHA-256 ok?}
    H -- no --> X
    H -- sì --> I[Da provare] --> J([Riavvio: stesso primo avvio della versione USB])
```

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D51 · Controllo di integrità: **CRC-32 su pacchetti e pezzi, SHA-256 su programma e firmware completi**
- D52 · Firma del firmware: **in v1 solo SHA-256; firma Ed25519 in seguito**
- D60 · Aggiornamento firmware delle altre schede via CAN: **previsto in v1: Flow → master via USB → CAN → scheda destinataria, una scheda alla volta, servizi standard Cyphal**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 7 · Sistema
- Funzionalità: [[funzionalita_blocchi#7 · Sistema]]
- Componenti: [[blocchi_software#7 · Sistema]]
- Flussi: [[flussi_7_sistema]]
- Sequenze: [[sequenze_7_sistema]]
- Interno: [[interno_14_salute_diagnostica]] · [[interno_15_avvio_impostazioni]]
- Dati: [[dati_4_salvataggio]] · [[dati_5_strutture_interne]]

### Strutture dati usate
- [[dati_4_salvataggio]]
- [[dati_2_protocollo_flow]]


### Stato software FW-01 · ticket 99 (14 dicembre 2026)

Implementati i gestori Flow FirmwareBegin/Chunk/End e il comando
`tools/flow_cli.py firmware build/board/backbone.bin`. L'identità `backbone`
è generata in decisions.h e condivisa con Hello. Prima della cancellazione,
il topic 0x0020 chiede al Gestore modalità una barriera nel Runtime: esecuzione
ferma, periferiche annullate, righe con Hi-Z confermato dal readback. Il programma
salvato, le impostazioni e la topologia restano intatti. Programma già fermo o
inattivo in modalità sicura non viene avviato per poter aggiornare.

Scrittura sullo slot opposto, un settore da 4 KiB per giro; SHA-256 dei dati
ricevuti e riletti dalla flash, verifica limitata a 4 KiB per giro con scratch di
256 byte. Dimensione massima 1536 KiB, immagine vuota/hardware diverso rifiutati.
Uno slot attualmente in prova protegge la precedente immagine di ritorno:
nessun altro aggiornamento prima della conferma. Solo l'immagine verificata
seleziona lo slot da provare; Result OK precede il riavvio di almeno 100 ms,
attendendo anche lo smaltimento dell'uscita del trasporto.

Scollegamento fisico o nuovo Hello prima della selezione annulla il candidato
(FW_TRANSFER_INTERRUPTED nel log). Errore o interruzione libera la barriera,
lasciando fermo il programma; un programma salvato ma non caricato resta tale.
Dopo la selezione dello slot, scollegarsi non annulla il riavvio in prova.
Le transizioni specifiche del flusso firmware permettono ingresso da
Idle/Normale/Attesa/Sicura con barriera confermata e ritorno per errore a
Idle/Attesa; non autorizzano quelle transizioni a richieste generiche di modalità.

Prove PC: writer 10 casi; percorso USB reale 12 casi (immagine finta da 10 KiB,
hardware errato, SHA/CRC, ripetizioni, scrittura/cancellazione fallita,
isolamento non confermato, programma attivo/fermo/inattivo, scollegamento e nuovo
Hello, interruzione dopo commit); regressioni SIM/UBSan, thread e compilazioni
ESP32 verificate nei registri del checkpoint. L'immagine finta prova selezione
slot e richiesta di riavvio nel simulatore, non l'esecuzione di un binario ESP.
Flash e prove fisiche rimandate alla fine su indicazione dell'utente; conferma
primo avvio/rollback resta FW-02, aggiornamento CAN master/destinataria FW-03/04.
Non è dichiarata completata l'accettazione hardware del ticket.


### Stato software FW-02 · ticket 100 (14 dicembre 2026)

La conferma del firmware in prova viene dal Gestore modalità nel contesto Comm,
solo dopo la creazione riuscita di tutti i servizi e contesti, il loro primo
giro completato, il watchdog System armato, Flow inizializzato,
modalità Idle/Normale/Attesa/Sicura raggiunta e nessun arresto del supervisore.
Non serve una connessione USB. Recupero, Avvio, Aggiornamento e completamento
oltre 30 secondi dal reset non confermano un firmware in prova.

Un timer indipendente di 30 secondi è armato nell'entry ESP prima di
firmware_start, e anche nell'entry comune per i chiamanti PC. Non viene esteso
da chiamate ripetute; resta attivo se l'inizializzazione si blocca anche prima
dei cinque contesti. Il callback inibisce le uscite controllate dal MCU e chiede
riavvio. La conferma riuscita lo annulla. Il watchdog esistente non è allentato.

Il simulatore ora distingue slot selezionato e firmware in esecuzione:
hal_boot_slot seleziona il prossimo avvio, boot_info descrive quello attuale;
il primo reset entra in prova, un secondo reset senza conferma torna indietro.
La conferma mantiene il nuovo slot ai reset successivi. Il clock del timer nativo
è attivo anche senza code o contesti del firmware; i metadati letti in parallelo
sono atomici.

Esito al primo collegamento Flow di quell'avvio: Result OK dopo una conferma,
Error FW_BOOT_FAILED dopo rollback. La coda conserva la conoscenza della
consegna completa anche se arriva un nuovo Hello prima che il produttore la
osservi. Coda piena, espulsione per priorità, scritture USB parziali e perdita di
sessione ritentano l'avviso senza duplicarlo dopo la consegna. Si usa il Frame
condiviso e un marcatore compatto, senza nuova immagine o Frame persistente.

Prove PC: dieci casi di boot/Flow, incluse conferma senza PC, scadenza, avvio
hardware fallito, rollback, pressione della coda, perdita di sessione e nessun
esito duplicato. Un caso nativo verifica separatamente il timer senza contesti
e l'avvio completo con cinque contesti concorrenti. Regressioni SIM/UBSan,
thread e compilazioni ESP32 sono registrate nel checkpoint. La verifica nativa
completa ha 23/24 casi superati: can_tunnel_threads fallisce per dato di corrente
non fresco e isolamento della riga. Anche una copia ricostruita del checkpoint
99 riproduce lo stesso errore: resta un audit obbligatorio del progetto, non un
controllo saltato o dichiarato verde. La soglia di 3 ms non è stata cambiata e
non si attribuisce la causa al solo ritardo del PC senza ulteriori misure.
AddressSanitizer
non è certificato qui: sia il test di boot sia una sonda minimale con puts/return
si bloccano nell'ambiente; non è riportato come controllo superato.
Il vero binario che si blocca, il rollback ESP, interruzione di alimentazione e
misure fisiche sono ancora da provare sulla scheda alla fase finale. Il ticket
è implementato e verificato software, non dichiarato accettato hardware.


### Ricezione CAN e conferma remota implementate · FW-03/04

Il master conserva l'immagine verificata nel proprio slot inattivo e avvia le
remote una alla volta, poi se stesso solo se esplicitamente incluso. Il comando
standard 65533 usa un filename ASCII canonico che identifica hardware, versione,
dimensione e SHA; la destinataria scarica file.Read da 256 byte dopo la barriera
Stop/Hi-Z, senza USB. Tre tentativi da 500 ms per offset, EOF e SHA/rilettura.

Conferma remota 0x5B01 solo dopo primo avvio sano e SHA dello slot effettivamente
in esecuzione, vincolato al record NVS privato 0x0053. Il record CRC di 48 byte
precede la selezione di prova; assenza, rollback o corruzione non producono prova.
Nessun avanzamento su solo Heartbeat/GetInfo o risposta iniziale. Scollegamento
Flow termina solo la remota già in corso e non riparte su nuovo Hello.
Contratto esatto e casi verificati: middleware/firmware_update/PROTOCOL.md.
Tre processi/clock diversi e cinque scenari di rete verificano il ciclo nel
simulatore; flash, esecuzione ESP e isolamento fisico restano al banco finale.
