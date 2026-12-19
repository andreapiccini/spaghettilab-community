# Obiettivi e misure per core

Aggiornamento19 dicembre2026, prima del nuovo giro Core1. Banco: singola scheda, nessun applicativo utente, nessun peerCAN,240MHz. Valori medi diagnostici, non garanzie sotto carico.

| Core | Obiettivo operativo concordato | Occupazione mantenuta | Libero |
|---|---|---:|---:|
| Core0: sistema e comunicazioni | Sotto50% nel banco attuale |44,1286%|55,8714%|
| Core1: Runtime e applicativo | Ridurre il lavoro di base; nessuna soglia numerica concordata |36,0092%|63,9908%|

La variante ordinaria senza diagnostica ha misurato41,9677% aggregato; non espone una misura separata percore. I valori percore sopra appartengono all’immagine diagnosticaONfffc78c9, non sono inferiti dalla misuraOFF2716. Il tentativo Core1 a39,0277% è stato scartato.

Il requisito originaleCPU<5% resta aperto e distinto dall’obiettivo operativo50%. Il margine libero non è tutto un budget assegnabile all’applicativo: servono prove con carico e picchi reali. Questo giro cerca di abbassare l’overhead Runtime mantenendo servizi, frequenze, capacità e protezioni; confronta anche giri/s, attesa effettiva e durata delle fasi.

[Rapporto precedente](CPU_PASS_BOARD_2026-12-19.md) · [Task clock rinviati](FUTURE_CLOCK_TASKS_2026-12-19.md) · [Piano nuova misuraCore1](../docs/architecture/AUTO_CORE1_PHASE_PROFILE_2026-12-19.md).
