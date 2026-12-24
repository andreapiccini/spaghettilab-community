# Dati Bluetooth e ADC con Wi-Fi acceso — 24 dicembre 2026

**Prova fisica positiva sullo stesso firmware 682e, senza modifiche o flash:** Bluetooth GATT autenticato, Wi-Fi station acceso e tre acquisizioni ADC1 da 15000 campioni. Non è traffico TCP e GATT simultaneo: il controllo Flow attuale è unico, come spiegato sotto.

## Misura fisica

Una sola scheda UID 0x1c2904c21524, sola USB per alimentazione, nessun carico/sorgente analogica esterna. Andrea conferma l'abbinamento Mac. Ciascuna acquisizione: GPIO10/ADC1, 10 kS/s, 1,5 s, 15000 campioni/30000 B; tempi di trasferimento sul client3,942/3,963/4,024s. Totale 90000 B ricevuti completi con hash,46 risposte di stato e memoria durante **60,123 s**. Wi-Fi mantenuto acceso; controllo lasciato scadere su USB prima di usare GATT. Soglia 95% invariata, massimo topic memoria **93,9529%**. Nessuna qualifica di accuratezza analogica su riferimento noto.

| Assetto misurato | Interna ordinaria libera | PSRAM libera |
|---|---:|---:|
| GATT ancora autenticato dopo catture/Stop/Delete, Wi-Fi acceso |16543B =16,2KiB |126888B =123,9KiB |
| Minimi conservativi dal boot 437 |**10511B =10,3KiB** |**125004B =122,1KiB** |
| Radio OFF dopo recupero e pulizia finale |80611B =78,7KiB |166704B =162,8KiB |

I minimi sono la somma dei minimi storici dei singoli heap, non una fotografia simultanea né un blocco contiguoDMA; RTC 7788 B separati. Capacità pool ordinario 245707 B, PSRAM 2097132 B. Questo boot non include il precedente carico TCP: non sommare minimi di due prove né affermare che le differenze dipendano solo dalla radio. Nessuna nuova percentualeCPU per core o misura timer. Identità ELF e bookkeeping letti dopo Stop/Delete e isolamento, fuori dalla finestra ADC/dati; halt 26–31 ms, tetto 150 ms, ripresa controllata, nessun payload/stack/credenziale o chiamata di funzione sul micro.

## Pulizia finale e anomalia USB conservata

Dati e tre catture passano; Stop/Delete avvengono via BLE e tutte le 16 righe sono isolate prima della letturaheap. Alla chiusura GATT il vecchio handle USB ritorna `Device not configured`: il primo controller-result contiene completed=true per la fase dati ma cleanup_error, quindi **non prova da solo una conclusione pulita**. Owner 97 chiude dopo fallimento del recupero sullo stessohandle. Nuovo owner 98 riapre la stessa USB nativa e verifica **boot 437/crash0 e archivio27/427 invariati**, senza reset/flash o intervento fisico. Entrambe le radio ancora READY, VM ferma e righe isolate; Stop radio normale, attesa deinit, verifica OFF e misura finale. Owner98 chiuso al comando 2, porta rilasciata; stato osservato prima della chiusura, non nuova interrogazione successiva. Rimane da diagnosticare la perdita del vecchio handle USB durante il rientro; nessuna causa elettrica o reset firmware inventata.

## Due punti ancora aperti

**Dati Flow su entrambe le radio insieme:** non è ancora una modalità supportata. Il controllo è in `middleware/flow_channel/radio_flow.c`, funzioni `available_owner`, `packet`, `flow_radio_round`. Se un canale possiede Flow, il secondo è rifiutato/chiuso; i due driver possono essereREADY, ma non due controllori Flow contemporanei. Nessun controllo è stato rimosso per simulare il risultato. Il collaudo TCP+ADC precedente e questo GATT+ADC verificano separatamente i due percorsi. [Esigenza e decisioni da concordare](../docs/backlog/RADIO_SIMULTANEOUS_DATA.md).

**Cattura digitale con due radio:** `platform/esp32s3/sampler_digital.c` riserva 8×4032=**32256B** interni DMA solo per i dati, più descrittori, allineamento e risorse GDMA. Il margine interno ordinario con due radio è circa16KiB e la memoriaDMA è un sottoinsieme; laPSRAM libera non soddisfa automaticamente quelle allocazioni. Il trasferimento dei 4992 B della cache non basta. Non tentata in questa campagna; incompatibilità di budget attuale, non limite dichiarato definitivo. Servono analisi di allocazioni/gestione dei buffer o profili, con piano architetturale approvato e verifica fisica mantenendo prestazioni e capacità, non dimezzando buffer o togliendo radio per dichiarare il caso superato.

[Evidenze](evidence/2026-12-24-ble-adc/manifest.json), [precedente TCP e recupero cache](FLOW_REPLY_CACHE_RAM_2026-12-24.md). Nessun main/tag/release; qualifica integrale v1 e altre periferiche/CAN rimangono aperte.
