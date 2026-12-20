# Registro vuoto — prove fisiche del 20 dicembre 2026

Esperimento approvato DEC-VM-REGISTRY-EMPTY-TIMING-20261220. Una scheda B UID30962499065124, sola USB, 240MHz, SDK protetto, nessun carico o peer. Tolleranza originale ±1000µs invariata. Nessuna promozione o tag.

| Variante | Confronto di lavoro utile | Temporizzazione originale VM07 |
|---|---|---|
| Banco R2 + sonda compilata, gate OFF + registro | +7,44%; stesso carico combinato 60s: 53421→57398 iter/s; ritardi 18→5 su600, massimo1571→1153µs | 1/100 oltre soglia, massimo1116µs: fallisce |
| Ordinaria + solo registro, tutte sonde OFF | +2,84%; stesso programma compute, circa10s:69703→71681 iter/s | 14/100 oltre soglia, massimo1431µs: fallisce |

Le due righe usano programmi diversi: non confrontare direttamente i rispettivi iter/s. Riferimenti e candidati ordinari provati su avvii diversi, stessa scheda/configurazione. Nessuna finestra600 VM07 dopo un breve test fallito. Nessun evento scartato.

Idle ordinario60s:29,81% contro precedente30,06% CPU aggregata; differenza vicina alla risoluzione1% del campionatore, non un guadagno robusto né una misura per core. La CPU del carico combinato intenzionalmente saturo non indica risparmio a riposo.

## Riproduzione e tracciabilità

`summary.json` riporta hash immagini e confronti; `bank-*` contiene banco R2, `ordinary-*` contiene firmware ordinario con solo registro. I record binari sono dati del programma acquisiti, non dump della memoria. I file upload riportano le conferme osservate. Nessun readback finale flash/journal è attestato.

`registry-only.patch` contiene implementazione e due test contro b2ba4d0; `ordinary-source-manifest.json` ne identifica i sorgenti. Applicare solo nell'ambito di un piano approvato. La variante banco completa deriva dal [preflight](../2026-12-20-vm-registry-preflight/README.md), con R2 e sonda sperimentali; non è il firmware di prodotto.

Controlli selezionati: preflight9gruppi normali+9sanitizzati; ordinario8gruppi normali; concorrenti ordinari5normali+5sanitizzati; banco4concorrenti normali. Build/config/IRAM/budget verificati negli audit. Solo registro:+8B statici,+272B testo, nessun aumento frame registro. Banco complessivo:+96B statici,+2960B testo rispetto al riferimento. Questi controlli non sostituiscono la suite completa, CI o collaudi periferiche.

## Stato finale

Ripristinata e confermata immagine esatta25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91, boot196;60s idle stabile30% aggregato, prova programma10s e cleanup superati. Stato finale Empty/Idle,16righe isolate. Sessione USB19 conclusa, porta chiusa. Nessun processo di banco attivo.

Sorgenti operativi ripristinati: registro e R2 restano esperimenti archiviati. Requisito1ms ancora aperto. [Passo successivo proposto, non approvato](../../../docs/architecture/PROPOSED_VM_POST_SCHEDULER_PROFILE_2026-12-20.md): misurare le attività dopo lo scheduler con osservatori esistenti e budget temporaneo esplicito.
