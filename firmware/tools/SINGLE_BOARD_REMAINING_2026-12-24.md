> Stato successivo: [ripresa 25 dicembre](RESUME_2026-12-25.md). Le misure sotto restano storiche; leggere il limite JTAG/watchdog e la nuova campagna prima di riutilizzarle.

> **Ulteriori esiti fisici:** [radio/Power e residui](WIFI_SYSTEM_PRECEDENCE_2026-12-24.md). R1selezionataperseguire:3+10cicliADC,TCP60s/3ADC15000,timerconradioREADY26781attese/extra52.849usmedio/629max/zerooltre+1ms,negativiradio,ADC2 eheap/stack25task completati. VM17/segnali15/debug11/impostazioni17 ripetutiPASS suR2; diversi hash ecarichi restano distinti. **OraR1 in corso, GATTnuovoprofilo nonqualificato, digitale150k/due radio FALLITO/APERT0**. T04 haora censimento/minimi/blocchi osservati, non garanzia worstcase; T22/T23 hanno5casi negativi aggiuntivi, non ogni perditaRF/reconnect. Soglie invariate.

> **Checkpoint radio successivo:** [causa misurata e nuove prove](WIFI_SYSTEM_PRECEDENCE_2026-12-24.md). WiFiSDK23 ritardavaPower; R1/R2 superano ciascuna3+10cicliADC senzaSafety, nessuna soglia allargata. R2 passaVM17/segnali15/debug11/impostazioni17, timer eTCP. Nuovo FW-DIG-RAD-01 aperto per digitale150k/due radio; GATT nuovo profilo non ancora qualificato. Il ritornoR1 e i gruppi successivi sono prove in corso, nonPASS anticipati. Stato operativo sotto sarà aggiornato al checkpoint.

> **Esito aggiornato:** recorder3600s/ring/cursori/rollover timestamp32, VM17casi incluso128KiB, segnali15, debug11, impostazioni17 e2reset di persistenza passati. **Riavvii radio conADC falliti al terzo ciclo:** [FW-RAD-FRESH-01](../docs/backlog/POWER_FRESHNESS_RADIO_RESTART.md). La tabella conserva le campagne, con il residuo specificato sotto; non ripetere i casi sani senza necessità.

> **Campagna aggiuntiva USB/rete:** [esiti per gruppo](USB_NETWORK_QUALIFICATION_2026-12-24.md). Consultare il rapporto per recorder, VM, segnali, debug, impostazioni, radio e persistenza: questa tabella descrive anche criteri non coperti da quei singoli casi. Nessun PASS dedotto dalla sola presenza di uno script o di una prova in corso.

# Collaudi ancora aperti sulla singola Backbone —24dicembre2026

Stato aggiornato dopo [Bluetooth+Wi-Fi+ADC](BLE_ADC_AFTER_I2C_2026-12-24.md) e [ora combinata](I2C_PAIR_URGENT_HOUR_2026-12-24.md) sulla stessa immagined2419a10. Non ripetere CPU/stabilità/radio sane già documentate senza una modifica o un’anomalia pertinente. Non equivalgono a collaudo di tutte lefunzioni:le campagne/criteri non coperti restano aperti. Il pianoJSON contiene la copertura106ticket/256criteri; nessun conteggio storico di49/52righe deve essere spacciato per il residuo aggiornato.

## Già verificato nel profilo corrente

Un’ora conVM10/20ms,Wi-Fi eBluetoothREADY,719cattureADC/digitali,zeroerroriPower/retry/trip; timer1ms33791attese,extra41,495usmedio/max582/zeroearly eoltre+1ms; TCPconBluetoothREADY e3ADC15000; ora anche GATTconWi-Ficonnesso e3ADC15000/60s. Le prove precedenti su altri hash restano prove storiche,da revalidare solo dove una modifica può avere effetto. Nessuna nuova misurazioneCPU percore,accuratezzaADC o WCETSafety dedotta da questi esiti.

## Ancora fattibile con una scheda eUSB/rete

| Campagna | Cosa manca e criterio di chiusura | Occorrente/limite |
|---|---|---|
|T00,consolidamentoV1|Congelare il profilo release e l’artefatto,riportare flag/versioni/manifest coerenti e controlli pertinenti sul binario definitivo|URGENTON è ancora sperimentale;SELFTEST è banco,STAGES/EVENT_YIELDOFF.Non cambiare profilo alla cieca né faretag da queste sole prove|
|T01/T03,riavvii e guasti|Percorsi recovery,reset richiesto ewatchdog con motivo corretto;isolamento/archivio/programma eUSB recuperabili|Profilo diagnostico dedicato e fallback verificato prima di provocare reset.Nessun accesso alla cameraUART|
|T04,RAM/stack|Minimi/blocchi liberi,frammentazione/rilascio ripetuto e margini stackdi tutti i task sotto carichi pertinenti|La memoria percentuale o l’ora senza reset non provano questi margini.Nessuna nuova ottimizzazioneCPU richiesta qui|
|T05/T06/T18,VM/programmi/debug|CriteriISA/syscall/trap/timeout e casi debug ancora non coperti; il nuovo rapporto attesta17casiVM,11debug,128KiB e conservazione artefatto dopo rifiuto, non l’intera campagna|Grafi128/512join e60104B storici, ora anche massimo131072B provato nel caso documentato.Resta il conflitto originalePRG-01/70KB,da decidere senza reinterpretare il requisito|
|T07,persistenza|Nome e programma/cancellazione dopo2reset normaliPASS; restano altri criteriKV/calibrazione e interruzione scrittura con recupero corretto|Gestire backup e dati di prova;power-loss richiede scollegamento controllato o attrezzatura.Non cancellare archivi/credenziali|
|T08/T17,eventi e recorder|I15casi segnali e recorder1ora/ring/cursori/riuso/rollover timestamp32 oraPASS; restano overflow, altri casi qualità/reachability e rollover del contatore ordinale distinto dal timestamp|L’ora recorder è distinta dall’oraVM/radio/catture. Il rollover qualificato è del timestamp; nessuna prova del wrap2^32eventi. Qualità nativa: GOOD0/STALE1/UNREACHABLE2|
|T20,OTA/errori|Interruzioni/power-loss e percorsi non ancora coperti;chiarire FW-NEG-01(codiceHAL_IO invece dell’atteso per immagine invalida)|OTA sana/conferma/rollback e rifiuto immagine già osservati;non riaprire verificheSDK o allargare criteri|
|T22/T23,radio negativa|Prima FW-RAD-FRESH-01 (terzo ciclo stop/riavvio conADC fallito); poi perdita collegamento/rientro,timeout/comandi errati e permessi,risorse e nuova sessione valida|Percorsi normaliTCP/GATT+ADC ora positivi.Non spegnere la rete delMac e non richiedere duecontrolloriFlow simultanei|
|T06/T15/T24,limiti combinati|Altri massimi/combinazioni non coperti e rifiuti previsti per risorse insufficienti,sempre espliciti e con cleanup|Massima cattura262144 provata conradioOFF;digitale15k+due radio e confini245984/245985 già provati,non ogni massimo con entrambe radio|

Le attese/criteriCPU del17dicembre nel vecchio piano sono storici:usare i risultati percore e le decisioni successive approvate,senza considerarli nuove misure né cancellare criteri ancora formalmente aperti. Formalizzare le differenze di requisito prima della chiusura dei ticket;non introdurre ottimizzazioni o soglie nuove per chiudere una casella.

## Una sola scheda,ma servono strumenti o periferiche

| Campagna | Prova ancora mancante | Banco necessario |
|---|---|---|
|T09,Power/Safety/righe|VPORT3,3/5V,gate/Hi-Z,cambi modo,accuratezza tensione/corrente,allarme/sovracorrente e tempo di isolamento/recupero reale|Multimetro,oscilloscopio,alimentazione limitata ecarico controllato.Nessun corto improvvisato sullaUSBPC|
|T10/T15,ADC/catture|Tensione e frequenza reali,walking-one/ordinebit sulle16righe,trigger/pretrigger,timestamp/rate e casi trigger assente/consumer lento|Sorgenti note,generatore,oscilloscopio/analizzatore.I campioni su ingressi senza sorgente nota non dimostrano accuratezza|
|T11,bus/driver|SensoreI2C reale,transazioniSPI/UART,letture ripetute,NACK/timeout/scollegamento e driver bytecode con topologia corretta|Sensori e fixturebus;verificare pinoutUART prima di collegarefili.L’INA interno sano non qualifica i bus esterni|
|T12/T13/T14,GPIO/timing|Impulsi/RMT,1Wire,PWM/generatori/frequenza/IRQ,overflow e durataISR|Loopback cablato eoscilloscopio/analizzatore,periferica1Wire.LatenzaVM non equivale al fronte fisico|
|T16,LED|Colori/modalità non ancora coperti,budget corrente/bianco limitato e costoCPU richiesto|Osservazione visiva e misura corrente.Progressoblu fisso/LEDsuccessivopulsante già confermati dall’utente|
|GuardI2C/integrazione|Bus realmente guasto/bloccato,conferma del recupero e latenzaSafety;nessuna soglia allargata|Fixture controllata:il selftestdelgetterRTOS è passato,ma non è guasto elettricoSDA o WCETmisurato|

## Separati dalla chiusura della variante singola attuale

- T19/T21:CAN,cluster,servizi eOTAremota richiedono seconda/terza scheda e relativa alimentazione/terminazione.Non sono prove eseguibili con una sola Backbone.
- T25:matrice e percorsiDAC/opamp richiedono variante conCH446Q/U77;attuale scheda senza matrice deve continuare a dichiararli non disponibili.
- Profili risorse eMCP/riconnessione progetto richiesti perFlow restano sviluppi/backlog distinti,non esiti dei collaudi già svolti.

## Come proseguire

Prima chiudere le proveUSB/rete mancanti per gruppi,conservando profilo e manifest;poi banco segnali/bus;poi Power/Safety concarico controllato. Registrare per ogni criterioSUPERATO/FALLITO/BLOCCATO/NONAPPLICABILE conimmagine e strumenti. Aggiornare solo i criteri realmente coperti;non promuovere un’intera campagna dal suo percorso normale. Qualunque modifica architetturale richiede il piano e la conferma previsti daAGENTS.md. Nessun nuovo test è avviato da questa lista,nessun tagv1 creato.
