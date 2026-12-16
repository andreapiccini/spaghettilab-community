---
tipo: architettura
livello: 7
area: [comunicazione]
aggiornato: 2026-12-15
tags: [architettura, area/comunicazione, dati, firmware, flow, protocollo]
---

# 7.2 · Dati · Protocollo Flow ↔ scheda

[[00_indice|Indice]] · [[moc_dati|Cap. 7 · Dati]] · Indietro: [[dati_1_bytecode]] · Avanti: [[dati_3_protocollo_can]]

```mermaid
flowchart LR
    F["Flow"] -- "richieste" --> S["Scheda collegata"]
    S -- "risposte · notifiche" --> F
    S -- "tunnel" --> A["Altre schede"]
```

## Regole

| Regola | Dettaglio |
|--------|-----------|
| Trasporto | USB-C; Protocol Buffers con pacchetti COBS (standard scelto: [[standard_scheda]] (→ cap. 10)) |
| Richiesta / risposta | ogni richiesta ha un numero; la risposta porta lo stesso numero |
| Notifiche | la scheda manda da sola valori, eventi, log, guasti |
| Altre schede | campo opzionale "scheda": la scheda collegata inoltra via CAN (tunnel) |
| Messaggi grandi | divisi in pezzi con indice e controllo di integrità |
| Sicurezza | campo opzionale previsto, vuoto su USB e CAN; su Wi-Fi e BLE futuri: abbinamento e protezione contro i messaggi ripetuti |

Direzione: **F→S** richiesta, **S→F** risposta, **S⇢F** notifica. Campi, tipi e numeri di ogni messaggio: [[dati_10_campi_messaggi#Flow]].

## Messaggi

| Gruppo | Messaggio | Dir. | Contenuto |
|--------|-----------|------|-----------|
| Presentazione | `Hello` | F→S | versione del protocollo |
| | `Info` | S→F | id unico, hardware, versioni firmware / `isa` / `api_level`, limiti |
| Pacchetto | `LoadBegin` · `LoadChunk` · `LoadEnd` | F→S | dimensione, integrità, versioni · indice + dati · fine |
| | `Ack` | S→F | prossimo pezzo atteso (a ogni `LoadChunk` e `FirmwareChunk`) |
| | `Result` | S→F | ok, oppure errore con posizione e motivo |
| | `Start` · `Stop` | F→S | — |
| | `Delete` | F→S | conferma; cancella il programma salvato, la scheda passa in Idle |
| | `Status` | S→F, S⇢F | in esecuzione / fermo / errore, protothread attivi, carico |
| Topologia | `Topology` | F→S | schede attese e dispositivi di ognuna |
| | `TopologyDiff` | F⇄S / S⇢F notifica | confronto completo a pagine: mancanti, incompatibili, in più; richiesta esplicita per rilettura |
| Righe | `SetRows` · `ReadRows` | F→S | solo modalità manuale / test |
| | `Fault` | S⇢F | riga, tipo, valore misurato |
| Bus interno | `Subscribe` | F→S | topic, frequenza massima, filtri |
| | `Values` · `Event` | S⇢F | topic, valore o carico, ora, qualità |
| | `Write` · `Emit` | F→S | topic, valore o carico |
| Misura | `Capture` | F→S | righe, velocità, durata, trigger |
| | `Samples` | S⇢F | blocchi di campioni |
| Log | `Log` | S⇢F | record compatti, "persi N" |
| | `SetLogLevels` | F→S | livello per sorgente |
| | `ReadBlackBox` | F→S | → `BlackBox`: ultimi record + motivo dell'ultimo riavvio |
| | `Recorder` · `ReadRecorder` | F→S | avvia o ferma il registratore di segnali · scarica i campioni |
| Debug | `Breakpoint` · `RemoveBreakpoint` · `Watchpoint` | F→S | protothread, posizione, condizione |
| | `Step` · `Resume` · `Pause` | F→S | protothread |
| | `StoppedAt` | S⇢F | protothread, posizione, motivo |
| | `ReadVariables` | F→S | → `Variables` |
| Impostazioni | `ReadSetting` · `WriteSetting` | F→S | chiave ammessa, valore |
| | `FactoryReset` | F→S | conferma |
| Firmware | `FirmwareBegin` · `FirmwareChunk` · `FirmwareEnd` | F→S | dimensione, integrità · indice + dati · fine |
| Sistema | `Ping` → `Pong` | F→S | ora della scheda |
| | `Power` | F→S, S⇢F | tensioni, correnti, stato uscite |
| | `Restart` | F→S | normale o modalità sicura |
| | `ExitSafeMode` | F→S | conferma: da Sicura ad Attesa |
| Più schede | `Boards` → `BoardList` | F→S | id, versioni, stato |
| Errori | `Error` | S→F | numero richiesta, codice, testo breve |

I driver viaggiano dentro il pacchetto (vedi [[dati_1_bytecode]]).

## Decisioni (11/12/2026, valori iniziali rivedibili)

- D40 · Topologia: **messaggio a parte, non nel pacchetto**
- D49 · Pezzi e coda di uscita verso Flow: **pezzi 512 B, coda 4 KB**
- D43 · Ordine di invio: **topologia, poi impostazioni, poi pacchetto**

Registro completo: [[00_indice#Registro delle decisioni|indice]]

## Collegamenti
### Area 6 · Comunicazione
- Funzionalità: [[funzionalita_blocchi#6 · Comunicazione]]
- Componenti: [[blocchi_software#6 · Comunicazione]]
- Flussi: [[flussi_6_comunicazione]]
- Sequenze: [[sequenze_6_comunicazione]]
- Interno: [[interno_4_ponte_can]] (→ cap. 8) · [[interno_5_canale_flow]] (→ cap. 8) · [[interno_12_scoperta_topologia]] (→ cap. 8)
- Dati: [[dati_3_protocollo_can]] · [[dati_5_strutture_interne]]


### TOP-03 · Confronto completo (14/12/2026)

Le notifiche TopologyDiff hanno request_id 0. Ogni confronto è congelato fino
all'ultima pagina: snapshot, versione completa e generation rimangono uguali;
offset/next_offset/total e i tre totali di gruppo permettono di provare la
completezza. Ciascun gruppo ha al massimo 8 UID per pagina; complessivamente
mancanti + incompatibili <= 32 e in più <= 32. Il trasporto ritenta pagine
rimosse dalla coda o bloccate da USB, rispettando le risposte e StoppedAt.

La richiesta esplicita invia solo snapshot e offset: entrambi zero creano un
nuovo confronto congelato; le successive richieste ripetono lo snapshot e
next_offset. Il cursore appartiene alla sessione e all'ultima lettura esplicita.
I cambiamenti della rete non modificano le pagine già congelate. Una nuova
sessione riceve una nuova notifica completa. Non si mostra un risultato
completo prima di last e del controllo di tutti i contatori e UID.


## Sessione e strumenti di installazione (CAN-05)

Un Hello locale con request_id nuovo apre una nuova sessione logica anche senza
distacco fisico della porta USB; ritrasmettere il medesimo Hello rimane idempotente.
La nuova sessione invalida l'autorizzazione READY di un upload non avviato e lo
stato delle transazioni precedenti. Il programma già avviato continua secondo
le proprie regole. Il CLI load --start riceve, verifica e avvia prima di chiudere
quella sessione, localmente o con --board UID remoto.

Il comando topology è alias di topology-apply. Il selettore --board funziona
prima o dopo il sottocomando. topology-status conserva la sessione esistente e
non invia Hello: se la sessione è scaduta o disconnessa, lo stato della transazione
non è più disponibile e occorre leggere lo stato effettivamente commesso.
Non sono aggiunti campi o nuovi messaggi al protocollo wire.

## Protocollo radio e gestione USB · 15 dicembre 2026

Aggiunti Frame64 RadioControl e65 RadioHandshake senza modificare10..63.
Gestione USB locale effettivamente collegata: status, avvio Wi-Fi/BLE, stop,
abbinamento e revoca. CAN rifiuta questi controlli prima di aprire il proprietario
virtuale; i controlli USB verso UID stranieri non vengono inoltrati. Password mai
restituite; codice128bit solo dopo salvataggio riuscito. In recupero sono consentiti
status/stop/revoca, non avvio o pairing; aggiornamento limita i controlli a
status/stop. Il blocco da revoca fallita sopravvive a un nuovo Hello USB.

CLI: radio-status, radio-wifi, radio-ble, radio-stop, radio-pair, radio-revoke.
Password via prompt nascosto o --password-stdin; UID nel JSON come hex64bit.
Il comando BLE reale segnala non supportato finché manca NimBLE di produzione.
Il client tipizzato verifica identità/azione/stati e non accetta codici su errori.

Il confronto canonico rifiuta duplicati, campi ignoti, varint sovralunghi e stringhe
troncate da NUL. I ruoli handshake e le lunghezze32byte sono verificati; prove
C/Python usano ora i protobuf effettivi. SIM11/11, UBSan11/11, nativo7/7 mirati e
compilazioni board/bench/demo superati; ulteriori prove recupero SIM/UBSan2/2.
Nessuna nuova certificazione di suite completa o hardware viene dedotta.

Specifiche: middleware/flow_channel/RADIO_PROTOCOL.md e tools/FLOW_CLI.md.
Mancano ancora round RF, proprietà Flow, firma della coda/cache e instradamento
Wi-Fi/CAN, BLE cifrata e lifecycle factory reset. I comandi gestiscono la radio
via USB ma NON sono ancora un collegamento Flow wireless utilizzabile.
Radio spenta all'avvio, checkpoint102/106; nessun flash/eFuse/test fisico eseguito.

La chiave salvata viene riletta e confrontata prima di restituire il codice.
Lettura fallita o scrittura corrotta confermata revocano il candidato e non
pubblicano il codice; cinque gruppi finali passano SIM/UBSan/nativo.
Client CLI:70 casi Python, password stdin non ripetuta e UID64bit in hex.
Compilazioni finali: /tmp/rad-control-readback-*-build.log.


### Implementazione SetRows (15 dicembre 2026)

Il gestore Frame23 è ora collegato a Runtime:1..16 righe distinte, solo Idle/Standby, nessun programma in esecuzione o transizione. Result arriva dopo il readback; posizione è l'indice della riga fallita. Errore o scadenza500ms avvia l'isolamento delle righe manuali. Disconnessione, nuovo Hello o cambio proprietario invalidano la coda e isolano anche le righe manuali già completate; il nuovo proprietario attende HAL_BUSY fino al termine. Start/Stop/Delete richiedono prima il rilascio, con eventuale HAL_BUSY e nuova richiesta dopo la pulizia. Il client offre `set-rows`; preparazione e cattura manuali richiedono la stessa sessione Client. Le prove fisiche restano alla fine.
