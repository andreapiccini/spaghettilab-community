# FW-DIG-RAD-01 — cattura digitale lunga con entrambe le radio

Stato: **APERTO, riprodotto fisicamente; causa ancora da isolare**.
Collegati: MEAS-03, T15/T22/T23/T24. Nessuna soglia, capacità o frequenza ridotta.

## Riproduzione e perimetro

Singola Backbone1c2904c21524 senza matrice, solaUSB e rete; nessuna sorgente
esterna nota. Firmware sperimentale782c1275d801235d72c4566f6605930d4c8046f863aec64f03767546db223cab,
WiFiSDK23→2, SDK5.5.4/240MHz, diagnostica frescaON. Stessa fixtureinputriga2.

Controlli sullo stesso avvio: digitale1MHz15000 e150000campioni conradioOFF
PASS; soloWiFiREADY entrambiPASS; entrambe le radioREADY15000PASS ma150000
abortisceHAL_IO0x0f08. Duranteassociazione conBLEgiàREADY il150000fallisce
sia nella varianteWiFi4 (3375a16a) sia inWiFi2. ADC15000duranteavvioPASS.
NessunfaultSafety, crash o riavvio; cleanup16righeFREE/radioOFF passato.

Questo estende i precedenti casi digitali15k; non dimostra regressione rispetto
al riferimento d241, sul quale questo identico carico150k/due radio non è ancora
stato confrontato. Non attribuire automaticamente il problema al nuovo fix.

## Ipotesi da distinguere

HAL_IO comprende errore descrittoreDMA, lunghezzaEOF, sincronizzazione cache e
altri percorsi. RingDMA8×4032B =16128campioni, circa16ms al clock nativo1MHz;
FIFO8192campioni. Il bit sampler_dma_failure è stato letto0x0f08 dopo il fallimento, confermando
il percorsoISRdescrittore. Restano da misurare pressioneFIFO, ritardi worker/consumer e costo
capture_ring_push. Non confondere capacità finestra con throughput sostenuto.
La sola prioritàWiFi più bassa non ha risolto il caso: evitare altri cambi
priorità ciechi. Un eventuale miglioramento deve preservare trigger/pretrigger,
ordine campioni, completezza, prestitoPSRAM e quiescenza al rilascio.

## Accettazione

Ripetere controlli identici e cattura duranteavvio, entrambe radioREADY e dati
radio sotto carico; conteggio/byte esatti, zerooverrun nascosti, cleanup e memoria
riutilizzabile. Confronto col riferimento necessario prima di classificarlo come
regressione. Segnale noto/ordinebit e accuratezza fisica richiedono bancoesterno.
NessunPASS dell'intera MEAS-03 e nessun tagV1 dedotti dai casi15k sani.
