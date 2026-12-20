# Stato corrente dopo R2

| Core | Obiettivo operativo | Occupato con diagnostica R2 | Libero |
|---|---|---:|---:|
| Core 0 | Sotto il 50% nel banco | 43,15% | 56,85% |
| Core 1 | Ridurre il lavoro di base senza applicativo | 27,49% | 72,51% |

Valori ON, immagine 24dbd605/source 2825ae4, stesso binario e avvio. Il prodotto finale senza diagnostica, ebd7a15b/source db0e287, include la correzione Hello ed è misurato separatamente a **35,65% aggregato**, contro il riferimento fresco 41,87%. Percentuali separate dei core non attestate per OFF. CPU sotto il 5% e margini con applicativo, rete e carichi restano aperti. [Rapporto e limiti](CORE1_IDLE_HINT_BOARD_2026-12-20.md).

## Storico iniziale e prove intermedie

# Obiettivi e misure per core

Aggiornamento19 dicembre2026, prima del nuovo giro Core1. Banco: singola scheda, nessun applicativo utente, nessun peerCAN,240MHz. Valori medi diagnostici, non garanzie sotto carico.

| Core | Obiettivo operativo concordato | Occupazione mantenuta | Libero |
|---|---|---:|---:|
| Core0: sistema e comunicazioni | Sotto50% nel banco attuale |44,1286%|55,8714%|
| Core1: Runtime e applicativo | Ridurre il lavoro di base; nessuna soglia numerica concordata |36,0092%|63,9908%|

La variante ordinaria senza diagnostica ha misurato41,9677% aggregato; non espone una misura separata percore. I valori percore sopra appartengono all’immagine diagnosticaONfffc78c9, non sono inferiti dalla misuraOFF2716. Il tentativo Core1 a39,0277% è stato scartato.

Il requisito originaleCPU<5% resta aperto e distinto dall’obiettivo operativo50%. Il margine libero non è tutto un budget assegnabile all’applicativo: servono prove con carico e picchi reali. Questo giro cerca di abbassare l’overhead Runtime mantenendo servizi, frequenze, capacità e protezioni; confronta anche giri/s, attesa effettiva e durata delle fasi.

[Rapporto precedente](CPU_PASS_BOARD_2026-12-19.md) · [Task clock rinviati](FUTURE_CLOCK_TASKS_2026-12-19.md) · [Piano nuova misuraCore1](../docs/architecture/AUTO_CORE1_PHASE_PROFILE_2026-12-19.md).

## Esito del giro Core1

Nessuna nuova variante Core1 mantenuta. FlowEpoch: Core1−0,0883punti; RegistryIdle:37,0953→36,2317% (−0,8636punti), entrambi sotto i filtri fissati prima della prova. Non sottrarre questi valori dalla tabella iniziale: sono esperimenti scartati e riferimenti diagnostici diversi. [Rapporto Registry e giri/s](CORE1_REGISTRY_IDLE_REJECTED_2026-12-19.md). I valori di riferimento e gli obiettivi iniziali sopra restano validi nel loro assetto; non esiste una nuova misura OFF separata percore.

## Esperimento sulla cadenza del ciclo

R4, stesso binario/boot60s+60s: Core0 46,0690→43,6781%, Core1 37,3032→27,3595%, giri505,01→334,84/s passando da1a2ms di attesa senza programma. È un beneficio dimostrato **solo nel banco**, ancora da integrare con guardie complete sui servizi e sulle scadenze: non sostituisce la tabella delle modifiche mantenute e non misura il prodotto OFF. [Rapporto](CORE1_IDLE_WAIT_BOARD_2026-12-19.md).
