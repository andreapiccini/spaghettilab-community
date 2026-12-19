# CAN B–C: confronto senza riapertura USB — 19 dicembre 2026

**Risultato:** B e C comunicano nella prima fase unite. Separando il peer, B continua a tentare invii senza ACK. Il ricongiungimento interrompe la USB: **terza fase incompleta**, non dichiarare superata l’intera sequenza senza riavvio. **Ripristino finale79ab verificato indipendentemente**: immagine esatta, SDKVALID e60s stabili; il messaggioSDKtasknotfound resta aperto e il precedente gateOTA fallito non è cancellato.

## Identità e metodo

Gateway B=MAC1c:29:04:c2:15:24/UID30962499065124; peer C=MAC1c:29:04:c2:11:2c/UID30962499064108. Entrambi compaiono nell’inventario iniziale: a differenza dei primi confronti negativi, qui l’identità remota è verificata elettronicamente. Non era collegato viaUSB il gatewayC della prova precedente: ogni test controlla la UID effettiva.

Diagnostica approvata DEC-CAN-DIAG-20261219, immagine ad41a6e72858f63f4ddf434250cb7dbaf8eb5359206b97ed6d15c1f5a2253d8d (runtime4acf5d6), stessa versione/protezioni240MHz e programmi vuoti. Installazione suB completata:82,813s, Begin7,611s, End7,489s, avvio60,021s con notifica positiva e archivioHAL_EMPTY. Contatori4record/s; nessuna modifica a retry, bitrate, scadenze o algoritmo.

Mantenuto lo stesso handleUSB dall’installazione fino all’interruzione. Dopo l’avvio osservate unite→sola,30s per segmento con marker dopo conferma dell’utente. Il tempo dei marker non coincide necessariamente con l’istante fisico del gesto. Quattro letture del contatore avvii (inizio/fine unite e inizio/fine sola) restituiscono tutte39: continuità del gateway verificata per queste due fasi. Il peer perde alimentazione al distacco dei pogo; è previsto. Non è stato richiesto di spostare la USB durante la sequenza.

## Numeri dei segmenti acquisiti

Delta fra primo e ultimo snapshot completo nel segmento, non fra avvii:

| Condizione | Snapshot / intervallo effettivo | TX HAL riusciti | TX HAL falliti | RX validi | Stato campionato |
|---|---|---:|---:|---:|---|
| B–C unite |28 /28,243s |+148 |0 |+118 |28 ACTIVE, nessun errore osservato |
| B da sola |28 /28,408s |0 |+384 |0 |28 PASSIVE, TEC128, mancatoACK |

Nella fase sola la maschera osservata è16=missing_ack, non bit_error; il contatoreSDK cresce37599→137199 nello stesso intervallo:99600eventi/28,408s ≈3506eventi/s. Il contatoreSDK può azzerarsi inrecovery: questo tasso descrive il segmento osservato, in cui il valore cresce e lo stato campionato restaPASSIVE, non è una regola per calcolare delta attraverso recovery. I TXfalliti sono risultati terminaliHAL, comprese scadenze: non ogni ritentativo fisico. I countersoftware sono modulari32bit e la maschera errori resta cumulativa fino al reboot.

La maggiore attività visibile all’oscilloscopio con scheda sola è coerente con i ritentativi senza peer, **non prova che la comunicazione sia migliore da sola**. Il livello comune di riposoH/L o TXD alto fra burst brevi non dimostrano assenza di traffico; nella prima fase i contatori dimostrano TX/RX effettivi. Questa prova non certifica ogni funzioneCAN o il tunnelFlow remoto.

## CPU: osservazione breve, non benchmark qualificato

Sei Status per segmento: mediaaggregata61,17% unite e62,00% sola. Sono valori arrotondati, su intervalli brevi e con la diagnosticaCAN attiva, non percentuali percore né un confronto600s. Non attribuire ai ritentativi la quota principale della CPU né promettere grandi guadagni da una loro modifica su questi dati. La profilazione dei task con coppia sana/carico rappresentativo resta da completare.

## Ricongiungimento interrotto

L’utente conferma«riunite» mantenendo la USB inserita e non toccata. Durante il gesto, prima che lo script elaborasse il marker, la porta restituisce `Device not configured` (errno6). Ultimo snapshot registrato ancora nella condizione sola/in attesa; nessun segmento joined_again completato. Nessuna riapertura automatica o tentativo di mascherare l’interruzione.

Dopo separazione richiesta e nuova apertura esplicita, B risponde: contatoreavvii41, archivioHAL_EMPTY, righe isolate. Nel preambolo compare USB_UART_CHIP_RESET; la riapertura stessa può indurre reset. **Non attribuire con certezza la perdita a brownout, firmware, terminazioni o cavo**: mancano tracce di alimentazione/USB durante il gesto. Il dato certo è la perdita della connessione, con USB non toccata secondo l’utente. Le tensioniDC già rilevate non escludono transitori.

## Ripristino e interruzione successiva

Salvato backupprivato4MiB dopo la perdita, SHA1485bd678c160852ce1fc237412144e96694e9544673d2055f74361f180ae320. Lettura dalla flash: ad41 esatto, slot1/seq2/SDKVALID; fallback allora slot0/seq1VALID. Nessun dump integrale pubblicato.

Il primo ripristino79ab è interrotto dopo1473chunk confermati, prima diEnd. L’utente dichiara di aver collegato accidentalmente le schede durante questo caricamento e richiede di ripeterlo: è un episodio distinto dal ricongiungimento guidato precedente. Non dichiarare ripristino riuscito per questo tentativo. Il retry è separato e preceduto da nuova verifica di identità/Flow/righe isolate; il suo esito finale è nelle evidenze del ripristino.

## Prossimi passi e confini

Verificare il ripristino normale prima di altri gesti. Per una verifica funzionale ripetibile, preparare la coppia conUSBscollegata e alimentare una solaUSB dopo aver unito i pogo, distinguendo il normale avvio dalla prova di hotplug. Indagare l’interruzione all’hotplug con acquisizioni di5V/VCORE eUSB; nessun bypass o modifica elettrica sulla sola base di questi dati. Non dichiarare guasta una specifica scheda dalle prime osservazioni non strumentate. Non cambiare autonomamente retry/SDK/periodi: eventuali interventi seguono il piano di approvazione vigente.

[Dati dei segmenti](evidence/2026-12-19-can-transition/partial-comparison.json), [riepilogo numerico](evidence/2026-12-19-can-transition/summary.json), [inventario iniziale B–C](evidence/2026-12-19-can-transition/initial-inventory.json), [registro misure](CAN_BENCH_LOG_2026-12-19.md). I record diagnostici filtrati sono conservati inhex; log grezziUSB e dump restano privati.

### Retry del ripristino: trasferimento completo, gate fallito

L’utente richiede esplicitamente di ripetere l’aggiornamento dopo il collegamento accidentale. Nuovo probe identità/Flow/righe superato; retry2 trasferisce interamente79ab in125,371s, Begin9,704s, End7,897s e seleziona il trial. Il preambolo mostra avvio del normale v1.0.0-225-g96d62e4-dirty, ma contiene `esp_task_wdt_reset(707): task not found`: il controllo conservativo interrompe la procedura prima della verifica60s. Questo tentativo resta **gateOTA non superato**, non è stato nascosto o ripetuto alla cieca.

Il messaggio appartiene a un ramoSDK che ritornaESP_ERR_NOT_FOUND; da solo non è un timeout o un resetwatchdog dimostrato. [Caso storico investigato su altra immagine](SDK_WDT_IDLE_CALLER_2026-12-18.md), non prova del chiamante di questa nuova occorrenza. Nessuna patchSDK, soppressione log o protezione disabilitata. Richiesta schedaB sola per lettura indipendente di immagine/journal e controllo funzionale60s; il suo esito finale deve essere registrato separatamente dal gate fallito.

## Verifica finale indipendente del ripristino — completata

Dopo conferma«fsatto», B sola suUSB viene identificata MAC1c:29:04:c2:15:24 e letta tramiteROM, senza riscrivere firmware o journal. Immagine attiva esattamente79ab8ac811048440c39da35c50db65d46bf649635d581f98702a01c3769afb5c,1440048B, slot0/seq3/SDKVALID; CRCjournal validi. L’inattiva diagnostica resta slot1/seq2VALID. Il ripristino effettivo è quindi confermato; nessun ulteriore caricamento necessario.

ControlloFlow separato60,008s con31Status: programmaEMPTY/Idle,16righe isolate e senza errori, features senza matrice. Contatoreavvii49 sia prima sia dopo il minuto; archivioHAL_EMPTY invariato. Le operazioniSDK/aperture e reset di recupero precedenti sono fuori dal confronto continuo iniziale: non leggere39→49 come dieci reset durante quel segmento.

Nel preambolo del nuovo avvio ricompare `E (1264) task_wdt: esp_task_wdt_reset(707): task not found`. Nessun testo di timeoutTaskWDT/panic nel preambolo letto e nessun riavvio nel minuto osservato. Questo è **ripristino fisico e controllo funzionale superati con segnalazioneSDK presente**, non un bootprivo di errori né una correzioneSDK. Il gate conservativo del retryOTA2 rimane fallito, l’identità del chiamante della nuova occorrenza non è stata tracciata e la propostaSDKIdle-hook resta non approvata. Non sopprimere il messaggio, allargare watchdog o attribuirlo a un timeout dimostrato.

[Evidenza finale](evidence/2026-12-19-can-transition/final-restoration-verification.json). Stato lasciato: USB sulla solaB, firmware normale79abOFF, programma fermo e righe isolate; nessun processo di test lasciato attivo. Preparare future coppie conUSBscollegata prima di alimentarle, fino alla verifica separata dell’hotplug.
