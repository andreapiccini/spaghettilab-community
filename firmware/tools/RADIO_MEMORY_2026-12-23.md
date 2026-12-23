> **Rettifica23dicembre2026:** `TOPIC_MEMORY_USED` è il massimo fra occupazione heap interno e PSRAM. Nel fallimento simultaneo95,65562% il log3331 riporta `arg1=0`: è **RAM interna**, non PSRAM. La precedente attribuzione e la stima13,43KiB PSRAM sotto sono errate e conservate come cronologia. Con pool interno239911B il deficit nominale per la sola soglia è circa1573B, senza margine di carico. Il recupero recorder resta valido, ma non risolve da solo questo limite. Nessuna qualifica radio simultanea da quei risultati.

# Radio: diagnosi memoria del 23 dicembre 2026

Scheda singola UID0x1c2904c21524, sola USB, senza programma o carichi. Protezione hardware attiva, nessuna variante DEV_STORAGE. Prove di avvio, non ancora prova dati o carico rappresentativo.

| Variante | Prova | Risultato |
|---|---|---|
| Protetta7adc | WiFi AP | ERROR, stop pulito |
| R2 malloc DEFAULT preferisce PSRAM | WiFi AP | ERROR, stop pulito |
| R2 con osservatore | esp_wifi_init | ESP_ERR_NO_MEM257; allocazione DMA/internal1604B fallita |
| R3 aggiunge codice WiFi SDK in flash | WiFi AP | LISTENING60.13s, stop pulito, USB stabile |
| R3 dopo WiFi | BLE | ERROR, stop pulito |
| R3 osservatore BLE, avvio pulito ff606 | BLE | Creazione task host4096B fallita, SYS_OUT_OF_MEMORY3331 |

BLE a freddo boot413: DMA53687B prima, massimo31744B, minimo storico19B. Il minimo storico non identifica da solo il valore esatto al fallimento. Step8 xTaskCreatePinnedToCore restituisce-1; sync non raggiunto, nessun reset BLE. Boot, contatore crash1 preesistente e archivio diagnostico invariati.

R3 WiFi libera18176B IRAM rispetto a R2, con possibile costo di throughput WiFi da misurare. Nessuna riduzione buffer/capacità e nessuna modifica alle22funzioni IRAM del percorso timer. Massima occupazione PSRAM durante WiFi93.805%, sotto il limite95%.

R4 in prova: opzione SDK NimBLE host EXTERNAL, mantenendo buffer MSYS, stack, priorità, core e protezioni. Non dichiarata adottata. Mancano scambio dati WiFi/BLE, pairing/GATT, ADC e timer concorrenti, misure CPU/stack/memoria sotto carico e riuso. Non chiudere collaudi radio o tag v1 sulla sola base di LISTENING. Mac Internet via WiFi: non cambiarne rete senza concordare la prova.

Evidenze pubbliche: tools/evidence/2026-12-23-radio-memory/. Nessuna credenziale inclusa. Piani e rollback: docs/architecture/PROPOSED_RADIO_PSRAM_SDK_2026-12-23.md.

## Esito R4 BLE a freddo

Immagine7118b94, boot414: LISTENING per60.09s, stopOFF pulito; nessun nuovo boot/crash o modifica archivio. Massima occupazione PSRAM94.48147%. Il recupero avvio è verificato; margine al limite95% ridotto. Nessuna prova GATT/advertising/pairing eseguita: scheda non abbinata. WiFi sulla stessa variante in corso, poi dovranno seguire prove di connessione e carico.

R4 WiFi dopo BLE: LISTENING60.08s, functional_pass=True, stopOFF pulito; PSRAMmax93.80970%. Nessun nuovo boot/crash/archivio. Immagine sperimentale7118b94 lasciata sulla scheda, radioOFF e VM ferma, righe isolate; diagnostica temporanea ancoraON. Riferimento7adc congelato per ripristino. Non dichiarare candidata definitiva prima delle prove mancanti.

## Aggiornamento collaudo dati

DatiTCPWiFidomestico e BLEconMac60s superati separatamente; simultaneo fallito per ESP_ERR_NO_MEM in nimble_port_init. Vedere RADIO_HOME_2026-12-23.md per esiti completi e stato di ripresa. Questo risultato sostituisce le precedenti note «scambio dati da fare» soltanto per questi profili a vuoto, non per carico/ADC/throughput.
