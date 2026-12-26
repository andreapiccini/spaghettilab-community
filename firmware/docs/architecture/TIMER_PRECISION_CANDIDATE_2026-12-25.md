# Profilo candidato per la precisione del timer

Stato: confronto fisico riuscito nel carico descritto, non release V1 e non garanzia hard real-time. La delega temporanea sul timing autorizza la prova e l’esportazione di un profilo separato; la preset `v1-candidate` rimane il riferimento precedente.

## Comportamento e architettura

La VM resta proprietaria di PC, stack e programmi su Core1. Il timer hardware segnala una scadenza; nessun codice utente viene eseguito nell’ISR. I checkpoint e i controlli di ammissione originali restano attivi. Il nuovo profilo anticipa il solo allarme interno di64µs; la ripresa utente è ancora vietata prima della scadenza assoluta originale. Non cambia la tolleranza accettata di100µs, né frequenze, capacità, watchdog, assertion o protezioni.

Le ottimizzazioni selezionate riducono scansioni/preparazione di publish, controlli delle code vuote e ricostruzioni identiche dello stato. Il corpo invariato di `program_manager_runtime_round` viene eseguito da RAM interna. Le alternative non migliorative — worker publish, notifica condizionale, quattro helper aggiuntivi, auto-suspend flash — restano escluse da questo profilo. Ordine, consegna, commit, rollback, debug e servizi mantengono i percorsi documentati nei rispettivi piani.

## Risultati fisici e limiti

Due finestre da60s, ciascuna con attese VM da1ms, programma concorrente di calcolo/publish e Wi-Fi/Bluetooth READY. Il test non equivale a dati radio simultanei, ADC concorrente o timer periodico garantito a1kHz: la fixture conta attese relative e lavoro fra un’attesa e l’altra.

| Prova | Attese | Extra medio | Extra massimo | Oltre100µs | Anticipi |
|---|---:|---:|---:|---:|---:|
| Prima |36393|7,636µs|95µs|0|0|
| Ripetizione |36376|7,684µs|96µs|0|0|
| Complessivo |72769|7,660µs|96µs|0|0|

Nel campione il timer da1ms ha quindi ripreso mediamente a circa1,00766ms, con massimo1,096ms. Questo è un risultato osservato, non una prova che nessun carico futuro possa superarlo.

Il possibile costo del margine anticipato è CPU attiva aggiuntiva: al massimo32µs per attesa rispetto al margine32µs, cioè3,2% di un core a1kHz nel limite superiore. Il programma concorrente ha completato circa1,7% meno lavoro rispetto alla variante con il solo PM in RAM e margine32µs; circa2,9% più lavoro rispetto al riferimento prima del PM in RAM. Non sono percentuali di CPU libera per core. Non presentare il miglioramento temporale come risparmio CPU gratuito.

Il PM in RAM occupa1536B interni aggiuntivi rispetto al precedente riferimento E8; frame del PM224B invariato. Il percorso selezionato conta7075B di codice,672B di letterali e36B di allineamento:7783B totali, entro8192B approvati. Il controllo conservativo8377B resta conservato come FAIL, risolto dall’esame esatto delle sezioni e degli allineamenti, senza aumentare il limite. Nessuno stack o buffer è stato ridotto. La RAM effettivamente libera non è stata rimisurata da questi soli conteggi del linker.

**Le scritture flash restano un limite aperto.** Lo stress di caricamento di uno slot inattivo ha prodotto picchi fino1,833ms nel riferimento; una diagnosi precedente ha osservato21,703ms durante persistenza NVS. Auto-suspend non è stato scelto perché peggiorava il confronto complessivo. I risultati sotto100µs delle due finestre non estendono una garanzia a questi casi.

## Controlli funzionali sul medesimo binario

Superati: avanzamento delle attese con peer fermato dal debug;8casi debug incluso watchpoint/cattura;8casi gestione programma, ricezione parziale, riconnessione, Stop e rollback;3acquisizioni ADC da15000campioni a10kHz e3catture digitali da150000campioni a1MHz con entrambe le radio READY. Queste catture verificano capacità e trasferimento, non accuratezza elettrica su un segnale esterno. Guardia finale10s senza fault/riavvii, Standby,16righe FREE e radio spente. Nessun debugger dopo il boot SDK normale confermato.

## Riproduzione e manutenzione

Prima del codice e del push viene esportata una preset separata `timer-precision-candidate`, derivata da `v1-candidate` e con tutte le opzioni sperimentali/diagnostiche risolte esplicitamente come nel candidato. SDK5.5.4, CPU240MHz e protezioni originali. Usare una cache nuova; confrontare sdkconfig e macro effettive prima di riutilizzare i risultati. La nuova preset non promuove automaticamente questo profilo a default o a release.

Da firmware, nell’ambiente ESP-IDF configurato:

```sh
cmake --preset timer-precision-candidate
cmake --build --preset timer-precision-candidate
```

Il binario misurato è `3ca9da3f22ae06add0bd70b03ef549adcdee900d827223a5e582032a80843af0`, costruito dal riferimento sorgente `deb18c8` con overlay sperimentale registrato. Timestamp, descrittori e commit successivi possono produrre hash nuovi: non attribuire loro automaticamente la qualifica del vecchio binario. Evidenze e hash nel rapporto `tools/TIMER_PEAK_SCAN_2026-12-25.md` e nella cartella `tools/evidence/2026-12-25-peak-scan`.

Per proseguire: preservare questo riferimento; affrontare separatamente scritture flash e carichi aggiuntivi, riportando media, massimo e frequenza dei picchi. Nessuna modifica di soglie per promuovere un test. Restano aperti i collaudi esterni/cluster già documentati; questo profilo non crea nuovi obiettivi automatici né chiude la V1.
