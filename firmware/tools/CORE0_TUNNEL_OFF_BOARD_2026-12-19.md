# BufferTunnel vuoti: modifica mantenuta dopo provaOFF —19 dicembre2026

Approvazioneutente esplicita per evitare5312B/giro di copie quando gli8slot sonoFREE, prima diDMA. Nessun buffer/capacità eliminato, nessun servizio disattivato; guardia e copia osservate sotto lo stesso lock, rilascio prima delcontinue. I percorsi owner/session/epoch/keepalive e slotoccupati restano originali. DMA non introdotto.

## Prova reale della versione ordinaria

[PianoOFF antecedente](../docs/architecture/APPROVED_TUNNEL_COPY_OFF_2026-12-19.md), B/UID30962499065124/USB sola/nopeer/EMPTY/16righe isolate/240MHz/SDKconfig identica, livelli32INFO. CPU/CAN/RX_COMPARE tuttiOFF, simboli diagnostici assenti. RiferimentoRXOFF3c601cb1 riusato dalla precedente prova60s; candidato guardia **37bc5df390201b9cd3dcb4dd4e81ea610274f9672e70cb7b6bd4f866ff158ebc**,1440576B, sourcea835619/logica56dd418.

| CPUaggregata esistente, quantizzata1% | RX riferimento | +GuardiaTunnel |
|---|---:|---:|
| Media31campioni |45,9677%|44,7419%|
| Minimo/massimo |45/47%|44/45%|
| Mediana/p95 |46/46%|45/45%|

**−1,2258punti**, criterio antecedentealmeno1punto e distribuzione nonpeggiore superato.60,039s, boot112→112, nessun reset/archivio nuovo/anomalia nel segmento e16righe isolate. OTA109,36s con confermaavvio osservata; nessun SDKreadback/journal o nuovo slot/seq attestato. ConfigSDK byteidentica, staticdelta0B, frameTunnel1488B eframeRX928B/ReceiverState9728B invariati; flash+128B. Il segnalememoria resta quello dei pool, non una nuova misura di byte interni liberi/stackwatermark.

can_tunnel/flow_channel normali eASanUBSan piùcan_threads/flow_threads sanitizzati superati dopo beneficio, sul codiceguardia realmente riapplicato. Sono regressioni di correttezza: non simulazioniCPU e non qualifica fisica remota. can_tunnel_threads lungo/rete multischeda e consolidamento integrale ancoraaperti.

## Separazione dalle proveON e recuperoUSB

R2ON56dd418/ee4c3bc8 aveva misurato Core0 50,83275% eCore1 38,02636%, contro51,65965/38,00346; non superava il suo filtro1/0,5punti e resta tale. Il pianoOFF successivo è una prova diversa della versioneordinaria: l’approvazione della guardia viene attuata sulla base del guadagnoOFF e regressioni, non cancellando il vecchio fallimento. I50,83/38,03% sono valori del bancoON, **non nuove percentuali percore del binarioOFF**. Non sommare R1/R2 come due ottimizzazioni indipendenti.

Dopo il ripristinoR2 Helloeraintimeout. L’utente ricollegaUSB; una sola nuova sessione read-only risponde UIDcorretto/EMPTY/righeisolate, boot110, senza confermaimmagine precedente. Poi questa nuovaOTA37bc completa e confermaavvio. Il fallimento delvecchio ripristino e la sua immagine nonattestata rimangono conservati; non attribuire una causa certa né dichiarare un readback retroattivo. La segnalazioneSDKstartup tasknotfound resta distinta dai segmentiCPU puliti.

[Confronto](evidence/2026-12-19-core0-tunnel-off/comparison.json) · [AuditTunnel](evidence/2026-12-19-core0-tunnel-off/tunnel-audit.json) · [Regressioni](evidence/2026-12-19-core0-tunnel-off/checks.json) · [Stato](evidence/2026-12-19-core0-tunnel-off/bench-state.json). Nessun ticket originale/CPU<5%/retefisica/tuttefunzioni chiuso; obiettivooperativoCore0 sotto50% non dimostrato daquesta misuraaggregata.
