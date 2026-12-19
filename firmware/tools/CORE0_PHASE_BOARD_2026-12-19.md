# SondaCAN R3: confronto controllato sulla scheda —19 dicembre2026

**Sonda qualificata per il costo incrementale di osservazione, non un’ottimizzazione funzionale.** Stessa immagine e accensioneB/UID30962499065124, USB sola, EMPTY/Idle/nopeer, CPU240MHz eCPUobserverON/CANOFF. Source53273cf; protocollo e decoderR2c76b969, controllerR3 locale archiviato. [PianoR3](../docs/architecture/AUTO_CORE0_PHASE_TIMING_R3_2026-12-19.md).

| CPU occupata | Sondaferma60s | Sondaattiva60s | Attiva−ferma |
|---|---:|---:|---:|
| Core0 | 55.9495% | 55.8984% | -0.0511punti |
| Core1 | 38.1295% | 38.1264% | -0.0031punti |

Entrambi entro il limite1punto. La differenza praticamente nulla indica costo incrementale basso in questo banco, non un guadagno del prodotto. Controllo di abilitazione,48B e layout restano comuni alle due fasi e non sono misurati da quella differenza. Rispetto all’ultimo0aa: immagineR3 attivaCore0 -0.9288punti eCore1 +0.4579; sono differenze fra binari e non isolano la causa. R1/R2 restano respinte con i loro criteri.

Boot_count93→93, nessun reset/issue/perdita o errorePower attivo, archivioHAL_EMPTY invariato e16righe isolate senza errori. Durate 60.057s e60.058s,31Status persegmento e28finestreCPU complete; riscaldamento/Hello separati dal minuto. RAM del peggiore pool94,973564% invariata, non byte liberi interni/DMA né margine stack. Nessun minuto senzaFlow. [Confronto](evidence/2026-12-19-core0-phase-r3/comparison.json).

## Controllo e ripristino

Letti e salvati prima i32livelli originali, tuttiINFO2. Nella faseferma cambiato soltanto sorgenteCAN12 aWARNING1 attraversoSetLogLevels esistente, mantenendoERROR/WARNING e gli altri31livelli; nella faseattiva tabellaoriginale. Dopo entrambe, lettura esatta nel finally conferma tutti32byte ripristinati e boot invariato. Nessuna altra impostazione, frequenza, capacità o funzioneCAN cambiata. Zero recordphase nella faseferma; gruppo1/stride128 completo nella faseattiva. Nessun altro recordCAN INFO/DEBUG osservato nei due segmenti: limite della possibile soppressione di altri log dello stesso sorgente dichiarato, ma non osservato nel dataset. [Controllo](evidence/2026-12-19-core0-phase-r3/same-image-control.json).

## Tempi individuati

420giri campionati1/128. **Microsecondi trascorsi medi, inclusivi di eventuali attese, preemption e IRQ: non percentualiCPU pure.** Il taskCAN include anche discovery/power/dispatch e non equivale alla somma di questa tabella. Non usare il valoreclock per attribuire tutto il costo alla scansione125peer senza un ulteriore confronto.

| SottopercorsoBridge | µs medi campionati |
|---|---:|
| clock | 122.01 |
| receive | 96.60 |
| signals | 22.10 |
| identity | 17.61 |
| pending | 7.87 |
| tx | 32.43 |

Clock e ricezione sono i primi percorsi da esaminare. Nessuna funzione ridotta per ottenere queste misure. Il getter di livello è in lettura, sotto locklogger già esistente e solo nel flagCPU; non accedeNVS. Il bridge lo chiama soltanto al confine1/128, fuoriBridgeLock. Un byte nel padding48B controlla la sonda e le transizioni riallineano le finestre, evitando di conteggiare il minuto fermo.

## Risorse, immagine e controlli

48B staticiON rispetto0aa,0B aggiuntivi nei tre oggettiOFF, getter e helper esclusi conOFF; frameesistenti massimo+16B/helper32B, bound annidato+48B, stackallocati invariati. SDKconfig byte-identico, immagine/ISR superati. ON **3f7d46f9991a7f78d1d852bd58d2c4cf092f17f0438c41672539c1f97656dcd2**,1444064B. Caricamento116,306s con protezioniOTA esistenti, conferma di avvio osservata; unica connessione mantenuta attraverso i due minuti. ReadbackSDK/journal rinviati: nessun nuovo slot/seq o immagine esatta riletta fisicamente attestati. [Audit](evidence/2026-12-19-core0-phase-r3/phase-audit.json), [stato banco](evidence/2026-12-19-core0-phase-r3/bench-state.json). Diagnostica temporaneaON durante la sessione eOFF alla fine; defaultOFF.

11test del contratto dei record e7casi getter/logger conCPUflagON passati, compresi mapping delle sorgenti condivise, lettura senza effetti sull’anello, NULL e stato non inizializzato con output invariato. Sono controlli di correttezza, non simulazioniCPU. [Esiti](evidence/2026-12-19-core0-phase-r3/checks.json). Nessun ticket originale chiuso. Rete/pieno carico/tutte le funzioni, causa delle differenze fra binari, nuovaCI e consolidamento restano aperti; CPU<5% e obiettivo operativoCore0 sotto50% non raggiunti.
