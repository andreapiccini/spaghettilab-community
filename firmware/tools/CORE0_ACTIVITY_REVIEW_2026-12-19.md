# Core0: attività e scelte da valutare —19 dicembre2026

**Aggiornamento:** ora disponibili [misure fisiche per task](CPU_TASKS_BOARD_2026-12-19.md): core0 81,43%, core1 39,35%; CANapp57,02%, Comm14,17% della capacità di un core. Le frasi sotto sui numeri non ancora disponibili descrivono l’analisi iniziale, superata dalla misura. Il 19 dicembre l’utente rinvia il recupero multi-scheda e dà priorità alla riduzione Core0 su scheda singola. Rete rappresentativa ancora da qualificare.


Il [confronto fisico](POWER_10HZ_BOARD_2026-12-19.md) misura CPU **complessiva**73,90→61,25%, non il solo core0. Non sono ancora disponibili percentuali aggiornate per core o per singola attività. Il guadagno12,65punti riguarda il pacchetto Power/Safety, non equivale al loro consumo totale residuo e non separa i due moduli. I valori per-core del18 dicembre appartengono alla R1 non qualificata e non possono essere attribuiti all'immagine79ab8ac8.

## Mappa verificata nel codice, non profiloCPU

| Attività assegnata al core0 | Cadenza/condizione corrente | Cosa valutare |
|---|---|---|
| Safety | Timer10ms, completamenti/richieste/alert su evento; soglie su nuove coppie100ms | Conservare per ora la revisione appena misurata; non rallentare ISR/alert |
| Comm | Attesa fino10ms o ricezione dati; Flow, log, impostazioni, update e radio | Saltare percorsi inattivi e rispettare scadenze/takeover/risposte |
| CAN applicativo | Attesa nominale1ms o frame; clock, bridge, discovery, quote | Primo candidato d'indagine: evitare scansioni di slot vuoti e ripetizioni senza ridurre capacità o tempi di servizio |
| System | Timer10ms; health/watchdog100ms, CPU/RAM1s, qualità bus100ms | Separare manutenzione indispensabile dal rendering; nessun taglio generico del watchdog |
| Driver USB | Lettura fino10ms; controllo collegamento con filtro30ms | Valutare il costo reale, preservare filtro30ms e timeoutFlow3s |
| Driver CAN | Secondo task, pompa TX/abort/recovery e attesa1tick/1ms o notifica | Valutare eventi e prossima scadenza, preservando ownership e rilascio dopo terminale |
| Driver I2C interno | Bloccato in coda quando inattivo; servizio misure/gate | Già usa attesa bloccante; nessuna percentuale nota |
| Driver LED | Sveglio su richiesta, attesa hardware/completamento | Ridurre invii identici o animazioneIdle se il costo lo giustifica |
| Timer/serviziSDK e interrupt | Secondo eventi e configurazione | Non attribuire arbitrariamente il residuo a una funzione o agli interrupt |

Runtime/programmi utente sono sul **core1**, non nel gruppo sopra. RadioOFF all'avvio resta la politica del banco; non assumere il consumo dei relativi worker senza misurarlo.

## Indizi concreti e priorità proposte

1. **CAN/ricerca peer.** `round_can` chiama bridge, discovery e quote dopo ogni ricezione/attesa1ms. Il bridge controlla8richieste con lock per slot; discovery passa31slot remoti, con lock anche su slot inutilizzati. Nell'assetto senza peer queste scansioni costituiscono un indizio forte, non una misura del costo. Prova preferibile: saltare slot inattivi con snapshot breve/coerente, lasciando invariati scadenze, callback,31peer supportati e servizio dei frame. Non abbassare alla cieca CAN a10Hz.
2. **USB/Comm.** Verificare quanto costano i controlli in assenza di messaggi prima di modificare il risveglio. Conservare backpressure, correlazione, proprietà/epoche, filtroUSB30ms, Flow3s e tutti i deadline di update.
3. **LEDIdle.** Il rendering è limitato a50Hz (`led.next +=20ms` equivalente con now+20ms); l'arcobalenoIdle cambia continuamente, quindi il solo confronto frame non lo ferma. Una prova25Hz cambierebbe la fluidità, non le soglie di sicurezza; richiede una scelta esplicita. Per colori statici valutare evitare invii identici. Non cambiare manutenzioneSystem per rallentare solo l'animazione.
4. **Safety/health.** Il primo intervento ha dato un guadagno reale. Non continuare a ridurre protezioni o controlli vitali senza prima quantificare chi occupa il resto.

## Per ottenere i numeri mancanti

Serve una diagnostica temporanea dei contatoriSDK già abilitati, con costo misurato e ritorno al flagOFF. [Piano proposto, non implementato](../docs/architecture/PROPOSED_CPU_TASK_ATTRIBUTION.md). Il piano aggiunge un contrattoHAL e metadati diagnostici: richiede conferma esplicita prima del codice. Nessuna ottimizzazione ulteriore viene applicata dalla sola analisi.

Attenzione: esistono **due task chiamati `can`**, applicativo e HAL. Il solo lookup per nome non può distinguerli. Una misura affidabile deve identificarli tramite handle/ID interni, senza esportare puntatori o modificare l'SDK. Il driverCAN può eliminarsi su inizializzazione fallita: non registrare un handle prima dell'inizializzazione valida.
