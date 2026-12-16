# Esito priorità System e LED — 16 dicembre 2026

Decisione DEC-SYSTEM-FAIRNESS-20261216 approvata dall’utente: System e worker LED da priorità2 a3. Implementata nel candidato `e6c306a96664b767e35f5281aeb700d08c486ec6`, non promossa su main: la verifica OTA richiesta dal piano fallisce nella finalizzazione.

## Verifiche superate

Test mirati: quattro casi sui contesti reali e sette sul backend LED reale; gli stessi test applicati ai sorgenti precedenti falliscono rispettivamente quattro e sette casi. SIM151/151 (419.61s), SIM ASan/UBSan151/151 (541.55s), concorrenti38/38 (206.53s), concorrenti sanitizzati38/38 (207.89s). Quattro build SDK: board, bench, demo, usb_echo; configurazioni risolte identiche alla baseline, controlli immagine e IRAM superati. RMT conserva34304B e16 descrittori indipendenti.

[CI candidato49873792037](https://github.com/andreapiccini/spaghettilab-community/actions/runs/49873792037): successo, SIM151/151, concorrenti38/38, demo1/1, build board e tre casi simulati di trasferimento dell’immagine CI. Non equivale a OTA fisica.

Scheda solo USB, senza matrice:600.1677737s,301 campioni, un Hello,589 Ping, intervallo massimo1.0399952s; Idle, righe libere, programma fermo, registro fault stabile. Altri60.0179382s senza Flow e nuova sessione esplicita: stato conservato. CPU74–75%, memoria94.973564%: requisito CPU CTX-01/2 sotto5% ancora aperto.

Immagine fisica completa:1438608B, SHA256 `070366faad4bab58e97b12a21e0fbdd5d4d6b4d4545c611a779bf356bf10a61f`, Flow0.0.0. I binari CI e di banco non vanno confusi.

## OTA non superata

Fixture sana0.2.0 ricostruita dal candidato:1438608B, SHA256 `3e9d1ba9242ee8b6f6338555432ce66b2064608f03dbf65c4f172ba349b6b8fa`. Tutti2810 pezzi ricevono conferma. FirmwareEnd supera i30s del client; il supervisore registra SYS_WATCHDOG0x0D04, partecipante2 Comm, isolamento confermato, errore pulizia0. Archivio generazione514, boot556; SHA256 dei200 record `a06b72c9e6134b5595a9ad1f1880af6e8013ad1b22afe208aabb0f3b82ba4876`. Lettura successiva: firmware0.0.0, Safe4,16 righe libere e programma fermo.

La lettura privata di NVS e metadati OTA trova record FWC1 valido per slot1, dimensione e SHA della fixture; selezione ancora sequenza1 VALID2 sullo slot precedente, secondo record vuoto. Il blocco è nella finalizzazione, dopo la persistenza osservata e prima di una nuova selezione visibile. Il PC esatto non è acquisito. L’SDK verifica sincronicamente tutta l’immagine dentro esp_ota_set_boot_partition: è una possibile operazione lunga, non una causa esclusiva dimostrata.

Ripetizione separata sotto debugger:2810 conferme, End senza risposta, nessun breakpoint di fault acquisito. Non è una prova funzionale né una soluzione. Snapshot allocatore separato: massimo blocco libero interno ordinario7440B; la lettura interrompe l’esecuzione, non misura latenza né garantisce memoria futura. Nessuna chiamata a funzioni applicative dal debugger, nessuna patch SDK.

Non eseguite la seconda immagine sana e la fixture bloccata. Nessuna prova di nuova versione, conferma o rollback fisico. Osservazione visiva LED non confermata dall’operatore. Nessuna riga originale chiusa: restano51 righe fisiche, FND-03/2 e PRG-01. I guasti precedenti restano documentati nel rapporto OTA storico. Dati grezzi, flash, binari e RAM restano privati.

## Ripresa

La priorità ha eliminato il precedente limite di sette pezzi ma non soddisfa il gate OTA. Non promuovere il candidato come firmware validato. Qualunque nuova modifica segue un piano approvato; vedere la proposta separata DEC-OTA-FINALIZE-20261216. Non ampliare watchdog o alimentare artificialmente Comm.
