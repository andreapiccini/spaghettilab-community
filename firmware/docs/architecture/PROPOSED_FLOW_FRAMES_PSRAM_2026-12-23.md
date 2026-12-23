# DEC-FLOW-FRAMES-PSRAM-20261223 — esperimento approvato

## Dato corretto

TOPIC_MEMORY_USED pubblica il massimo fra occupazione heap interno e PSRAM, non la sola PSRAM. Nel test radio il log SYS_OUT_OF_MEMORY riporta arg1=0: è pressione interna. Il95,65562% non può essere usato per calcolare un deficit PSRAM. Con il pool interno misurato239911B, circa1573B sono il deficit nominale per la sola soglia95%; non includono il margine per nuove connessioni e periferiche. Le precedenti attribuzioni alla PSRAM sono errate e da conservare soltanto come cronologia corretta.

## Intervento candidato

flow_channel.c mantiene due sbb_Frame statici, request e reply, da4752B ciascuno. Sono usati nel task Comm e dai produttori di risposte tramite il mutex reply_lock; i buffer wire, le code, gli ingressi IRQ e gli oggetti DMA restano distinti. Proporre un'unica riserva persistente PSRAM da9504B prima di pubblicare il canale, con circa9500B di recupero interno netto. Un solo slot aggiuntivo dell'allocatore startup-owned (totale7/8).

Mantenere gli stessi due oggetti e la stessa proprietà: request solo Comm, reply con il lock attuale, nessuna condivisione aggiuntiva o riduzione di capacità. Nuovo flag defaultOFF. Wire, autenticazione, pairing, permessi, priorità, code, messaggi e numeri di richieste restano invariati. Chiave hardware e archiviazione protetta non coinvolte.

## Audit necessario prima del codice

Verificare tutti i produttori/consumatori di flow_receive_scratch e flow_reply_acquire, i percorsi USB/CAN/radio e le assunzioni esp_ptr_internal. Verificare che gli handler copino gli argomenti prima del rilascio del buffer. Per flash/OTA e periferiche, controllare che i dati in PSRAM vengano copiati nei buffer interni richiesti dall'SDK; non trasferire oggetti DMA/ISR né cambiare le protezioni.

Inizializzazione atomica: una sola allocazione per entrambi i Frame, prima del lock e dei callback; fallimento lascia il canale inutilizzabile senza dereferenziare puntatori nulli. Verificare anche i percorsi di errore di avvio e i getter chiamati prima dell'init. Logical reset e riconnessione non liberano o riallocano la memoria. Rilascio soltanto su init fallita, come previsto dai test.

## Verifica e rischi

Accessi PSRAM e trasferimenti verso flash possono aumentare latenza o richiedere staging interno. Non promettere il recupero netto senza build e prove. Prima dell'adozione: regressioni Flow/codec/duplicati, errori init, storage/OTA e radio; sulla scheda memoria, recorder/ADC, timer e due radio con dati e acquisizioni. Fermare se qualsiasi heap supera95%, se emergono errori o nuove latenze fuori contratto. Nessuna soglia allargata o funzione disabilitata.

Rollback: flagOFF e immagine46db6e congelata, normale OTA/SDK. Nessuna eFuse, erase, modifica chiavi o release. La proposta richiede conferma esplicita: cambia collocazione e durata di dati condivisi secondo AGENTS.md. Non è già implementata né garantita.

## Approvazione e verifica del percorso flash

Andrea approva esplicitamente il23dicembre2026 («ok») dopo la proposta concreta dei due buffer da9,3KiB. ESP-IDF5.5.4 esp_flash_write verifica esp_ptr_in_dram/supports_direct_write e per sorgenti esterne copia32B alla volta in temp_buf interno prima di disabilitare la cache. Il percorso hal_storage_write/esp_partition_write conserva quindi il supporto PSRAM. Le richieste restano valide per la durata del dispatch sincrono; firmware_update/firmware_writer_chunk scrive il chunk nello storage sincronicamente prima della finalizzazione asincrona. Nessun callback ISR usa questi Frame.
