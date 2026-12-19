# Censimento clock peer: tentativo scartato —19 dicembre2026

Piano antecedente [CLOCK-PEER-DIRTY](../docs/architecture/AUTO_CORE0_CLOCK_PEER_DIRTY_2026-12-19.md), nella delegaCPU/RAM ancora valida. Sourcebcf0f1b, ON4041edd3ea5da566cbfb00bca097fd84bb62abb9a027bbc09a37b057eff9e253 (1445824B), B singolaUSB/EMPTY/nopeer/240MHz, flagsCPU/RX_COMPARE ON/CAN_PROFILE OFF e livelli32INFO. Riferimento0d0795fd nella faseRXottimizzata, medesimi algoritmi/sonde/config; confronto fraimmagini distinte, non stessaimmagine.

| CPU occupata | RiferimentoRX | Clockdirty | Delta |
|---|---:|---:|---:|
| Core0 |51,6597%|50,7132%|−0,9465punti|
| Core1 |38,0035%|38,3198%|+0,3163punti|
| Media dei duecore |44,8316%|44,5165%|−0,3151punti|

**Non supera** il piano: Core0 deve migliorare oltre1punto e media almeno0,5punti. Nessuna promozione. GiriRuntime502,72→501,56/s, finestrecomplete e nessuna issueCPU/fasi o errorePower attivo.60,029s e28finestrepercore/58,969s. Clockelapsed98,34→94,31µs, includendo preemption/IRQ: il dato non attribuisce l’intero costo alla scansione125peer. Non inventare una causa per variazioniCore1 o differenze fra altre fasi.

Staticdelta0B, ClockNetwork176B invariato, clockround112B ealtriframe invariati, nuovohelper32B; SDKconfig byteidentica e immagine/IRAM valide. L’algoritmo sfruttava un bitdirty segnato dopoheartbeat validato e ainit/nodechange/census, senza anticipareknown o variareperiodi. Tuttavia il piccolo beneficio osservato non giustifica mantenerlo in questa selezione.

Il controller ha **ripristinato RXOFF3c601cb1612a48b77edf18e953649b01d5bd3a5c08d1f51f1cb4548a0c9f175d** tramiteOTA112,30s e confermaavvio osservata, EMPTY/Idle/righeisolate; osservatori tuttiOFF. Nessun nuovo minuto di benchmark o SDKreadback dopo il ripristino: non dichiarare nuovo valoreCPU stabile, slot/seq o immagine esatta riletta. La rigaStatus58% nel manifest è subito dopo l’avvio e non è una media di benchmark; non sostituisce45,97% della precedente campagnaRXOFF. L’intestazionegenerica `diagnostic ON`/il messaggioterminale dello script descrivono il tentativo e sono imprecisi per lo stato finale: valgono i campi `all_temporary_observers_off`, `restored_functional_rx_preserved` e l’hash di ripristino, tutti verificati dal controller. [Stato](evidence/2026-12-19-core0-clock-peer-dirty-rejected/bench-state.json).

Tre filefunzionali ripristinati al codiceRXmantenuto: clock_network.c/identity.c/can_private.h. Nessun altro servizio/frequenza/capacità/protezione modificato. Testhost aggiuntivi pianificati e preparati soltanto in/tmp, **non eseguiti né applicati alla repo** perché il filtroCPU fallisce; i75+75casi ecan_threads precedenti restano legati aRX481261f. Rete/soak/tuttefunzioni/CPU<5%/nuovaCI/consolidamento restano aperti, nessun ticket chiuso. [Confronto](evidence/2026-12-19-core0-clock-peer-dirty-rejected/comparison.json) · [Audit](evidence/2026-12-19-core0-clock-peer-dirty-rejected/clock-audit.json).
