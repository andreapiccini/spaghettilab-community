# Giro CPU: comunicazioni, CAN e primo tentativo Core 1

19 dicembre 2026. Questa pagina riassume il giro richiesto dall’utente; i rapporti collegati conservano misure, immagini e tentativi scartati.

## Risultato sulla scheda

Banco: scheda B, UID30962499065124, USB singola, nessun peer CAN, programma vuoto, 16 righe isolate, CPU240MHz. I numeri non descrivono ancora un’applicazione utente, una rete attiva o il caso peggiore.

| Passaggio | Core 0 occupato | Core 1 occupato | Decisione |
|---|---:|---:|---|
| Riferimento con gli stessi strumenti diagnostici | 52,71% | 37,97% | Riferimento |
| Comunicazioni: evitare manutenzione già conclusa | 45,93% | 36,20% | Mantenuto |
| Driver CAN: attesa senza polling quando vuoto | 47,01% | 36,05% | Scartato; ripristinato il riferimento Comm |
| CAN applicativo: evitare scansioni senza quote remote | **44,13%** | **36,01%** | Mantenuto |
| Core 1: raggruppare i blocchi sugli slot remoti vuoti | 47,13% | 39,03% | Scartato; ripristinata la variante precedente |

Il giro Core0 guadagna **8,59 punti su Core0 e1,96 su Core1** rispetto al suo riferimento. Sono differenze fra occupazioni misurate, non percentuali relative né una somma di tutte le prove storiche. I due tentativi scartati non entrano nella versione mantenuta.

Ogni candidato è stato caricato sulla scheda e misurato per circa60s, con riscaldamento e scarico dei log separati. Le finestre CPU complete possono comprendere parte dello scarico finale: la durata esatta è nei singoli rapporti. Nessun guadagno CPU è ricavato da un test al PC.

## Che cosa cambia e che cosa si conserva

Nelle comunicazioni si evita una manutenzione che, a verifica firmware già conclusa, rileggeva metadati senza produrre un risultato usato. La query di verifica resta fresca e controlla ancora lo stato di boot; hash, lettura completa, budget e protezioni restano invariati. [Prova Comm](COMM_BOARD_2026-12-19.md).

Nel CAN applicativo si riconosce il caso senza alcuna quota remota registrata. Appena esiste una quota riparte l’intera scansione originale dei31 posti. Una quota scaduta con identità ancora viva resta prudenzialmente riservata e impedisce nuove ammissioni incerte. Nessun servizio o frequenza è stato ridotto. La maschera usa spazio di allineamento già presente: struttura800B, descrittore24B e stack invariati. [Prova quote](CAN_QUOTA_EMPTY_BOARD_2026-12-19.md).

Il tentativo Core1 ha aumentato i giri Runtime da533 a731 al secondo, ma anche l’occupazione dei core. Non soddisfa il criterio di minor consumo e non è stato mantenuto. Il prossimo giro deve misurare separatamente durata attiva di ciascuna fase, attesa effettiva e giri/s, a carico dichiarato; rallentare il ciclo per far scendere il numero non dimostrerebbe un’ottimizzazione. [Tentativo Core1 e ripristino](CORE1_REMOTE_SCAN_REJECTED_2026-12-19.md), [driver CAN scartato](CAN_DRIVER_IDLE_REJECTED_2026-12-19.md).

## Verifica della versione ordinaria

Versione **OFF2716e7ea**, SHA256 `2716e7eaff649078942ad70e2d4db136a10b6d8b2827846b06001958d3cb315e`, 1440672B, sorgente `6270ebd`. Tutti i flag temporanei CPU/CAN/RX_COMPARE/COMM_PROFILE sonoOFF; i relativi simboli e dati diagnostici sono assenti. Configurazione SDK identica, RAM statica invariata rispetto alla precedente versioneOFF37bc; dimensioni delle strutture e frame esistenti invariati; il nuovo helper privato usa32B e gli stack allocati restano invariati. Immagine+96B rispetto al riferimento.

CPU aggregata ordinaria: **44,7419%→41,9677%**, guadagno **2,7742 punti**,31 campioni in60.022s. Distribuzione non peggiore per media, minimo, massimo, mediana e95° percentile. OTA76.21s con conferma avvio osservata; boot126 invariato nella prova,16 righe isolate, un’unica scheda rilevata, nessun nuovo archivio di errore, livelli log originali ripristinati/conservati. Scheda lasciata con questa immagine ordinaria, non con i tentativi scartati. Non esiste una misura separata percore in questa varianteOFF.

[Misura e confrontoOFF](evidence/2026-12-19-cpu-pass-off/comparison.json) · [Risorse e assenza sonde](evidence/2026-12-19-cpu-pass-off/audit-candidate.json) · [Regressioni](evidence/2026-12-19-cpu-pass-off/checks.json) · [Stato finale](evidence/2026-12-19-cpu-pass-off/bench-state.json).

## Controlli di correttezza e limiti

Superati13 gruppi di test normali e gli stessi13 con ASan/UBSan, più6 prove concorrenti con sanitizzatori: CAN, Flow, quote, comandi remoti, registro e salute. Questi controllano regressioni, memoria e concorrenza; non sostituiscono le prove fisiche delle periferiche. Sono inclusi i nuovi casi di query firmware dopo cambio di boot e di quote svuotate, ripopolate e poi scadute con identità viva. Il primo comando di consolidamento aveva un nome di target inesistente; nessun test firmware era fallito. L’errore di selezione e la successiva esecuzione corretta sono conservati nelle evidenze.

Build SDK, controllo integrità immagine, vincoli IRAM, configurazione e risorse verificati. Non è stato eseguito un nuovo readback SDK né una nuova campagna di stabilità prolungata. L’avvio nativo può ancora mostrare la segnalazione SDK storica `task not found`, distinta da un watchdog scattato; nessun watchdog scattato, reset o nuovo archivio di errore nel segmento misurato.

Restano aperti: collaudo di tutte le funzioni fisiche, rete CAN attiva e ricongiungimento/alimentazione, applicativo utente e carico peggiore, qualifica prolungata, nuovaCI del commit corrente e requisito originaleCPU<5%. I106 ticket e256 criteri originali sono conservati, senza dichiarazioni di completamento integrale.

Per riprendere: [stato e istruzioni correnti](RESUME_2026-12-19.md), [architettura](../docs/architecture/IMPLEMENTATION_NOTES.md), [regole per sviluppatori/agenti](../CONTRIBUTING.md). Il lavoro rimane sul branch sperimentale `firmware/cpu-diagnostic-counters`; non è una pubblicazione di release o un aggiornamento di main.
