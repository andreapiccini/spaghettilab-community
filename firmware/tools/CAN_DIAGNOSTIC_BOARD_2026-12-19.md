# CAN reale — diagnostica del19dicembre2026

Punto3 ancora aperto. Questo rapporto riguarda le prime prove negative; la successiva coppia B–C comunica nei primi segmenti del [confronto continuo](CAN_TRANSITION_BOARD_2026-12-19.md), con interruzioneUSB al ricongiungimento. Nessuna ottimizzazione CPU/DMA applicata. DEC-CAN-DIAG-20261219 approvata con «si», implementazione4acf5d6, flag separatoOFF e mutuamente esclusivo col profiloCPU. BuildSDKOFF/ON e controlliIRAM passati, configurazioneSDK identica, snapshot32B/cinque parole contatori20B; delta statico netto16B entro32B. Massimo4record/s, nessun task/coda/heap aggiunto.

## Identità e recupero

Seconda scheda MAC1c:29:04:c2:15:24/UID30962499065124 programmata inizialmente con79ab. L’utente ha accidentalmente scollegatoUSB durante il primoOTA diagnostico, dopo1118chunk confermati e prima diEnd. Retry autorizzato: nessuna scrittura, Hello non rispondeva; anche probe8s fallito. Questi tentativi rimangono falliti, non prove di recovery completo.

Alla successiva separazione/riconnessione richiesta risultava collegata la **prima** scheda MAC1c:29:04:c3:95:44/UID30962499163460. IdentificataROM, backupprivato4MiB salvato, immagine79ab riletta esatta nello slot0/seq17/SDKVALID. Usata come gateway per la diagnostica; nessuna confusione fra dump o identità. Seconda scheda non riscritta in questa fase e suo stato corrente non verificato direttamente.

ONshaad41a6e72858f63f4ddf434250cb7dbaf8eb5359206b97ed6d15c1f5a2253d8d (1440432B), trasferimento120,889s, Begin11,905s, End7,628s. Nuovo avvio sano60,027s e notifica positiva, archivio516 invariato, programmaEMPTY/Idle e righe isolate. LetturaROM successiva esatta: slot1/seq18/SDKVALID. Sorgente runtime4acf5d6; descrittore compilato9d2c4e7-dirty, sorgenti congelati nel manifest.

## Dati fisici

Scheda isolata:60snapshot completi,0inviiHALriusciti,0RX, ultimoTXfalliti308;59ACTIVE e1BUS_OFF. Schede poi unite magneticamente tramite pogo, una solaUSB sul primo gateway; terminazioni automatiche prima/ultima dichiarate dall’utente. Nessun programma avviato dalla prova: gatewayEMPTY confermato, ultima condizione nota della secondaEMPTY, non verificabile da remoto.

Cattura60,224s più backlog iniziale:64snapshot completi,31Status, nessun record perso/incoerente. Stati62ACTIVE,1PASSIVE,1BUS_OFF; error_flags=2 (bit_error), ultimoTXok0/TXfalliti309/RXvalidi0/RXscartati0. Quattro inventari mostrano solo il nodo locale; Hello indirizzato alla seconda restituisce COM_UNKNOWN_BOARD0x0B05: manca la rotta di gestione, quindi non è una prova di funzionamento del tunnel. Archivio516 invariato e righe gateway isolate. Questi contatoriHAL contano risultati terminali (anche scadenze prima del filo), non ogni tentativo fisico né ogni trasferimento applicativo.

**ACTIVE a1Hz non prova bus sano**: transientiBUS_OFF possono avvenire fra campioni. `bus_errors`SDK viene azzerato anche all’avvio della recovery, non è un totale monotono fra recovery: vedere [precisazione](evidence/2026-12-19-can-diagnostic/SDK_COUNTER_SEMANTICS.md). La maschera software mantiene invece gli errori dall’avvio. Non dedurre assenza di errori dai frequenti zeri del contatoreSDK.

## Ripristino e limiti

Ripristinato viaOTA esattamente79ab8ac811048440c39da35c50db65d46bf649635d581f98702a01c3769afb5c,1440048B:119,864s, controllo60,016s, notifica positiva, archivio516 invariato. Verifica tramite trasferimento con hash/End e avvio Flow; **nessuna letturaROM finale** con schede unite, non presentarla come readback indipendente. La lettura fisica seq18 riguarda solo la diagnostica prima del ripristino. Nessun eFuse/chiave, cancellazione integrale o impostazione modificata dalla prova. Backup/dump completi rimangono privati.

Il requisitoCPU sotto5%, caricoCAN rappresentativo e qualificazione delle funzioni restano aperti. Questi dati non sono un nuovo benchmark percore e non sostituiscono81,43%/39,35% della precedente misura senza peer. Nessuna campagna host simulata usata per dichiarare il CAN fisico funzionante; regressioni di consolidamento ancora da completare.

Dati: [prova unita](evidence/2026-12-19-can-diagnostic/joined-result.json), [installazione](evidence/2026-12-19-can-diagnostic/first-gateway-installed-proof.json), [ripristino](evidence/2026-12-19-can-diagnostic/first-gateway-restoration.json), [revisione elettrica](CAN_SCHEMATIC_REVIEW_2026-12-19.md). I recordfiltrati sono conservati inhex; il decoder usa record16B binari dopo conversionehex, senza interpolare campioni mancanti.

## Misure manuali successive

[Registro misure e prove](CAN_BENCH_LOG_2026-12-19.md): gateway5V=4,894V eVCORE=3,307V; remota5V=4,887V eVCORE=3,318V, riferiti dall’utente in chat. Letture continue regolari; nessuna acquisizione oscilloscopica o nuova provaCAN eseguita.
