# Verifica CI — 16 dicembre 2026

La [CI del sorgente pubblicato `0d82e64`](https://github.com/andreapiccini/spaghettilab-community/actions/runs/49806573874) è superata: 148/148 gruppi cooperativi, 38/38 nativi e 1/1 watchdog demo. Il job ESP-IDF 5.5.4 compila board e usb_echo, verifica IRAM e trasferisce in SIM l’immagine board effettiva. Non prova l’avvio fisico.

La [prova negativa controllata `8159e63`](https://github.com/andreapiccini/spaghettilab-community/actions/runs/49806780196) fallisce esattamente nel gruppo aggiunto intenzionalmente: il log identifica `test_intentional_failure_reports_name_and_line` e la riga 7; gli altri 148 gruppi passano. Questo verifica FND-03/1. Il ramo remoto temporaneo è stato rimosso dopo averne verificato la punta; il test negativo non è mai stato incluso in main.

FND-03/2 resta aperto: il workflow non pubblica binari scaricabili e l’elenco artefatti della run positiva è vuoto. Non sono stati aggiunti servizi a pagamento, upload di artefatti o cache.

Ulteriore verifica locale con versione di build 1.0.0: 140 gruppi cooperativi passano nella prima esecuzione; 8 gruppi TCP sono inizialmente bloccati dai permessi di rete locali e passano nella ripetizione autorizzata, senza cambiare codice, soglie o asserzioni. La suite nativa completa passa 38/38. Questa sequenza non viene presentata come una singola esecuzione locale 148/148; la CI Linux sopra è la prova completa su un’unica esecuzione.

Le precedenti correzioni riguardano fixture di test: formattazione GCC e versione dei peer compatibili derivata dalla build reale. Nessun controllo di compatibilità di produzione è stato indebolito.

## Evidenze e limiti

- [Run positiva e hash immagine](evidence/2026-12-16-ci/positive-run.json).
- [Controllo negativo, sorgente e criteri](evidence/2026-12-16-ci/negative-control.json).
- Estratti dei log nella stessa cartella; dati locali nella campagna `2026-12-16-ci-topology`.
- [Stato dei 256 criteri](../docs/backlog/STATUS.md): 201 software/build/storici, 1 fisico superato, 51 fisici aperti, 1 CI superato, 1 CI aperto e 1 conflitto PRG-01. Nessun ticket dichiarato integralmente accettato.
- La modifica RAM [DEC-MEM-RMT-20261216](../docs/architecture/PROPOSED_RMT_MEMORY.md) era NON APPROVATA e NON IMPLEMENTATA al checkpoint di questa CI. Successivamente l’utente ha approvato esplicitamente la sola variante per-riga da 16 KiB; la verifica è separata dalla presente run. L’avvio completo sulla scheda rimane da correggere e verificare; è installata la diagnostica USB, non una release firmware validata.

## Checkpoint successivo: sorgente memoria RMT

La [run49823071818](https://github.com/andreapiccini/spaghettilab-community/actions/runs/49823071818), commit3a77605, è superata con149/149 cooperativi,38/38 nativi e1/1 demo; job board e3 trasferimenti immagine passano. [Metadati e hash](evidence/2026-12-16-system-wdt/published-ci.json). Il watchdog fisico resta OPEN-10; una CI verde non lo chiude. Artefatti scaricabili ancora assenti.
