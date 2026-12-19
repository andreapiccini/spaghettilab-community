# Quote CAN: scansione vuota —19 dicembre2026

Passo3 del giroCore0, [piano precedente](../docs/architecture/AUTO_CAN_QUOTA_EMPTY_2026-12-19.md). Source14844e4, ONfffc78c99506cca7c53cca42907e9569c07bfed5243e467684dc244dcb6e0fda/1446512B; riferimentoCommON280. B/USB/nopeer/EMPTY/240MHz/identicaSDKconfig, CPU/RX_COMPARE/COMM_PROFILE ON eCAN_PROFILE OFF, livelli32INFO. Driveridle scartato assente dal sorgente.

Core0 **45,9287→44,1286%**, Core1 **36,1973→36,0092%**, media−0,9941punti.60,042s nominali/flush separato,29finestreCPU complete60,970s. Runtime527,24→533,29giri/s. Nessuna issueCPU/fasi, errorePower, reset, perdita log, nuovo archivio o errore sulle16righe isolate. OTA76,82s e confermaavvio osservata; nessunSDKreadback/slotseq nuovo attestato.

Maschera privata riconosce solo il caso completamentevuoto; con record presenti resta la scansione31 originale. Identity/lifetime invalidi cancellano record ebit insieme; quota scaduta con identitàviva conserva riserva euncertainty. sizeofQuotaState800B eQuotaPeer24B invariati sulMCU, RAMstatica0delta/frameesistenti0delta, configSDK identica, IRAM/immagine valide. Normali eASan/UBSan power_quota/power_quota_wire/power passati; concorrenti sanitizzati power_quota_threads/can_threads passati. Nuovo caso: inventory svuotato, stesso slot ripopolato con nuova lifetime, expiry conidentityrinfrescata nega ripetutamente nuovequote, rimozioneidentity restituisce capacità. Sono regressioni di correttezza, non misureCPU simulate.

Candidato mantenuto **provvisoriamenteON**, controllo defaultOFF dell’insieme ancora dovuto. [Dati e risorse](evidence/2026-12-19-can-quota-empty/comparison.json) · [Controlli](evidence/2026-12-19-can-quota-empty/checks.json) · [Stato](evidence/2026-12-19-can-quota-empty/bench-state.json). Nessuna qualifica rete attiva/worstcase/tuttefunzioni, nessun criteriooriginale oCPU<5% chiuso.

## Riepilogo del giroCore0

A parità di osservatori il riferimento di inizioComm103db947 era52,7140/37,9689%; ultimo candidato44,1286/36,0092%: **−8,5853puntiCore0 e−1,9596Core1**. Commguard mantenuto e nuova guardiaquote mantenuta provvisoriamente; driveridle respinto. Non sommare di nuovo i precedenti guadagni già contenuti nel riferimento e non attribuire questi numeriON alla versioneOFF. Prossimo: primo giroCore1 sul registroremoto, poi verificaOFF dell’insieme.

## Consolidamento successivo

La combinazione mantenuta è stata verificata senza tutte le sonde temporanee: OFF2716e7ea, CPUaggregata44,7419→41,9677%, regressioni congiunte passate. [Rapporto e limiti](CPU_PASS_BOARD_2026-12-19.md). La precedente dicitura “provvisorioON” descrive il momento dello screening, non lo stato finale del banco.
