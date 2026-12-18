# CPU per core senza halt — campagna del18 dicembre2026

**R1 non qualificata: +1,279 punti di CPU aggregata contro il limite approvato di1punto; il successivo ripristinoOTA supera anche il limite30s di End.** Dati raccolti e integri; nessuna ottimizzazione CPU o qualifica integrale del firmware dichiarata. Baseline343 ripristinata e riletta dopo recuperoSDK,slot1/seq14/SDKVALID,60,343s finali stabili. [Esito finale](evidence/2026-12-18-cpu-profile/final-summary.json),[ricevuta di recupero](evidence/2026-12-18-cpu-profile/restoration.json).

## Risultato misurato

Scheda soloUSB,senzaU77/CH446,nessun programma utente,Idle1/righe libere,nessun carico,sensore esterno o peerCAN. Nessun debugger e nessun halt durante le raccolte. Entrambe le immagini hanno completato600s collegati e60s senzaFlow,con un soloHello nel segmento attivo e nessun nuovo archivio di guasto.

| Misura | Baseline343 | DiagnosticaR1 |
|---|---:|---:|
| Durata attiva |600,370s|600,615s|
| SenzaFlow |60,011s|60,001s|
| CampioniStatus |301|301|
| CPU aggregata media |73,8837%|75,1628%|
| Minimo/massimoStatus |69–74%|75–76%|
| Memoria usata,peggiore pool |94,973564%|94,973564%|

Differenza osservata **+1,2791punti**: fallisce il controllo dell’osservatore. Non chiamarla miglioramento né costo puro delle singole istruzioni diagnostiche: il confronto riguarda due immagini e include layout/metadati differenti. Gli argomenti del compilatore dei moduli caldi e dell’SDK sono stati riconciliati; differisce soltanto la versioneFlow derivata dai tag,oltre al flag diagnostico e ai percorsi di build.

| Core nella R1 | Occupato medio pesato | Libero medio |
|---|---:|---:|
|0,servizi di sistema|99,7841%|0,2159%|
|1,Runtime,programma utente fermo|49,9557%|50,0443%|

Il core1 esegue lavoro del Runtime anche senza bytecode utente. Il task chiamatoSystem,LED,Comm,CAN,Safety e il workerI2C sono sul core0. Non esiste una percentuale universale normale da adottare: quasi100% sul core0 lascia poco margine. Il requisito originale CTX-01/2 rimane **sotto5% aggregato**,non è stato modificato.

## Cosa fanno i servizi

Nel segmento effettivo:600168timer e912016completamentiPower,zero altri eventi e zero timeout Safety; circa **2519,602 valutazioniSafety/s**. Power:456036coppieV/I,**759,800coppie/s**,zero errori. Durata trascorsa della coppia:media1225,182µs,massimo2223µs.

Una coppia comporta due completamenti; non tutte le valutazioniSafety ricevono un campione nuovo. Questo fatto non autorizza a saltare verifiche o cambiare il filtro10ms. Il tempoPower comprende I/O,attese e preemption: non è tempoCPU puro,WCET o misura isolata del costoI2C. I vecchi dati per task rimangono separati in [CPU_PER_CORE_2026-12-18.md](CPU_PER_CORE_2026-12-18.md).

Avvii separati da preservare:il primo minuto dopoOTA mostra6errori del contatorePower nella prima finestra,terminata a2179ms;dopo rilettura/resetSDK il preludio della successiva campagna ne mostra3,sempre nella prima finestra a2179ms. Non compaiono nel segmento a regime. Non è provata la causa né la loro assenza nella baseline non strumentata; non dichiarare per questo qualificato ogni comportamento di avvio.

## Integrità e delimitazione

Snapshot proprietari Safety/Power e campionatoreHAL indipendente da `hal_cpu_load`. Record esistenti16B,IDF070..F077,senza nuovi serviziFlow. All’inizio vengono conservati e drenati i log preesistenti; unPong del protocollo esistente fornisce l’ancora del segmento. Nel risultato a regime entrano solo finestre complete iniziate dopo quell’ancora. Non si cancellano errori di avvio:sono nei file di preludio.

Safety300finestre/600167848µs;Power300/600205329µs;CPU285/599988715µs. Nessuna perdita di trasporto o incoerenza nel segmento attivo. Sequenze,proprietario,sorgente,tempo,wrap e payload sono verificati dal [decoder](cpu_profile_decode.py). Il timestampms limita la delimitazione al millisecondo; i deltaHAL e le durate restano inµs. I contatoriIdle sono accountingSDK,non un profiler separato degli interrupt.

[Manifest e dati numerici](evidence/2026-12-18-cpu-profile/campaign.json),[esportazioni e hash](evidence/2026-12-18-cpu-profile/exports.json),[stream diagnostico](evidence/2026-12-18-cpu-profile/active-records.bin),[decodifica indipendente](evidence/2026-12-18-cpu-profile/decoded-active-stream.json). Le esportazioni contengono solo gli ID diagnostici; catture USB complete e backup rimangono privati.

## Sorgente,immagini e controlli

CodiceR1 `b48c5d996b3e52318960aade53056d039a3387d6`,ramo `firmware/cpu-diagnostic-counters`. Approvazione DEC-CPU-DIAGNOSTIC-20261218 registrata prima del codice. FlagOFF per default; varianteON temporanea,non promossa a firmware operativo.

- Baselinefisica0.0.0,1439744B,SHA343f6ff347fc20cc31d76bdb07a21c279a6ba028945c77017451c93ef8d3673c.
- R1Flow1.0.0,SDK `v1.0.0-222-gb48c5d9-dirty`,1441136B,SHA1ef57b6cbee575b078a96f7a3e7d3f8f251d4b15906377ab40e233d4f47e8cf0. La versione deriva dai tag esistenti del repository:nessun tag cambiato,nessuna release creata;identificare le immagini con l’hash.
- ESP-IDF5.5.4,commit735507283d5b2f9fb363a1901172dbd9e847945d,sorgentiSDK non modificati. Configurazioni risolte identiche alla baseline,240MHz e contatoriESP_TIMER inµs. Confrontati gli argomentiOFF/ON di1238–1240unità comuni per profilo:uguali salvo flag e directory.
-156gruppiSIM normali,156ASan/UBSan,38nativi normali e38sanitizzati passati. Nella prima esecuzione8gruppi erano bloccati dalle connessioni locali;rieseguiti con accesso appropriato,tutti passati senza modificare i test. RuntimeASan controllato con programma valido e vero overflow rilevato.
- Quattro profiliSDK board/bench/demo/usb_echo,OFF eON,tutti costruiti. Immagini e IRAM controllati. Tre casi di trasferimento/readback dell’immagineR1 tramite il vero codecFlow e storageSIM passati:sono controlli software distinti dalla prova fisica.
- Statica interna aggiuntiva board112B,limite256B;nessun nuovo heap/task/stack/coda/buffer. Frame compilati nuovi:SafetyReport32B,PowerReport32B,CPUReport64B,aritmeticaHAL80B;HALread32→48B. Sono frame singoli,non picchi stack fisici. Nessuna nuova misura dei watermark o dei byte liberiDMA/8bit;la telemetria di memoria è solo la percentuale del peggiore pool.

[Software](evidence/2026-12-18-cpu-profile/software.json),[SDK e dimensioni](evidence/2026-12-18-cpu-profile/sdk.json),[stack compilato](evidence/2026-12-18-cpu-profile/stack-frames.json),[CI50269038418](https://github.com/andreapiccini/spaghettilab-community/actions/runs/50269038418):defaultOFF,156SIM/38POSIX/1demo eboard verdi,artefatti realmente scaricati e hash/formato verificati. L’immagineCI64c010f8 è distinta e non installata.

## Tentativi,USB e ripristino

Backup privato4MiB prima delle prove,SHA1e775d9b7b2e04fa3a0db92510637a3c448891895ba2906de74cf51e2a80012a. Baseline1 si ferma prima dei comandiFlow perché lo script pretende una nuova riga di avvio;baseline2 non riceveHello. Nessuna diagnostica ancora installata in quei tentativi. InventarioMAC+porta,un solo reset hostUSB mirato,nessun claim/detach o debugger. Rilettura baseline343/seq12SDKVALID e60,311s stabili,archivio516:recupero verificato. Baseline3 è la misura positiva descritta sopra;conservati entrambi i fallimenti iniziali.

OTA R1:2815ACK,665,669s complessivi,Begin40,042s/60s,End27,487s/30s,notifica positiva e60,179s stabili. Rilettura indipendente SHA1ef57b6c,slot0/seq13/SDKVALID,altri60,501s stabili,archivio516. Nessun halt o protezione allargata per ottenere questi esiti.

**Ripristino finale concluso tramite recuperoSDK,non tramite un EndOTA riuscito.** Il tentativoOTA ha ricevuto2812ACK,Begin53,679s/60s,ma End non ha risposto entro30,001s:prova fallita,non trasformarla in successo. Un controlloFlow successivo mostra ancoraR1/Idle1,righe libere earchivio516. Riletta indipendentemente la baseline nello slot1:SHA343 esatto e formatoSDK valido;journal ancora13/slot0VALID. È stata poi selezionata la baseline con lo strumento ufficialeSDK `otatool switch_ota_partition --slot 1`,senza riscrivere applicazioni. Rilettura finale:baselineSHA343 esatto,slot1/seq14/SDKVALID,60,343s normali,programmaEMPTY/Idle1,tutte le righe libere/isolate,archivio516 invariato. Nel journal sono cambiati soltanto la sequenza e il relativoCRC nello slot previsto;nessuna applicazione riscritta dallo strumentoSDK. Il recuperoSDK non certifica il successo di EndOTA o di un boottrial. Nessuna portaUSB o prova di banco lasciata attiva. La R1 è respinta dal controlloCPU;non adottarla. Nessuna riga originale di accettazione o ticket intero viene chiuso. I2C/Safety sul core0 e Runtime vuoto sul core1 restano le priorità;SDKIdle-hook e remote-scan rimangono piani distinti non approvati.
