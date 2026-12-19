# Sonda CAN R1: costo non qualificato —19 dicembre2026

Sourcefb5497e, parser777d453, pianoAUTO_CORE0_PHASE_TIMING. Confronto fisico60,029s suB/UID30962499065124, USB sola, EMPTY/Idle/nopeer, CPU240MHz eCPUobserverON/CANOFF. Core0 56,7537→57,6362% (+0,8825punti); Core1 37,5886→40,3188% (+2,7302punti). Dati CPU e dei due gruppi completi e senza issue, nessun errorePower/reset/variazione archivio nel segmento. **Sonda respinta**: costoCore1 oltre1punto. Non usarla per percentualiCPU per funzione o come osservatore qualificato.

Tempi trascorsi campionati1/32 conservati soltanto come dati della sonda non qualificata: includono attese/IRQ/preemption e i gruppi sono annidati. La loro integrità non cancella la perturbazione misurata. [Dati non qualificati](evidence/2026-12-19-core0-phase-r1-rejected/sampled-times-unqualified.json).

Auditprimaflash:120B statici interni aggiuntiviON,0B aggiuntivi negli oggettiOFF, vecchi frame massimo+16B e helper32B, bound annidato+48B; SDKconfig byte-identico, immagine/ISR superati. R1ONe0d5917b58caf2e9abc7693b4a08f7d660a461f1c686aed8a18b24391b4ed6d7,1444320B.

RipristinatoON0aa08206 medianteOTA protetta, conferma di avvio osservata, EMPTY/Idle/righe isolate. Controprova60s senza altroflash: Core0 **56,8272%**, Core1 **37,6685%**, boot_count88 stabile, nessuna issue. ReadbackSDK/journal rinviati, nessun nuovo slot/seq attestato. [Confronto](evidence/2026-12-19-core0-phase-r1-rejected/comparison.json), [ripristino](evidence/2026-12-19-core0-phase-r1-rejected/bench-state.json), [controprova](evidence/2026-12-19-core0-phase-r1-rejected/baseline-manifest.json).

ArtefattiR1 immutabili copiati prima del riuso incrementale della compilazioneSDK; percorso privato nel manifest, immagine/ELF/config/comandi preservati. La cartellaSDK di lavoro potrà contenere build successive: usare hash e snapshot archiviato, non dedurne retroattivamente l’immagineR1. Nessun dumpflash pubblicato.

R2 pianificata prima del nuovo codice: solo sei sottopercorsiBridge,48B, stride128, nuovo recordRATE esplicito, contestiEntry ripristinati. [PianoR2](../docs/architecture/AUTO_CORE0_PHASE_TIMING_R2_2026-12-19.md). DelegaCPU/RAM tuttora valida, nessun criterio originale chiuso; rete, pieno carico, consolidamento e diagnosi della variazioneCore1 restano aperti.
