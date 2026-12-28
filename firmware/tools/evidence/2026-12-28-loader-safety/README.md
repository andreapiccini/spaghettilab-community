# FLOW-REC-01-SAF — consegna e risultati

Ramo `firmware/loader-safety-readback`, base `1653b724`. Il commit contenente
questo rapporto implementa la query e i controlli, non è soltanto una proposta.
[Contratto e banco](../../../docs/protocol/LOADER_SAFETY.md),
[schema](../../../definitions/flow.proto),
[nanopb](../../../definitions/flow.options),
[fixture/manifest](../../../docs/protocol/loader-safety-fixtures/manifest.json).
Nessun main/tag/release o modifica di eFuse, chiavi, bootloader o soglie.

## Esiti distinti

| Prova | Ambiente | Esito |
| --- | --- | --- |
| Regressione corretta, inclusi tunnel CAN/Flow, radio, loader, VM e Safety | Host SIM | 163/163 gruppi PASS; log conservato |
| Revoca dopo Begin e fra Chunk, riarmo immediato, vecchio tentativo negato | SIM, Flow reale→loader→HAL modellata | PASS |
| Controllo prima della dedup di ACK ed End | SIM | PASS |
| Scrittura già ammessa riesce, revoca prima del ritorno, prefisso512 conservato | SIM, callback one-shot del modello | PASS; non prova temporale flash fisica |
| Errore backend non avanza prefisso; query non consuma fault di scrittura | SIM | PASS |
| Lease Safety, generazione, vecchio lease negato, completamento libera solo il proprio lease | SIM | PASS |
| Alert già latched nega senza attendere il giro Safety | SIM | PASS |
| Boot/nonce, tentativo errato, cambio autorità e nuova ricezione esplicita | SIM + codec Python/C | PASS |
| Wrapper fenced: una sola operazione ammessa, successiva negata, failure libera prenotazione | HAL model | PASS |
| Build normale OFF, loader/Safety/Flow | Host SIM | PASS; test aggiuntivi di correlazione e authority PASS |
| Campioni PB/COBS/CRC e frame negativi | Codec C nanopb firmware + Python | PASS; sintetici, non catture |
| Revoca dopo Begin con riarmo immediato, vecchi Chunk/End/IDBegin negati | Backbone reale, boot831 | PASS, prefisso0 |
| Revoca fra Chunk e riarmo, vecchio tentativo non riammesso | Backbone reale, boot831 | PASS, prefisso512 invariato |
| Nuovo Begin e caricamento completo, End verificato senza Start | Backbone reale, boot831 | PASS, prefisso797; solo candidato, poi eliminato |
| Query ripetuta non cambia immagine/stato VM né permesso | Backbone reale | PASS; nonce di correlazione escluso dal confronto stato |
| Ripristino variante normale OFF, conferma SDK, readback e righe isolate | Backbone reale, boot832 | PASS |

Il controllo banco è un interlock software negativo del loader, non un corto o
un sovraccarico. Non prova l'istante di revoca dentro una chiamata flash fisica;
quella finestra è coperta dal modello esplicito, dal lease e dall'analisi del
confine. Non è stato eseguito un collaudo con due Backbone reali: tunnel e
controller remoto sono verificati in SIM. Esaurimento uint64 verificato nel
codice fail-closed, non provocato con 2^64 eventi né sulla scheda.

Due tentativi iniziali del banco sono falliti nel solo confronto dello script:
il primo confrontava anche il nonce diverso di due query; il secondo aveva
ancora il modulo Python precedente nella sessione persistente. Conservati come
`board-harness-failure-*.json`. Nessuna scrittura package era iniziata; corretti
il confronto e il ricaricamento del modulo, senza modificare il firmware.
Il risultato positivo è `board-bench-result.json`:13 query,5 dinieghi attesi.

La prima regressione estesa aveva trovato un limite letterale63 nel tunnel CAN
e fixture che inviavano Begin prima dell'acquisizione iniziale. Corretti parser
e banco SIM senza concedere UNKNOWN o cambiare soglie; il log finale163/163
rappresenta la suite corretta. Le prove aggiuntive successive sono separate nei
log focused, senza attribuire loro un secondo PASS dell'intera suite.

## Risorse e immagini effettive

Rispetto all'ELF FLOW-REC-01: **+96 byte statici interni**, nessun nuovo task,
coda, mutex o buffer dinamico. Normal e bench hanno la stessa estensione statica;
Frame union e dimensioni delle capacità sono invariate. Handler query: frame384
più wrapper32; helper permesso112; callback ammissione80/completamento32. Sono
frame individuali, non una misura del minimo libero dello stack sotto ogni carico.
Il ramo di chiamata utilizza i lock esistenti senza tenerli attraverso flash SDK.

IRAM selezionata: **8083/8192 byte**, inclusi testo, literal e padding di mappa;
come il riferimento normale. Codice aggiunto del loader in flash. Nessuna
attribuzione di miglioramento CPU/timer da queste sole misure di memoria.

- Banco ON: `14a6c22fa9c296b23cd6afb07117a3210a19f1790df194100e27a11224a4d68b`.
- Normale OFF ripristinata: `f8f75445b4d3da0a1c5f23b83f07311a0132de6cfc12f62100f017d5b7e4b13f`.
- Riferimento precedente per rollback: `000ad34f4a57ad501833c18d9afbb1ab40ba93f8152b5b7ff83b59094b4080a5`.

Ricevute installazione/SDK e audit ELF allegati. I file BIN/ELF completi restano
locali; per ricompilare usare la configurazione SDK qualificata e le opzioni
Flow/R50 esistenti, aggiungendo soltanto SBB_LOADER_SAFETY_BENCH per il banco.
L'installazione normale mantiene OFF e non registra il comando di controllo.

Seriale richiesta dall'utente: il vecchio PID77517/owner159 è stato chiuso dalla
sua sessione dopo completamento OTA/test e controllo VM ferma, senza kill durante
scritture; `lsof /dev/cu.usbmodem101` risultava vuota e il PID assente. Per queste
prove è stata poi aperta una nuova sessione esplicita, owner49616. La scheda è
rimasta collegata; al termine delle prove autorizzate va chiusa nuovamente.

## Ripresa

Flow deve integrare il commit di questo ramo con schema/opzioni/fixture dello
stesso commit. Il readback non autorizza deploy, resume o Start. Per stato attivo
usare anche ProgramIdentity; per il trasferimento verificare tentativo, ID e
prefisso. Conservare il limite legacy descritto nel contratto.

Terminata la consegna si riprende il timer su un ramo separato, mantenendo questa
capability. Non riportare i risultati timer R63–R72 come prove di questa immagine:
serve un riferimento fisico da60s della nuova immagine prima di confrontare una
correzione. Obiettivi separati ancora aperti: picchi<10µs, media<5µs.
