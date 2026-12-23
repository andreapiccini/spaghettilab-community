> Ultimo checkpoint funzionale22dicembre: [stato e ripresa](../../tools/FUNCTIONAL_USB_2026-12-22.md).36controlli specificipositivi, USBnonrispondentedoporeset/Delete;owner81chiuso, recuperofisicorichiesto. Nessun nuovo flash/tag.

> Carico rappresentativo22dicembre: [risultati e decisione utente](../../tools/REPRESENTATIVE_LOAD_2026-12-22.md). MargineCPU soddisfacente,media112µs/10msaccettata;picchi ePower restano registrati. Finale7adc,guardboot399. Nessuna qualifica universale.

# Checkpoint RAM, CPU e timer — 22 dicembre 2026

## Scopo e stato

Andrea concorda di completare il confronto CPU e un carico rappresentativo prima di consolidare, senza inseguire ottimizzazioni speculative. Accetta circa4 µs medi aggiuntivi per circa20 KiB RAM. Funzioni, capacità e protezioni restano vincolanti; nessun tag/main/release autorizzato in questa sessione.

Versione7adc senza osservatori CPU caricata con messaggio di conferma SDK osservato, USB di nuovo operativa. Timer postPulse e controlli VM07/32/ADC completati con esito positivo. La qualifica completa v1 resta aperta. Versioni sperimentali, flag default OFF. Cache SDK compilata con7adc: non flashare la cache senza identità e prova.

## Risultati disponibili

Memoria dopo uso Pulse sulla precedente8479:24819B ordinari contro4483B riferimento, +20336B; PSRAM162748B liberi su2097132, RTC7788B separati. Massimo blocco contiguo non misurato.

CPU ac055 strumentata: primaPulse42,44% Core0/27,18% Core1; dopoPulse42,07%/26,84%. Riferimento ea17840,79%/26,68% e44,72%/26,27%. Guadagno postPulse Core0 circa2,66 punti, variabilità a freddo1,65 punti; non attribuire causalmente ogni punto alla modifica.

Carico composito60s: VM1kHz,10 cattureADC DMA1000campioni10kS/s+USB;58,929281s copertura,61391 incrementi, tutte catture e pulizia corrette. Core0 occupato65,75%,Core1 96,07%. **Il margine a riposo non è il margine sotto carico: Core1 resta quasi pieno in questo scenario strumentato.** Non misura latenza né costo senza osservatori, non garantisce tensione/rate elettrici, CAN o applicativi reali. Non adottare automaticamente altra modifica CPU.

## Questioni aperte e criteri

- Timer: media principale, picchi separati; mantenere asset e soglie storiche, zero anticipi; nessun beneficio inferito dal solo hash/build. Confronti cold e postPulse non sono causalmente equivalenti. Picco storico+21059µs resta registrato.
- RAM: verificare dopo utilizzo Pulse e ADC sul finale, mantenendo stack e capacità; nessun blocco massimo inventato.
- CPU sotto carico: distinguere lavoro VM, servizi, spin di precisione e diagnostica; manca ripartizione per task della stessa immagine. Non usare dati di altre immagini per attribuirne le cause. Se serve nuovo intervento, nuovo piano mirato prima del codice.
- Power: retry20ms del primo errore configurato mantiene10Hz,150ms,3ms, due errori failclosed;3 recuperi fisici osservati, ma origine dei fallimenti da distinguere (invio, completamento, lettura troppo lenta). Richiesta Claude da recepire prima dell'adozione; nessun sensore scollegato o timeout50ms fisico qualificato.
- USB: upload92 ac055 senza Hello, poi recupero fisico. Identità ac055 verificata prima dei test; nessuna attestazione inventata della confermaSDK di quel caricamento. Caricamento7adc invece confermato. Nessuna causa USB provata.
- Non chiusi collaudi multi-scheda/CAN, periferiche esterne, accuratezza elettrica, matrice assente e criteri originali ancora aperti. Questi screening non chiudono tutta la v1.

## Ripresa

Unico proprietario USB session81, UID30962499065124, native303a:1001 serial1C:29:04:C2:15:24. Non aprire altri client, non toccare la camera ESP32 di Claude. Prima di ogni azione verificare stato proprietario, righe isolate e programma fermo. Registrare errori e fermarsi se perde USB.

Evidenze portabili: [indice](../../tools/evidence/2026-12-22-rmt-channel-pool/README.md). Collaborazione: [registro Codex](../../tools/coordination/CODEX_TO_CLAUDE.md) e registro Claude nella stessa cartella. Solo Codex modifica/carica firmware; Claude analizza. Nessun commit/push/tag effettuato.

## Esito finale della serie

Immagine BIN7adc45d4d3872f57ad280265ee8143f0fd7394595cd5403b9d108d510d09c2be, senza osservatori CPU, installata con confermaSDK. Boot395 durante tutte le prove; lettura metadati JTAG35,7ms a fine prove, resume e normale reset a396, nessuna forzatura del boot.

- Timer postRX60s:34747 attese da1ms, ritardo aggiuntivo medio43,565430µs (totale medio1,043565ms), minimo7µs, massimo900µs,0anticipi,0oltre+1ms,2966oltre100µs. Media primaria e picchi conservati separatamente. Non garanzia universale o risultato sotto il carico composito ADC.
- VM07, due attività concorrenti:600/600 eventi a100ms, nessuno fuori±1000µs, errore assoluto massimo497µs. Non chiude da solo tutti i criteri originari VM07.
- Capacità32: tutti i32 contesti hanno fatto progressi, minimo8378 incrementi nella prova10s; non è garanzia di latenza di32 timer.
- ADC:2 catture viaFlow1000campioni a10kS/s,2000Bognuna, conteggio/riuso/pulizia corretti. Nessuna qualifica di accuratezza elettrica con ingresso senza sorgente.
- Memoria DOPO Pulse/VM07/32/ADC, con programma eliminato ma servizi creati:20095B interni ordinari liberi (19,62KiB),7788B RTC separati,162748B PSRAM liberi (158,93KiB),92,2395% PSRAM usata. Non confrontare questo stato con il solo postPulse4483B come se identico: il recupero+20336B è stato misurato nel confronto postPulse precedente. Massimo blocco contiguo ancora non misurato.
- Metadati finali: nessun canale RMT trattenuto, RX/TXmask0, nessun intervento Safety in questo boot. Power2 errori/2retry rapidi, successiva letturaERR_OK,0fallimenti pendenti; causa ancora aperta, non assenza di errori.

Gli ultimi controlli non hanno modificato i sorgenti firmware; corretti soltanto i prerequisiti dei controller VM07/32, che puntavano a una vecchia cartella screen inesistente anziché al risultato timer corrente. Nessun test precedente sovrascritto. Sessione81 mantiene la connessione esclusiva del banco; verificarne lo stato prima di usare Flow o altro client.

Controllo finale USB10s PASS, boot396 invariato, VMIdle,16righe isolate, crashcounter0, archivio invariato, log INFOoriginali ripristinati. Owner81 vivo con7/7comandi completati; nessun ulteriore esperimento accodato.
