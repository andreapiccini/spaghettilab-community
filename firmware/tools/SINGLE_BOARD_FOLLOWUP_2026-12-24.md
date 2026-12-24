# Qualifiche aggiuntive sulla scheda singola — 24 dicembre 2026

Campagna fisica autorizzata da Andrea anche in sua assenza. Unica SpaghettiLAB UID30962499065124, USB nativa, senza carichi/sorgenti esterne; nessun dispositivo camera coinvolto. Immagine già provata **4b09220cff39208fceb8daab7064c589e65077793021de8a7f21a47ba0769cee**, sorgente **6fcab42**. Nessuna nuova modifica firmware, compilazione, soglia o capacità. Un solo controlloreFlow.

## Esiti acquisiti

| Prova | Risultato fisico |
|---|---|
| Riuso digitale/ADC | **286 acquisizioni alternate complete in60,132s**, digitale1000campioni/1MHz eADC100campioni/10kHz; radioOFF |
| Interruzione attiva | **3 catture digitali da1500ms interrotte dopo circa50–60ms** con normaliStop/Delete; nuova catturaADC1000 e digitale1000 campioni riuscite |
| Confine del prestito | **245984 e245985 campioni** ricevuti integralmente; coprono il confine fra prefissoarena prestato alDMA e fallback; radioOFF |
| Massimo pubblico | **262144 campioni**,524288B completi,819200Hz/320ms; radioOFF |
| Richiesta troppo grande |263000campioni rifiutati conMEAS_OUT_OF_RANGE0x0403, successivaADC riuscita |
| VM con entrambe radioREADY | Due capitoli con attese10/20ms,60,386s,58controlli di stato; contatori finali6321/3224. Caricamento/verifica/Start eStop/Delete positivi |
| ADC2 con entrambe radioREADY | **10/10 oneshot riuscite**, DMA rifiutato0x0f0a come previsto; Stop/Delete e isolamento confermati |
| Programma grande con entrambe radioREADY | **60104B**,60000NOP e scrittura del marcatore4660/HALT; caricamento/verifica4,378s, esecuzione positiva; non è il massimo128KiB o un grafo complesso |
| Nuova sessione durante cattura | **3 nuoviHello durante cattura1500ms**, successiviStop/Delete, nuova cattura digitale1000 eADC1000 riuscite; stesso cavoUSB, non distacco fisico |
| OTA con hardware errato | Rifiuto0x0e04 prima del trasferimento |
| OTA con contenuto non valido | Rifiutato0x0f08; **script fallito perché attendeva0x0e01**, diagnosi del codice da concordare; recupero normale senza riavvio verificato |

Non sono misure di frequenza/accuratezza del segnale: ingressi senza sorgente nota. Le frequenze nella tabella sono quelle richieste e accettate. Le prove con radioREADY non implicano trafficoTCP eGATT simultaneo. Nessuna nuova misura CPU per core o minimo RAM: restano quelle del [checkpoint digitale](DIGITAL_PSRAM_2026-12-24.md).

Il primo tentativo del testVM leggeva variabili mentre il programma era in esecuzione: rifiuto normalePRG_STATE_NOT_ALLOWED0x0906, errore dello script e non prova di un guasto firmware. Conservato separatamente. La ripetizione legge i contatori soltanto dopo pausa debug autorizzata, al termine della finestra; entrambe leVM eseguono e le radio restanoREADY.

L'OTA negativa consegna512B00..ff ripetuti con hash/CRC di trasporto corretti: il contenuto è intenzionalmente non avviabile. La risposta precede il completamento della normale fase di rilascio, perciò la prima lettura vedeUPDATING; la verifica successiva trovaStandby, righe isolate, radioOFF. Nessun reset/crash o cambio archivio nella campagna sulboot446. La mappaturaHAL attuale restituisceHAL_IO per ogni erroreSDK di selezione; non è stato registrato il codiceSDK originale. [FW-NEG-01](../docs/backlog/OTA_INVALID_IMAGE_DIAGNOSTICS.md) resta aperto per decidere la diagnostica, senza cambiare o aggirare verificheSDK.

All'apertura owner102 il contatore era446, mentre il checkpoint precedente terminava443: la causa dei tre avvii intermedi non è dimostrata e non viene attribuita automaticamente al firmware o allaUSB. Crash0 e archivio27/427 conservati; i confronti di questa campagna usano446 come riferimento.

## Ripristino e prove successive

Il testOTA negativo modifica lo slot inattivo attraverso il percorso previsto. **Ripristino normaleOTA della stessa4b09 riuscito in89,005s e confermaSDK osservata**; successiveADC2, programma grande e riconnessioni logiche positivi. Controllo finale: **boot447/crash0, VMIdle,16righe isolate, radioOFF, livelliINFO32/32 e archivio27/427 conservato**. Owner102 chiuso al comando13, porta rilasciata, nessun test o debugger lasciato attivo. Nessun main/tag/release.

Restano **aperti**: programma complesso/verificatore sotto pressioneRAM, distacco fisico dei soli dati durante cattura, prova prolungata/stack globali e casi originali non coperti. Le finestre60s non qualificano stabilità di un'ora. Trigger/pretrigger, ordinebit/campioni e accuratezza ADC richiedono ingressi noti; GPIO/PWM/IRQ/RMT/1Wire, bus/periferiche, tensioni/carichi/protezioni elettriche richiedono banco aggiuntivo. CAN/cluster/OTAremota richiedono seconda/terza scheda. Matrice richiede varianteCH446Q/U77. Non dichiarare tutte le funzioni o tutti i106ticket/256criteri qualificati e non creare tagv1 da questi soli esiti.

Evidenze: [manifest e copie dei risultati](evidence/2026-12-24-single-board-followup/manifest.json). Root locale: `work/v1-single-board-reuse-2026-12-24`; proprietarioUSB esclusivo `work/runtime-usb-preflight-session102-2026-12-24`. Copie di script e risultati conservano anche i tentativi falliti; credenziali e binario completo restano locali.
