# Attività future sul clock — rinviate dall’utente

Il19 dicembre2026 l’utente chiede di registrarle e di concentrarsi ora su Core1. Non eseguire questi esperimenti durante il giro Core1; mantenere240MHz.

| ID | Attività | Stato | Criteri e misure |
|---|---|---|---|
| CPU-CLOCK-160 | Confrontare160 e240MHz sulla scheda | Da fare, rinviato | Stesso firmware, funzioni, carico e diagnostica. Misurare entrambi i core, giri Runtime/s, latenze, scadenze Safety e corrente/potenza reali. Confrontare sia banco senza applicativo sia carico rappresentativo; preservare rollback e configurazione240. |
| CPU-CLOCK-DFS | Valutare regolazione automatica della frequenza | Da fare, dopo confronto fisso | Piano architetturale dedicato; usare il gestore SDK e vincoli dei driver. Verificare USB, CAN, RMT/PCNT, ADC/DMA, timer e watchdog; iniziare senza Light-sleep. Misurare tempo alle frequenze, overhead dei cambi, latenze e risparmio elettrico. Non dedurre i watt dalla percentualeCPU. |

Il firmware attuale richiede240MHz e ha CONFIG_PM_ENABLE disabilitato. Le guardie CMake contro cache160 sono intenzionali: per il futuro esperimento servirà una variante esplicita, senza allentare silenziosamente la configurazione ordinaria. Il chip supporta la variazione della frequenza, ma il risparmio di questo prodotto non è ancora misurato. Nessuna scadenza, priorità, frequenza di servizio o capacità va ridotta per far passare il confronto.

La decisione storica240 è in docs/architecture/PROPOSED_CPU_CLOCK.md. Questi sono follow-up, non nuovi criteri inseriti nei106ticket originali e non attività completate.
