# Dati Bluetooth con Wi-Fi eADC sul firmware qualificato —24dicembre2026

**SUPERATO per questa prova.** Ripetizione richiesta daAndrea dopo sbloccoMac. Nessuna modifica o caricamento firmware,chiave,eFuse,clock,priorità,frequenza o capacità. Una Backbone30962499065124,solaUSB,senza sorgenti/carichi esterni; stessa immagined2419a10 della [qualifica di un’ora](I2C_PAIR_URGENT_HOUR_2026-12-24.md),profilo congelato eSDK5.5.4. Identità eboot457 verificati prima; hashELF in esecuzione confrontato col congelato dopoStop/Delete,fuori finestra.

## Esito fisico

- FlowBluetoothGATT autenticato sulMac; Wi-Fi station connesso eBluetoothREADY. Un solo controlloreFlow,nessun trafficoTCPapplicativo contemporaneo.
- **60.027s** di finestra dati,**44risposteStatus** e3acquisizioniADC1 da**15000campioni a10kS/s**,1,5s ciascuna. Ricevuti30000B peracquisizione,**90000B totali**; conteggio/lunghezza/hash registrati.
- MassimoTOPIC_MEMORY_USED:93.9596%,massimo fra heapinterno ePSRAM; non identifica byte liberi o blocco contiguo,né misura CPU/stackglobali.
- DopoStop/Delete:Power**0failure/0retry cumulativi dall’avvio**,readingstatusOK,pendingfailure0,ownerurgente0,priorità iniziale4,selftestguard1,expiryreali0. Osservazione con halt18.24ms solo dopo la finestra; cores ripresi.
- **Boot457/crash0 invariati**,archivio conservato,VMIdle,16righe isolate,radioOFF. OwnerUSB107 chiuso alcomando4,nessun processo di banco lasciato attivo.

È prova di trasporto/acquisizioni e convivenza,non accuratezzaADC su tensione nota,radio sotto ogni guasto o traffico applicativoTCP+GATT simultaneo (non richiesto). Il precedente setupfallito resta nella cronologia: questa ripetizione passa senza nuova modificaFirmware. Nessuna nuovaCI dedotta dal push.

[Manifest ed evidenze](evidence/2026-12-24-ble-after-i2c/manifest.json),credenziali,binari completi,rawlog e screenshotMac esclusi. [Lista aggiornata dei collaudi singola scheda ancora aperti](SINGLE_BOARD_REMAINING_2026-12-24.md). Nessun main/tag/release.
