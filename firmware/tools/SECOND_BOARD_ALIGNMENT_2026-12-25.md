# Allineamento della seconda Backbone

**Installazione e controllo iniziale riusciti.** Prima scheda scollegata e non modificata; nessun test CAN fra due schede ancora eseguito.

La seconda scheda ha ESP32-S3 revisione 0.2, Flash integrata da 4 MB e PSRAM integrata da 2 MB. Prima dell’installazione la ROM segnalava `invalid header: 0xffffffff`; le aree bootloader, tabella partizioni e metadati OTA lette erano vuote. Non era quindi disponibile un aggiornamento tramite Flow.

Installati con la procedura standard Espressif bootloader, partizioni, metadati OTA iniziali e l’esatto firmware qualificato: BIN SHA-256 `06263594a7193c3025f2d9b0a61f356eda620d4bf11bad0bfd964ff6d811b685`, sorgenti del commit `e6090635fa9bdfaba09903ff04e851926e3f664d`. Tutti e quattro i segmenti verificati dal programmatore; nessuna cancellazione completa della Flash, scrittura eFuse o attivazione di programmi utente.

Dopo la scrittura il reset tramite RTS non aveva fatto uscire il chip dal caricatore. Un’ispezione limitata ha rilevato codice del caricatore/ROM e mappatura dell’applicazione non attiva, non un guasto dimostrato del firmware. La normale procedura SDK di azzeramento del latch temporaneo di download e reset RTC ha avviato correttamente l’applicazione. Nessuna modifica al codice o alle protezioni; nessun accesso JTAG dopo questo avvio normale.

Flow ha riconosciuto una Backbone distinta dalla prima: API/ISA 1, matrice assente riconosciuta, primo boot e zero crash. Controllo continuo di 10,288 secondi superato: stesso boot 1, programma assente, slot FF, 16 righe libere/isolate, archivio diagnostico vuoto. Porta USB rilasciata al termine.

La prima verifica di banco aveva incluso una richiesta di stato radio, rifiutata con `HAL_NOT_SUPPORTED` (0x0F0A). Il risultato originale è conservato. Su questa scheda di fabbrica i prerequisiti radio non sono disponibili: non sono state effettuate configurazioni o attivazioni radio. Il successivo esito verifica esplicitamente l’avvio USB utile al collaudo CAN, senza dichiarare qualificate Wi-Fi o Bluetooth sulla seconda scheda.

Questa prova è un allineamento e controllo iniziale, non la ripetizione delle 20 righe complete né una prova di comunicazione CAN. La qualifica originale rimane associata alla prima scheda e al relativo carico.

Prossimo collegamento: [due schede unite da spente, una sola USB sulla seconda](TWO_BOARD_SETUP.md). Solo dopo il gesto dell’utente leggere inventario e stato remoto. Nessun avvio automatico di programmi richiesto.

[Evidenze e hash](evidence/2026-12-25-second-board-alignment/manifest.json). Log grezzi, contenuto Flash e binari restano locali.
