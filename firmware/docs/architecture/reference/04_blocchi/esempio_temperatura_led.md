---
tipo: architettura
livello: 4
area: [dispositivi, comunicazione]
aggiornato: 2026-12-11
tags: [guida, esempio]
---

# 4.2 · Esempio guidato · Temperatura su A accende un LED su B

[[00_indice|Indice]] · [[moc_blocchi|Cap. 4 · Blocchi software]] · Indietro: [[blocchi_software]] · Avanti: [[moc_flussi]]

Prima di scendere nei dettagli: un caso reale che attraversa tutti i livelli. Termini in [[glossario]].

L'utente in Flow collega "Temperatura > 28 °C" a "LED acceso". Il sensore è sulla scheda A, il LED sulla scheda B. Non indica nessuna scheda.

```mermaid
sequenceDiagram
    participant F as Flow
    participant DA as Driver sensore su A
    participant BA as Bus interno A
    participant CA as Ponte CAN A
    participant CB as Ponte CAN B
    participant BB as Bus interno B
    participant PB as Programma su B
    participant LB as Driver LED su B
    F->>CA: pacchetto e topologia via tunnel
    F->>CB: pacchetto e topologia
    loop ogni periodo
        DA->>BA: publish temperatura
        BA->>CA: iscritto remoto
        CA->>CB: Valore
        CB->>BB: ripubblica
        BB->>PB: risveglio
        PB->>LB: accendi se maggiore di 28
    end
```

| # | Passo | Livello | Pagine |
|---|-------|---------|--------|
| 1 | Flow compila programma e driver e calcola la topologia: temperatura nasce su A, serve a B | Dati | [[dati_1_bytecode]] (→ cap. 7) · [[dati_2_protocollo_flow]] (→ cap. 7) |
| 2 | Il pacchetto arriva sulla scheda collegata e, via tunnel, all'altra | Comunicazione | [[interno_5_canale_flow]] (→ cap. 8) · [[interno_4_ponte_can]] (→ cap. 8) |
| 3 | Ogni scheda verifica e carica il pacchetto | Esecuzione | [[interno_7_caricatore]] (→ cap. 8) |
| 4 | Il registro costruisce le voci: su A temperatura è locale, su B è remota | Dispositivi | [[interno_8_registro_dispositivi]] (→ cap. 8) |
| 5 | Su A il topic temperatura diventa *pubblicato*, su B *ricevuto* | Comunicazione | [[interno_12_scoperta_topologia]] (→ cap. 8) |
| 6 | Su A il driver del sensore (classe Temperatura) legge il bus e pubblica il valore | Dispositivi | [[dati_6_classi_dispositivo]] (→ cap. 7) · [[interno_11_accesso_io]] (→ cap. 8) |
| 7 | Il bus di A vede un iscritto remoto e passa il valore al ponte CAN | Bus | [[interno_3_bus_interno]] (→ cap. 8) |
| 8 | Su B il ponte riceve e ripubblica in locale | Comunicazione | [[interno_4_ponte_can]] (→ cap. 8) |
| 9 | Il protothread del programma su B si risveglia, confronta con 28 | Esecuzione | [[interno_2_scheduler]] (→ cap. 8) · [[interno_1_vm]] (→ cap. 8) |
| 10 | Il programma usa il comando "accendi" della classe LED; il driver LED pilota il pin | Dispositivi | [[dati_6_classi_dispositivo]] (→ cap. 7) |
| 11 | Se A sparisce, il valore su B diventa "vecchio", poi "non raggiungibile" | Bus · CAN | [[interno_3_bus_interno]] (→ cap. 8) · [[interno_4_ponte_can]] (→ cap. 8) |


## Pacchetti eseguibili e prova software (CAN-05)

Nella repository: test/programs/demo_temp_a.sbs, demo_led_b.sbs e
 demo_topology.json. Il file JSON contiene UID di esempio 0x1001 e 0x1002:
sostituirli con le identità effettive prima del banco finale. TMP102 è dispositivo
7 su A, bus utente I2C 0x48; LED è dispositivo 13 su B, riga 2. I due driver
locali sono capitolo 1, con classi opache 1 e 2 rispettivamente. Il topic 0x0200
è condiviso sul canale CAN 42. B pubblica stato LED 0x0201 e qualità sorgente
0x0202 (0 buona, 1 vecchia, 2 non raggiungibile).

Usare topology (alias di topology-apply) su A e poi --board UID_B per B.
Caricare ciascun pacchetto con load <file> --start, aggiungendo --board UID_B
per quello remoto. --board è ammesso anche dopo il sottocomando. Upload e Start
devono stare nella stessa sessione: un Hello nuovo invalida l'autorizzazione
READY dell'upload precedente. Le istruzioni complete sono in tools/FLOW_CLI.md.

La prova automatica attraversa due firmware completi in processi separati,
caricamenti USB e tunnel reali, scoperta reciproca e il vero driver GPIO in
bytecode. Dopo perdita di A, B continua a eseguire il programma e scrive LED off;
il test richiede ancora GPIO OUTPUT, stato valido e driver READY. Le latenze del
modello sono misurate separatamente dal registro disponibile e dalla pubblicazione.
Il polling demo di 25 ms non cambia la conversione continua TMP102 a 8 Hz:
conversione/inerzia termica, tempi MCU e avvii con orologi differenti restano da
verificare nel riesame e nel banco finale. Non sono prove fisiche già eseguite.
