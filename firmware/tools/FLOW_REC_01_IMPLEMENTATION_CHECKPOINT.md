# FLOW-REC-01 — consegna del readback

Implementato sul branch `firmware/flow-reconnection-identity`, a partire dal piano
`eef6dda7`; revisione HAL R1 confermata esplicitamente dall'utente. Codice, schema,
client, fixture e prove sono nello stesso commit di consegna (SHA fornito nel
resoconto, senza hash autoreferenziali nei file).

[Guida decoder e retry](../docs/protocol/FLOW_PROGRAM_IDENTITY_V1.md),
[schema](../definitions/flow.proto), [opzioni nanopb](../definitions/flow.options),
[manifest fixture](../docs/protocol/fixtures/flow-rec-01-v1/manifest.json).

## Che cosa attesta

UID, boot corrente, generazione dell'associazione, SHA e dimensione dell'immagine
realmente associata alla VM, stato VM/transizione. Staging separato con tentativo,
digest atteso, byte contigui scritti con successo, fase/verifica/errore coerenti.
Riferimento alla configurazione effettiva quando attestabile. Non usa il numero
slot persistente o l'ultimo LoadBegin come identità dell'immagine attiva.
Query dopo Hello in sola lettura: nessun Start/Stop, trasferimento, hash, lettura
o scrittura flash. Nuovo boot ID funziona con radio OFF senza cambiare radio RNG,
chiavi, eFuse o ADC. Nessuna autorizzazione al deploy deriva dalla risposta.

## Prove e distinzione del banco

| Caso | Host SIM/codec/thread | Backbone reale USB |
|---|---|---|
| Hello capability e boot ID con radio OFF | PASS | PASS |
| Immagine assente; letture ripetute senza Start/reset | PASS | PASS |
| A attiva, B interrotta dopo prefisso512 | PASS | PASS; nuovo Hello interrompe logicamente il trasferimento |
| B VERIFIED/READY mentre attiva resta A | PASS | PASS |
| B associata durante TRIAL, poi confermata | PASS | PASS |
| VM ferma preserva digest | PASS | PASS |
| Rollback ad A | PASS lifecycle reale SIM + fixture C | Non ripetuto fisicamente in questa consegna |
| Reboot, digest salvato, boot nuovo e richiesta vecchia | PASS lifecycle SIM + decoder | Identità boot presente e stabile verificata; secondo reboot non provocato |
| Binding mutabile / configurazione in transizione | PASS snapshot/codec; UNKNOWN conservativo | Non provocato sul banco USB |
| Legacy senza capability, immagine UNKNOWN | PASS decoder/fixture | Non reinstallato firmware legacy |
| Nonce errato, risposta vecchio boot, troncatura/CRC | PASS codec C/Python e validazione client | Non iniettati sulla scheda |
| Query non consuma operazione flash né cambia VM | PASS errore erase iniettato + controlli stato | Stato/boot/generazione invariati fra letture; prova statica assenza chiamate flash |

Suite host finale162/162 gruppi PASS, dopo HAL R1; test thread Comm/Runtime PASS.
Dopo l'ultimo aggiustamento del dispatcher Python, FlowCLI e fixture rieseguiti
PASS. Le18fixture valide (Hello/Info/request/risposte) sono byte emessi dal codec
firmware C, non semplice serializzazione Python. Due frame negativi sono
mutazioni dichiarate di un frame prodotto dal codec. Manifest con ordine,
valori decodificati attesi, nomi, hash e comando di rigenerazione. SBBP A/B
inclusi, lunghezza147/797 e SHA sugli esatti byte LoadBegin, senza padding.
Non sono catture hardware spacciate per simulazioni o viceversa.

## SDK e risorse

Build ESP32-S3 SDK5.5.4, profilo R50 in directory separata; immagine
`000ad34f4a57ad501833c18d9afbb1ab40ba93f8152b5b7ff83b59094b4080a5`.
RAM statica MCU +128B (cap256); handler288B di frame (cap384), helper Runtime
32/48B (cap64). Nessuna crescita della union Frame o nuovi task/code/heap.
IRAM selezionata8083B contro8087B R50 (cap8192): nessun selettore/linker aggiunto.
Risposta generata200B; massimo Frame conservativo255B, wire262B. Fixture massima
misurata251/257B, sotto384/392. Info cresce massimo20B.
Sono frame locali, non una nuova misura del massimo utilizzo totale dello stack.

OTA protetta completata e confermata dal SDK; nessun bootloader/QE/eFuse cambiato.
13checkpoint funzionali sulla Backbone UID30962499065124, boot820. Radio OFF,
sola USB, nessun dispositivo esterno. Alla fine rimossi soltanto i pacchetti di
prova installati dopo preflight senza immagine; VM assente, Standby,16righe FREE
isolate, nessun programma dell'utente presente o rimosso.

## Fallimenti conservati e limiti

Un build host preliminare è fallito per due errori nel test: assegnazione fra
tipi nanopb distinti e prototipo privato condizionale. Corretto prima del build e
della suite162 finale. I log di test eseguiti a valle di quel build fallito non
sono una verifica del nuovo sorgente e non vengono accreditati.
Primo script di banco fallito prima dell'invio Hello per namespace protobuf
incompleto; nessun comando mutante eseguito. Corretto il namespace isolato e
aggiunto test della serializzazione effettiva Client.send, che ha anche rilevato
e fatto correggere il nuovo body mancante nel dispatcher Python. Seconda prova
fisica completa PASS senza ricaricare il firmware.

[Evidenze](evidence/2026-12-28-flow-rec-01/): build/budget/hash, suite, receipt OTA,
esito fisico filtrato dai log arbitrari e fallimenti. Stream grezzi privati del
banco restano locali; i campioni pubblici sono quelli riproducibili del codec C.
Controllo di stile completo:549file C/header/frammenti e71Python,0violazioni.
Sanitizer non eseguito: non dichiarato PASS. Nessuna verifica globale di tutte
le funzioni o del cluster, nessun tag/main/release. Decoder dell'app Flow ancora
da integrare sul commit consegnato. Manifesto progetto/sorgenti nei ticket futuri.

## Ripresa timer

La scheda ora esegue Flow readback + profilo temporale R50, hash sopra. Non è
l'identico binario R50 precedente: i vecchi numeri restano storici. Serve un nuovo
confronto fisico60s prima di attestare latenze con questa immagine.
Target ancora aperto:picchi<10µs, poi media idealmente<5µs.
Il checkout timing conserva preparazione R62 non caricata; archiviarla prima di
ripristinare esclusivamente i propri file sperimentali e integrare questo branch.
