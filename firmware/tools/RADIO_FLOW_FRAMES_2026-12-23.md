# Radio e RAM: checkpoint del23dicembre2026

## Risultato

**PASS dello screening Wi-Fi STA + Bluetooth BLE attivi per60,526s**, dopo quattro catture ADC. Massimo di `TOPIC_MEMORY_USED`: **93,707275%**, contro95,655617% del tentativo precedente. Nessuna soglia modificata, nessun riavvio, contatore crash0 e archivio diagnostico invariato. Si tratta di radio entrambe READY: **non** è ancora una prova di traffico TCP/GATT simultaneo o acquisizione mentre entrambe trasmettono.

Immagine BIN **0cbf2494ddd55d1f20f37b538cfb8dd22efd51ce1e580d5e74276f1f0079b186**,1435600B, boot424, SDK confermato. Una scheda UID0x1c2904c21524 senza U77, sola USB nativa, nessun carico esterno. ESP-IDF5.5.4, CPU240MHz. Codice sorgente prima del commit:6e5ceab + hash per file nel manifest, immagine congelata e codice corrispondente; le sole nuove prove host sono state aggiunte dopo il congelamento. Variante sperimentale, nuovi flag defaultOFF; nessun tag/release o integrazione main.

## Correzione del precedente resoconto

Il valore di rete12 non indica la sola PSRAM: Health pubblica il massimo fra occupazione heap interno e PSRAM. Nel fallimento95,655617%, `SYS_OUT_OF_MEMORY`3331 ha `arg1=0`: **RAM interna**. La precedente stima13,43KiB di PSRAM mancante è errata. Sul pool interno precedente239911B il deficit nominale per la sola soglia95% era circa1573B, senza margine di carico. I documenti precedenti hanno una rettifica; i dati grezzi restano intatti. Non attribuire a uno specifico pool il nuovo93,707275% senza una misura separata.

## Modifiche approvate

- Recorder:43690record e16segnali invariati; timestamp/value8B più indice4bit separato, sotto lo stesso lock. Riserva nominale371365B invece393210B, recupero21845B PSRAM teorici. Sull'immagine46db la prova sola non risolveva il limite interno. Test ASan con16indici e giro completo dell'anello PASS; prova fisica3segnali/60record/cursor/riuso PASS. Il giro fisico50000record è preparato ma **non eseguito**.
- DEC-FLOW-FRAMES-PSRAM-20261223, approvato con «ok»: soltanto i due Frame di richiesta e risposta Flow in una riserva persistente PSRAM9504B, settimo proprietario su8. Stessi mutex, proprietà, capacità, protocollo, autenticazione e durata del dispatch; ingressi DMA/ISR rimangono interni. Fallimento init non espone buffer utilizzabili e consente retry. Rollback flagOFF o immagine46db congelata.
- Audit flash: ESP-IDF `esp_flash_write` copia sorgenti non direttamente accessibili in scratch interno32B prima della cache disabilitata. `firmware_writer_chunk` consuma i byte sincronicamente. La nuova immagine ha passato caricamento pacchetto e catture; OTA in uscita da questa nuova immagine resta da provare nel consolidamento.
- Restano i recuperi già approvati di Registry/Discovery, FIFO sampler e metadati compatti; nessun cambio di stack, frequenze, limiti o buffer delle radio in questo intervento.

## Memoria effettivamente misurata

| Assetto a radio spente | RAM interna ordinaria libera | PSRAM libera |
|---|---:|---:|
|46db, avvio|89635B|188624B|
|0cbf, avvio|99139B|178892B|
|46db, dopo attività e stopradio|66695B|181320B|
|0cbf, dopo ADC e prova radio/stop|76179B|171700B|

**Recupero interno fisico all'avvio9504B**; linker9496B statici netti recuperati. L'allocatore e le differenti storie warm spiegano perché non attribuire ogni differenza calda al solo buffer. RTC7788B separati, non sommarli al margine DMA. Non sono misure di CPU o margine sotto traffico intenso. Il margine sotto95% nel minuto è1,2927punti, non un'autorizzazione a impegnare tutta la memoria residua.

## Verifiche terminate

- Build SDK e controllo immagine/hash/HMAC hardware presente,22funzioni IRAM entro8KiB invariati: PASS. Il primo controllo host conservava il vecchio intervallo statico prima dello spostamento: compilazione riuscita ma assertion di profilo respinta a-69264B; aggiornato l'intervallo coerente con9504B approvati e ripetuta la verifica. Non è stato caricato un candidato non verificato.
- Avvio/identità/conferma SDK, riavvio previsto soltanto per installazione: PASS.
- ADC10kS/s:1000,1000,10000,1000 campioni, dimensioni e riuso: PASS; non accuratezza analogica.
- Due radio READY per60,526s: PASS, massimo heap93,707275%, boot/archive invariati e stop controllato PASS.
- ASan/UBSan: **5/5 gruppi PASS** (`flow_channel`, `message_codec`, `firmware_update`, `radio_flow`, `recorder`), inclusi fallimento allocazione Frame, nessuna memoria trattenuta e retry. Non suite completa.
- Stato finale: VM ferma,16righe isolate, radioOFF, associazione conservata, boot424/crash0, archivio24/405 invariato. Owner91 chiuso dopo il comando24; nessun job di test lasciato attivo.

## Ancora da fare

Traffico TCP e GATT sul nuovo profilo, radio accese insieme ad acquisizioni e nei due ordini di avvio, programma complesso/verificatore sotto pressione, cattura digitale che richiede32256B DMA (rischio evidenziato da CLAUDE-050/051), riavvii/riconnessioni/OTA e stabilità prolungata. Nuova misura timer su0cbf: non eseguita stanotte; il precedente40,148us/max351us riguarda ae01. Nessuna dichiarazione «tutte le funzioni provate» o chiusura RAD-02/03.

Dati e script selezionati: [evidenze](evidence/2026-12-23-radio-flow-frames/README.md). Credenziali, chiavi hardware, dump seriali e binari non sono pubblicati. Continuare da [istruzioni di ripresa](RESUME_2026-12-23.md).

## Consegna del checkpoint

`git diff --check` sul codice corrente PASS. Sullo staging complessivo segnala soltanto una riga vuota finale in due snapshot CMake storici (`r2-causal-registry-ablation` e `r2-causal-timing`): conservati esatti per non alterare le evidenze congelate. Materiali esterni di Claude e patch di sviluppo non applicata restano locali, fuori dal firmware pubblicato. Il file generato `.dsdl-inputs` preesistente resta non incluso. Controllo esatto password/codice pairing: nessuna corrispondenza nei file da pubblicare. Nessun risultato CI attribuito al nuovo commit.
