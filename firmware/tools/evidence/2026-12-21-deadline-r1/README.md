# Timer/scadenze R1 — prove fisiche del21dicembre2026

Piano DEC-DEADLINE-TIMER-PRIORITY-R1 approvato («ok proedi e proviamolo»). Implementato con opzioneSBB_EXPERIMENT_DEADLINE_TIMER defaultOFF. R1 mantiene Runtime unico proprietario, GPTimer1MHz/IRQcore1, risveglio della coda esistente, precedenza ai punti sicuri e quantum urgente64istruzioni. NessunaVM inISR, nuovo task/coda o busywait. Preservati32contesti, non16come prima indicato nel piano. SDK protetto/240MHz/limiti/ISA/protezioni invariati. Nessuna maschera registro o timed-R2 precedente inclusa.

## Risultato finale sotto calcolo concorrente

| Richiesta | Riferimento: mediana | R1B: mediana | R1B:p99 | R1B:massimo |
|---|---:|---:|---:|---:|
| wait_us(1) |1491,5µs|261µs|772µs|1212µs|
| wait_us(100) |1480,5µs|306,5µs|795µs|1757µs|
| wait_us(1000) |1505µs|1336,5µs|1682µs|2283µs|
| wait_ms(1) |1493µs|1329µs|1659µs|1906µs|

1000campioni per richiesta e condizione, nessuna durata osservata sotto quella richiesta. Coppia di letturetime_now senza attesa:mediana3µs, massimo2479µs sotto carico (può includere cambio turno/interruzioni). Non sottrarre questo massimo o una costante arbitraria dai risultati. Misuriamo il tempo fra due lettureVM che racchiudono la chiamata: include costo di misura/syscall e ripartenza, non latenza puraISR né precisione fisica del fronteGPIO.

Senza carico concorrente:medianeR1B263,5/300,5/1260/1259µs rispettivamente. Dettagli minimi,p95,p99,massimi e dati grezzi neiJSON/binari. Ogni immagine:30s solo+30s con calcolo =60s attivi totali; startup/trial separati, fixture attende10s per superare la confermaStartD16(5s). Programmi identici per il confronto valido; boot207riferimento,208R1A,209R1B. Nessun debugger durante le misure.

Calcolo utile del medesimo programma:43399,46→33950,21iter/s, **−21,77%** R1B. Prima versioneA33058,25iter/s; unico miglioramentoB evita chiamateSDK quando l’allarme è già completamente ritirato. Nessun nuovo stato o contratto inB. Il costo totaleR1 resta rilevante e non è accettato tacitamente. I conteggi non sono percentualiCPU per-core e non vanno confrontati con programmi diversi di campagne precedenti.

## Limite1ms e decisione

VM07 originale, prova breve100eventi periodici100ms+calcolo:100/100ordinati entro±1000µs,max750µs. **Solo screening breve**, non finestra600 né qualifica completa. Inoltrewait_us(1000) ha un massimo2283µs, quindi+1283µs rispetto alla richiesta: un controesempio alla promessa universale di ritardo aggiuntivo≤1ms. Il campione wait_ms(1) passa quel confronto in questa prova, ma usa lo stesso meccanismo e non ne dimostra una garanzia generale. Nessuna tolleranza allargata né riga originale chiusa.

L’utente successivamente sceglie di concentrare il consolidamento sui millisecondi, mantenendo aperta la strada aiµs. Conservare orologio/ISA/richieste inµs, senza arrotondare o eliminare funzioni esistenti. R1 rimane esperimento disattivato, **non promosso come soluzione qualificata**. Prossimo lavoro: definire il perimetro del contratto1ms, individuare gli outlier sul tempo effettivo di scadenza/ripresa e valutare il costo di calcolo; poi prova600/eventi/carichi e regressioni di consolidamento prima di default/main/tag. Precisioneµs e sequenze hardware restano evoluzione separata. LEDaddressable: nessuna prova di un driver elettrico in questa campagna.

## Risorse e verifiche

R1B:312Bdata/BSS,7312Btesto aggiuntivo di cui316BIRAM, configurazioneSDK identica. CodiceIRAM occupa memoria interna e viene indicato separatamente dai dati statici. Sul banco:delta netto heap interno di inizializzazione248B, IRQ effettivamentecore1; nessuna allocazione prevista nel percorso a regime. Questo delta non è una misura del picco di tutte le funzioni. WatermarkRuntime13256Bsu16377B osservabili (16KiB allocati), pausa separata0,1777s, core ripresi. A:13208B/0,1722s. Non trasferire queste misure a periferiche/carichi non provati.

9gruppi normaliON+9ASan/UBSanON passati (scheduler20casi,6nuovi);9gruppi normaliOFF passati. GuardieSDK/compiler/IRAM/checksum/budget passate. Errori precedenti del testPause corretti prima delflash, con test conservato. AppleClang17ASan si bloccava prima delmain: non fu un pass; ricostruito conAppleClang21 già usato nel banco, senza disattivare sanitizer,9/9passati. Nessuna nuovaCI o suite integrale/nativa/four-SDK attestata.

Prima fixture:registratore partiva dopo alcuni campioni perchéStart attendeD16; warmup corretto. Due Start di fixture concorrente rifiutati per proprietario topic sbagliato (IO_NOT_DECLARED→PRG_TRIAL_FAILED), corretto solo il programma di prova. Pulizia verificata prima dei caricamenti. Riepilogo inpreflight-environment.json; nessun fallimento reinterpretato come risultato di precisione.

## Riproduzione e stato finale

Eseguireverify.py per ricontrollare hash, conteggi e quantili dei record acquisiti: non è una simulazione né un nuovo test fisico. Programmi/mappe inclusi. JSONbuild/source-manifest identificano il candidatoB844d3741…; candidatoAa9004b3f… conservato separatamente. Binari*-records sono pubblicazioni dei programmi, non dumpRAM/NVS/flash. Snapshot grezzi/debugger e backup rimangono privati.

Ripristinato riferimento esatto25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91 con confermaSDK,boot210.60s stabili,31campioni,30,129%CPUaggregata a riposo; prova programma10s e comandiFREE/capture invalida passati. Stop/Delete,Empty/Idle,16righe isolate. Nessun nuovo readbackflash/journal completo attestato. Sessione27chiusa a finecampagna; vedereclosure.json. Nessun tag/main o R1attivo lasciato sulla scheda.
