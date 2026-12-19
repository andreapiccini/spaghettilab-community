# Recupero dopo reset/perdita collegamento — 19 dicembre 2026

Obiettivo richiesto dall’utente: dopo un transitorio/reset, una volta stabile l’alimentazione, le schede devono tornare a riconoscersi e a comunicare. Evitare il transitorio elettrico e recuperare lo stato software sono verifiche distinte. LEDIdle non è da solo un test di completamento dell’inizializzazioneCAN/Flow.

## Nuova prova fisica

L’utente dichiara di aver unito le schede da spente e poi collegato una solaUSB. Gateway USB riconosciuto dal sistemaoperativo: B/MAC1c:29:04:c2:15:24. Il client attende8s di drenaggio e inviaHello: nessuna rispostaentro3s, nessun inventario o controllo remoto acquisito. **Non dichiarare superata questa nuova prova di avvio della coppia**, anche se la precedente coppiaB–C aveva comunicato.

Probe successivo dopo verifica del messaggio di avvio e dichiarazioneIdle dell’utente: stessa porta mantenuta aperta durante tre richieste limitate Hello/Ping/Hello, ciascuna con timeout3s e brevi intervalli, senza cambiare limiti del firmware. Nessun frame di risposta ricevuto, nessuna scrittura di firmware/impostazioni. L’apertura iniziale della porta può riavviare il gateway: non è una prova senza reset fra le diverse aperture dei client.

Il preambolo del primo tentativo mostra bootloader e app caricata dallo slot0, con `USB_UART_CHIP_RESET`; questo non dimostra un brownout. Cattura successiva **passiva35,009s senza comandi**:0byte ricevuti, nessun nuovo messaggio di reset osservato. Non è una prova assoluta di assenza reset: la consoleapp nella configurazione usata èUART0 e nonUSB. Modello/configurazione strumenti e acquisizioni di alimentazione durante il gesto non disponibili.

Firmware ultima verifica fisica:79ab8ac811048440c39da35c50db65d46bf649635d581f98702a01c3769afb5c, Bslot0/seq3SDKVALID e60s stabili nella precedente provaBsola. Nessuna nuova immagine caricata durante questa nuova diagnosi. Non estendere quella verifica al nuovo assetto unito che non risponde aFlow.

## Recupero già previsto dal codice

Questa è revisione statica dei sorgenti, non prova dell’esecuzione di ogni ramo sull’hardware bloccato:

- `flow_channel_init` azzera sessione/controller/buffer durante il boot e installa il ricevitoreUSB. Un nuovoHelloUSB locale avvia una nuova sessione anche senza distaccofisicoUSB; ping/hello sono ammessi dalle guardie anche durante recovery. TimeoutFlow3s e filtro di distaccoUSB30ms sono quelli esistenti, invariati.
- `topology_discovery` rileva peer perso, scadenzaheartbeat o uptime diminuito, invalida rotta e vecchia identità/lifetime, poi ripeteGetInfo e confermaUID prima di riassociare. Vecchie richieste non devono diventare comandi validi di un’incarnazione nuova.
- `clock_network` usa `flow_channel_gateway_linked()` come autorità fisica: sessioneFlow attiva USB/WiFi/BLE; **una sessione ricevuta tramite tunnelCAN non diventa autorità**. Non basta accendersi prima per autoeleggersi. Avvio con guardia3s, verifica dei peer e possibilità di ereditare un’epoca già mappata; fra più autorità fisiche conta anche l’indirizzoCAN. Con una solaUSB e radio spenta, il gatewayUSB è l’autorità candidata una volta attiva la sua sessione. Non è stata letta la scelta runtime o qualificata la precisione del tempo in questa nuova prova.
- PC/Flow deve riaprire un endpointUSB scomparso e ripetereHello: il vecchio descrittore invalido non si ripara dal micro. Il precedente test continuo interrompeva intenzionalmente la sessione al distacco per non nascondere la perdita, quindi quel solo arresto del test non dimostrava un firmware incapace di riconnettersi. Le nuove letture senza risposte sono un dato distinto, da indagare.

Precisazione rispetto alle vecchie note generiche «gateway e master possono differire»: non assumere elezione per primoavvio, né scegliere arbitrariamente la remota come master perché parte prima. Conservare il criterio di autorità attuale; nessuna modifica di elezione è stata approvata o applicata.

## Cosa manca per individuare e correggere il blocco

1. Leggere la console di avvio esistente, **UART0 TX=GPIO43** secondoBSP, per capire se inizializzazioneUSB, Comm eCAN completano davvero. Individuare prima un puntofisico verificato sullo schema: TXD0UART non è TXDU2CAN. Richiesta disponibilità adattatoreUSB-UART3,3V o decoderUART dell’oscilloscopio; **nessun filo aggiuntivo ancora richiesto/collegato** e nessuna nuova alimentazioneUSB sulle schede unite.
2. Distinguere startup incompleto, trasportoUSB inattivo, gestoreComm bloccato e sessione logica non ristabilita. Non dedurre automaticamente che la scelta master sia la causa di un Hello locale senza risposta.
3. Riprodurre il recupero su banco fisico: avvio giàunite; resetdel gateway; resetdel solo peer; perdita e ritorno peer; perditaUSB e nuovoHello. Richiedere inventarioUID coerente, letture remote complete, righe/politicheavvio secondo progetto e nessun replay di comandi vecchi. Non dichiarare precisioneclock o caricoCPU qualificati da soliHello/ReadRows.
4. Solo sulla causa identificata proporre una correzione locale nel percorso esistente. Se cambia contratti, lifetime/ownership, inizializzazione, risorse o tempi, presentare piano concreto e attendere conferma prima del codice. Nessun nuovo meccanismo generico di reset automatico, sospensioneSDK/watchdog o ritentativo di scritture alla cieca.

## Confine fra firmware e alimentazione

Il firmware deve recuperare dopo il ritorno di condizioni stabili; può sequenziare soltanto carichi effettivamente controllabili. Nella netlist55×55 consultata, VBUSUSB alimenta attraversoD6 la rete5V, a cui sono direttamente collegati i pogoJ2/J9pin1 e U2VCC: non esiste un comando firmware che rampe quel collegamento diretto.

Se si misura un transitorio dovuto alla carica dei condensatori della scheda aggiunta, una limitazionehardware della corrente di spunto/avvio graduale è una possibile soluzione elettrica da dimensionare, non una modifica già decisa. Il software che non è ancora avviato non può limitare la carica iniziale di capacità collegate direttamente. Non aggiungere capacità o componenti per tentativi; prima acquisire5V/VCORE e reset/USB durante il gesto. Le tensioniDC precedenti regolari non escludono transitori e non provano che il calo sia avvenuto.

Fonti primarie per il principio elettrico: [TI — sequenziamento e controllo della corrente iniziale](https://www.ti.com/document-viewer/lit/html/SSZTBU7/GUID-C0D09D8E-98B1-4762-AF12-47F4BB99B887), [Espressif — alimentazione e reset ESP32-S3](https://documentation.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html). Non sono prove della causa nel banco.

[Evidenze primo tentativo](evidence/2026-12-19-can-recovery/cold-pair-first-attempt.json), [probe limitato](evidence/2026-12-19-can-recovery/bounded-reconnect-probe.json), [cattura passiva](evidence/2026-12-19-can-recovery/passive-startup.json), [registro misure](CAN_BENCH_LOG_2026-12-19.md). Diagnosi ancora aperta, nessuna modifica firmware/SDK/HW applicata e nessun processoUSB lasciato attivo.

## Rinvio esplicito del 19 dicembre

L’utente dispone di un adattatore USB-UART ma chiede di rimandare la diagnosi alle prove multi-scheda e riprendere la riduzione CPU del core0. Recupero dopo reset/transitorio resta aperto: nessun criterio di ripartenza chiuso, nessuna modifica firmware o hardware attuata. Non attendere collegamento UART per il lavoro CPU indipendente. I segnali console dello schema risultano TXD0 su SPI_MOSI (U1 pin39) e RXD0 su SPI_MISO (U1 pin40); non è stato identificato/confermato un connettore esterno utilizzabile e non sono stati richiesti collegamenti aggiuntivi.

## Riaccesso USB durante la campagna CPU su scheda singola

Dopo l’installazione del riferimento con diagnostica CPU a743 (immagine esatta riletta, slot1/seq4/SDK VALID), la prima riapertura di Flow dopo il reset SDK non riceve Hello. Il candidato della scansione non era ancora stato caricato. Un ciclo fisico USB di cinque secondi confermato dall’utente rende accessibile il terzo tentativo di misura. È un caso anche su scheda singola: non attribuire tutti i fallimenti di riaccesso alla rete CAN o al ricongiungimento dei pogo. Causa aperta; non sono stati acquisiti console UART o transitori di tensione e non è stata modificata la logica di recupero. Il controller di prova conserva ora la connessione attraverso OTA e misure, rinviando le letture SDK a fine confronto.
