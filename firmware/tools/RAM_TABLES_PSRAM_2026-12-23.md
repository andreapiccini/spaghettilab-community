> **Rettifica23dicembre2026:** `TOPIC_MEMORY_USED` è il massimo fra occupazione heap interno e PSRAM. Nel fallimento simultaneo95,65562% il log3331 riporta `arg1=0`: è **RAM interna**, non PSRAM. La precedente attribuzione e la stima13,43KiB PSRAM sotto sono errate e conservate come cronologia. Con pool interno239911B il deficit nominale per la sola soglia è circa1573B, senza margine di carico. Il recupero recorder resta valido, ma non risolve da solo questo limite. Nessuna qualifica radio simultanea da quei risultati.

# Tabelle in PSRAM: risultati del 23 dicembre 2026

## Stato verificato per riprendere

Una Spaghetti LAB, UID `0x1c2904c21524`, solo USB nativa, nessun dispositivo esterno. Immagine **ae01c8a8a53a9c8363ec563d5d5cfb7a89900382ad56dca37e3549e792d784ff**, confermata dal SDK; boot **422**, contatore crash **0**, VM ferma, 16 righe isolate, radio entrambe **OFF**, associazione conservata e archivio diagnostico invariato. Owner USB esclusivo: `work/runtime-usb-preflight-session91-2026-12-23/session_91.py`, processo exec39813; ultimo comando10 completato. Non aprire un secondo client seriale. Nessuna eFuse, erase, modifica chiavi, push, merge o tag.

La variante è ancora sperimentale; tutti i nuovi flag sono OFF per default. Riferimento precedente a866 congelato. La cache SDK contiene ae01 ma non va caricata senza manifest e profilo esplicito. I segreti restano soltanto in `work/v1-radio-home-2026-12-23/private/`, mai nelle evidenze Git.

## Modifiche approvate

DEC-RAM-TABLES-PSRAM-20261223 approvata dall'utente con «si» dopo il piano esplicito.

- Registry: 32 dispositivi, 32 richieste e128 token raw trasferiti in un blocco PSRAM persistente riservato all'avvio. Header, lock, contatori ed epoch interni.
- Discovery: 32 slot, vista e topologia attesa in un secondo blocco persistente. Stessi snapshot, UID, versioni, lock e capacità.
- Nessun buffer DMA o ISR trasferito. Nessuna modifica a task, priorità, stack configurati, frequenze, precisione dei timestamp o protezioni. I precedenti recuperi di recorder/metadati/FIFO restano attivi. Controller Bluetooth in flash sempre OFF.
- La prima implementazione tratteneva7424B se un passo successivo dell'inizializzazione Registry falliva. Due test preesistenti lo hanno rilevato: corretto il codice, senza attenuare i test. R2 rilascia il nuovo blocco e azzera i puntatori; Discovery applica lo stesso rollback su errore successivo. Le tabelle restano riservate fino al reboot soltanto dopo inizializzazione riuscita.

Guadagno statico verificato dal linker: **15096B interni**. Nuove tabelle PSRAM15104B nominali, oltre all'overhead dell'allocatore. Stesso layout coerente in tutte le11unità di traduzione interessate. Binario1435632B, **137232B liberi nello slot applicazione**, controllerflash escluso.

## Prove fisiche

| Prova | Risultato |
|---|---|
| Avvio e identità | PASS, SDK confermato, boot422 |
| Acquisizioni ADC10kS/s | PASS:1000,1000,10000,1000 campioni, wrap e riuso |
| Recorder3 segnali | PASS:60 record, suffisso esatto e nuova registrazione |
| Inventario locale | PASS:5snapshot, UID e indice locale corretti |
| Timer1ms per60s | PASS in questa prova:34399 attese, media extra40.148us, max351us, zero anticipi o oltre+1ms |
| WiFi e BLE insieme | Avvio entrambi LISTENING, ma **prova NON superata** per soglia PSRAM |

PSRAM durante entrambi: **95.65562%**, quindi stop immediato e controllato secondo D59=95%. Nessun blocco, nuovo boot o crash in questa prova. Non sono stati eseguiti i dati TCP/BLE simultanei o uno stress: non attribuire questa qualifica al solo LISTENING. Servono circa **13749B/13.43KiB** in più per la sola soglia, più un margine da verificare sotto carico.

Observer BLE: step8, xTaskCreate riuscita1, HAL0, sync2/error0. DMA primaBLE37427B, blocco31744B, minimo storico2695B. Quest'ultimo deriva dai minimi dei singoli heap ed è stato acquisito durante startup: **non è la RAM interna libera attuale sotto carico**. Da misurare nuovamente dopo aver risolto il margine PSRAM, anche durante dati e acquisizioni.

Memoria a radio spente: prima delle prove **89643B interni ordinari e172240B PSRAM**; dopo driver/ADC/recorder/timer e stopradio **66699B interni e164936B PSRAM**. RTC7788B separati, non sommarli ai margini DMA. Le differenze cold/warm includono allocazioni SDK mantenute.

Il vecchio picco timer20.6ms su a866 non si è riprodotto su ae01; non dichiarato risolto o causalmente eliminato dalle tabelle. CAN multi-scheda e periferiche reali restano da collaudare.

## Regressioni host e USB

ASan/UBSan: device_registry,device_commands,remote_commands,topology_discovery,topology_apply **5/5 PASS** dopo correzione. Aggiunta anche una prova di Discovery con fallimento prima/dopo la riserva tabelle, nessuna vista pubblicata, memoria rilasciata e retry riuscito: PASS. Sono regressioni host, non prove CAN fisiche.

Primo upload8f19 terminato ma HelloUSB non confermato: evidenza fallita conservata. Dopo ricollegamento il debugger ha identificato8f19 e misurato82503B interni,180916B PSRAM; USB poi ancora senza risposte. Conservati tentativi read-only, un resetdebug mirato e un reset del solo dispositivo USB verificato per seriale/porta2.1: non sufficienti. Nessun reset di hub/controller o ESPcamera. Dopo un secondo ricollegamento, preflight host breve con identità/Standby/righe e porta mantenuta aperta, uploadae01 e tutti i controlli riusciti. Non attribuire causalmente la stabilità al nuovo preflight: problema USB ancora da sorvegliare. Owner91 ora stabile.

## Prossimo piano, non implementato

[Indice recorder a4bit](../docs/architecture/PROPOSED_RECORDER_NIBBLE_STORAGE_2026-12-23.md): altri21845B/21.33KiB PSRAM senza togliere record o precisione. Stima profilo attuale94.61%, soltanto~8KiB di margine rispetto al95%: non garantisce dati/carichi futuri. Prima serve approvazione del nuovo layout privato, poi prove di integrità, CPU/timer e radio sotto carico. Non aumentare soglie o diminuire capacità.

Evidenze pubbliche: `tools/evidence/2026-12-23-ram-tables-psram/`. Piano approvato: `docs/architecture/PROPOSED_RAM_TABLES_PSRAM_2026-12-23.md`.
