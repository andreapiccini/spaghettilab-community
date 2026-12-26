> **Ripresa26dicembre completata:** USB recuperata, avvioB verificato dall’hashELF. Fast-tail realmente provato: normale7,824µs medi/85max, flash9,181µs medi/1831max. Copiati266B nellaRAMinterna, confermati dopo la misura. Nessun anticipo o crash,8casi programmaPASS. Variante nonadottata. Riferimento3ca ripristinato con confermaSDK e guardia10s, boot650/crash0/16FREE/radioOFF/programma vuoto. Le precedenti sezioni «non caricato» e «USB bloccata» sotto descrivono lo stato storico prima della ripresa.

# Timer durante le scritture flash: esiti del secondo confronto

Aggiornato il26 dicembre2026. Il checkpoint normale `4f426c8` è già pubblicato sul ramo `firmware/cpu-diagnostic-counters`. Il riferimento misurato `3ca9da3f…` resta congelato: **72.769 attese, media aggiuntiva7,660µs, massimo96µs, zero oltre100µs**, su due finestre normali da60s. La media sotto10µs è stata raggiunta in questo assetto; non è una garanzia per ogni carico.

**Le nuove varianti flash non sono adottate.** Nessuna soglia, frequenza, capacità o protezione è stata ridotta. Il prossimo candidato è compilato ma non è stato caricato: l’accesso USB è interrotto.

## Metodo e interpretazione

Tutti i tempi sotto sono microsecondi **aggiuntivi rispetto alla scadenza richiesta**. Un extra1496µs su un’attesa da1ms corrisponde a2,496ms complessivi, non1,496ms.

La fixture è sempre `histogram.sbp`, SHA256 `d1f620393d46a5298b9dc9dd066fe906204c2648f22553a91d8904f32731bbd0`: attese relative di1ms e un secondo programma di calcolo/publish. Non è un timer periodico cadenzato a1kHz. Il dispositivo misura60s; il PC continua a drenare la porta. I primi5s di trial sono inclusi, così come i casi già scaduti prima di wait. Anche la finestra normale include le ordinarie scrittureNVS di conferma: «normale» significa senza i tre upload concorrenti aggiuntivi, non assenza assoluta di operazioniFlash.

Wi-Fi e Bluetooth sono READY: **non** è traffico dati simultaneo né acquisizione ADC concorrente. Lo stress è costituito da tre upload parziali nello slot inattivo,131072B dichiarati e primo chunk512B. I trigger host15/30/45s dopo StartACK corrispondono circa a20/35/50s MCU. Non si eseguono deploy o Start automatici; slot e digest attivi restano invariati. La preparazione con gli8casi programma/rollback porta entrambi gli slot nello stato dichiarato. Il confronto non congela lo stato fisico/NVS della flash: le variazioni di un singolo minuto non dimostrano una distribuzione assoluta.

## Finestre normali senza sonda

| Variante | Campioni | Media extraµs | Maxµs | Oltre100µs |
|---|---:|---:|---:|---:|
|3ca, due finestre|72769|7,660|96|0|
|A, auto-suspendSDK|35427|8,460|127|12|
|B, anche status-checkSDK|35450|7,803|113|1|
|Casi locali brevi inIRAM|36016|8,732|104|1|
|Rilascio mapping ritirate|35204|7,872|104|1|
|TabelleVM inDRAM|35456|7,786|80|0|
|Bytecode inPSRAM|35504|7,830|108|1|

## Finestre con tre scritture flash, senza sonda

| Variante | Campioni | Media extraµs | Maxµs | Oltre100µs | Oltre1ms |
|---|---:|---:|---:|---:|---:|
|3ca, controllo|36216|10,891|18942|66|53|
|A, avvio fresco|35119|10,469|3135|74|28|
|A, entrambi gli slot preparati|35125|10,588|3905|63|30|
|B|35262|8,726|1496|49|13|
|Casi locali brevi inIRAM|35848|9,895|2025|56|14|
|Rilascio mapping ritirate|35040|9,242|1812|50|21|
|TabelleVM inDRAM|35277|9,092|1857|58|19|
|Bytecode inPSRAM|35321|9,213|1810|61|22|

Nessun anticipo o crash osservato nelle finestre. Nel controllo3ca una attesa risultava già scaduta prima di wait: è conservata. Tutte le nuove varianti hanno passato gli8casi fisici su upload/sessione/snapshot/rollback/riconnessione ferma. B è il migliore massimo flash osservato in questo gruppo, ma resta oltre100µs e il suo normale ha uno sforamento: non è promosso come nuovo riferimento.

## Cosa hanno chiarito le sonde

- MINI:34456eventi,4IRQ non corrispondenti conservati. Nel picco2527µs, IRQ a−68µs dalla scadenza, poi2590µs fino alla ripresa e5µs fino al valore originale del clock. L’IRQ arriva in tempo; quel campione rallenta prima della ripresa.
- MINI-opcode:34082eventi,9IRQ non corrispondenti conservati. Nel picco1833µs, IRQ−65µs,1893µs fino alla ripresa,5µs fino al clock. Il marcatore è STORE_L. Indica l’istruzione in corso, non dimostra da solo quale accesso o lock abbia causato l’attesa. Spostarne il percorso breve inIRAM non è bastato.
- SDK-CACHE-PROBE:123chiamate osservate e **zero invalidazioni reali** nella variante con mapping ritirate; il timer raggiunge comunque1968µs. Il massimo wall della funzioneSDK è203µs, a+5,019515s, mentre il massimo timer è a+35,142473s. In questa finestra le invalidazioni non spiegano il picco maggiore. Il wallSDK include eventuale preemptionCore0: non è CPU pura.
- CopiaPSRAM effettivamente attiva:266B, errore0. Non elimina il picco: il bytecodeFlash non è l’unica possibile causa. Metadati e funzioniC restanoFlash; PSRAM è ancora memoria esterna. Non assegnare una causa definitiva al solo confronto.

Le sonde non sono qualifiche: aggiungono lavoro. Dopo ogni letturaJTAG sono stati richiesti normaleOTA e confermaSDK prima di altre misure. L’ultimo ritorno è incompleto, come descritto sotto.

## Costi e tentativi scartati prima del caricamento

Lo spostamento dell’intera run_local con due file Size richiedeva8579/8192B; respinto. Le prime sonde opcode richiedevano8317 e8221B; non caricate. Il limite8192 non è stato aumentato.

La variante dei casi locali brevi usa8127B selezionati e+512B di sezioneIRAM, senza nuovaDRAM. Non migliora il flash. Il rilascio mapping non aggiungeRAM ma non migliora il criterio. Le tabelle costano1892B DRAM senza risolvere il flash: costo non adottato. La copiaPSRAM costa il bytecode effettivo più overhead di allocazione, mantiene un fallback e resta sperimentale; richiede prove dedicate di lifetime prima di una futura adozione.

## Prossimo candidato: sola coda interna non assegnata

`SBB_EXPERIMENT_VM_CODE_FAST_TAIL`, defaultOFF. Usa soltanto la parte non assegnata degli esistenti4096B fast_buffers: i buffer utente vengono assegnati prima e mantengono tutta la capacità. Se il bytecode non entra, il programma resta utilizzabile con il percorsoFlash. Non è una promessa di precisione uguale per tutti i progetti.

BIN SHA256 `364416114e5460ea5672157caa789279ef2d90cae78be750fa61dcf1a4a37147`,1442128B. **NON CARICATO, nessuna misura fisica.** Budget selezionato7787/8192B, delta sezioneIRAM0, deltaDRAMnetto8B(12B di witness con variazione degli allineamenti), nessun heap/PSRAM nuovo. La fixture dovrebbe copiare266B. AuditLED e buildSDK completati.

Sei suite native conUBSan passate in1,81s, incluse due nuove prove su bufferutente completo4096B/fallback e16cicliLoad/esecuzione/Unload con bufferparziale. Non attestano tempiMCU. ASan non ha raggiunto main a causa di un blocco del runtime host nella propria inizializzazione: nessun PASSASan dichiarato.

## Blocco USB e ripresa

Owner148 ha completato i comandi1–40. Il ritornoB al41 ha terminato il trasferimento e selezionato il trial, ma Hello e la confermaSDK non sono arrivati. Il logROM mostra reset software e caricamento dell’app a0x20000; ciò non identifica da solo ilBIN avviato né conferma il trial. Anche la successiva connessione esclusiva di sola lettura(owner149) non risponde. Entrambe le porte sono chiuse, nessun altro caricamento accodato.

Ultima immagine verificata: copiaPSRAM `6c3e3adf…`; B `1e271fb8…` è soltanto il ritorno richiesto, **non attestato in esecuzione**. Ultimo stato letto prima di quel ritorno: Standby, programma vuoto,16righeFREE, radioOFF. Non attribuirlo allo stato successivo al reset.

Dopo il ricollegamento fisicoUSB: nuova identificazione/read-only di UID/stato/righe/boot; solo con risposta e condizioni stabili ripristinare il riferimento protetto3ca tramiteOTA ordinaria e ottenere confermaSDK. Poi provare il candidato fast-tail60s normale/flash. Nessun caricamento su Hello senza risposta, nessun resetUSBglobale o intervento sul dispositivo camera estraneo. Dettagli operativi in [RESUME_FLASH_TIMING_2026-12-26.md](RESUME_FLASH_TIMING_2026-12-26.md).

## Esito della copia interna — ripresa26dicembre

Identità iniziale B: BIN1e271fb8, boot648/crash0/Standby/16FREE/radioOFF; hashELF corrispondente letto senza modifiche alla flash. Il candidato normale protetto è stato caricato e confermato dall’SDK prima di qualsiasi misura: nessuna prova con watchdogSDK lasciati disabilitati dal debugger.

| Assetto60s | Campioni | Extra medioµs | Maxµs | Oltre100µs | Oltre1ms |
|---|---:|---:|---:|---:|---:|
|Normale|35439|7,824120|85|0|0|
|Tre upload parziali inattivi|35231|9,180977|1831|49|27|

Nessun anticipo, crash o caso already-due. Calcolo concorrente:2407697/2397057 iterazioni osservate rispettivamente; non sono percentuali di CPU libera. Entrambe le radioREADY, non traffico dati/ADC simultaneo. Gli8casi programma/sessione/rollback passano. Rispetto alla precedente finestraB(8,726µs/1496max/13oltre1ms) non si osserva il beneficio richiesto nello stressFlash: non adottare. Non attribuire una regressione universale a due finestre con stato fisicoFlash non congelato.

Il witness dopoStop/Delete/radioOFF attesta266B effettivi,offset0,4096B disponibili e hashELF del candidato; lettura17,38ms, core ripresi. La copia è quindi realmente avvenuta inRAMinterna, non un fallback. Questo esclude che spostare il solo flusso di bytecode sia sufficiente; non identifica ancora la singola funzione o contesa responsabile. Le funzioniC dell’esecutore e altri metadati restanoFlash. La precedente variante di soli handler breviIRAM lasciava invece il bytecodeFlash: eventuale prova combinata richiede piano e misura propri, nessuna somma di benefici teorici.

Subito dopo il witness: OTA ordinaria dell’esatto3ca, confermaSDK, nessun altroJTAG, guardia10sPASS. Stato finale letto: boot650/crash0,nessunfault,Standby/16FREE/radioOFF/programma vuoto. Soglie,frequenze,capacità eprotezioni invariate. Flagfast-tail restaOFF nella preset. Prova fisica completata, criterio picchiFlash ancoraAPERTO; nessunmain/tag/release.
