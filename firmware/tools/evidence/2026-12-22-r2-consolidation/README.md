# Consolidamento funzionale dopo il beneficio fisico

Non sono misure di prestazione o prove hardware. Nessuna nuova CI, main, tag
o chiusura dei 106 ticket / 256 criteri. Fonte checkpoint8b0ca2a più sola estensione
del banco platform_services_hal descritta sotto; firmware sulla scheda cc2f invariato.

## Default OFF

Build completa passata. Prima esecuzione:152/160, otto casi TCP locali falliti;
radio_socket mostra `Operation not permitted`. Stesso eseguibile radio_socket
ripetuto con loopback autorizzato: passato. Ripetuti solo gli otto falliti senza
codice/soglie diverse:8/8 passati. Non dichiarare una singola esecuzione160/160.
Dopo l'estensione del banco, ricompilato/ripetuto platform_services_hal OFF:1/1
con quattro casi passati. Nessun altro codice default modificato.

## R2 selezionato, ASan/UBSan

Profilo esplicito corrispondente al candidato senza osservatori: R2/Q16/core0,
health atomic/row snapshot/deadline/clock/first-resume/reentry/post-wake/finalizerON;
vecchie politiche e indiceOFF, tutti SBB_DIAG_OFF. Dieci gruppi passati:
Scheduler, Interpreter, EntryHealth, RuntimeServices, PlatformServicesHAL,
DeadlineClockHAL, InternalBus, RowManager, FlowChannel, HealthSupervisor.

La prima compilazione del vecchio banco SDK falliva perché mancavano dichiarazioni
notifiche FreeRTOS e heap per R2: non era un errore della build SDK reale.
Estese soltanto intestazioni e boundary test, nessun C target cambiato. Nuovi casi:
IRQ nel gap fra controllo coda e attesa senza perdita; completamento accodato
nello stesso gap; pending che evita l'attesa; rifiuto di un owner diverso;
arrotondamento dell'intero intervallo uint32. I contatori heap fake NON sono
memoria MCU o prova di RTOS reale. Due errori di scrittura del nuovo test corretti:
nome campo `length` e osservazione dei tick della notifica separata dal successivo
poll della coda a zero tick. Fallimenti iniziali conservati, non attribuiti al target.
Esito finale `r2-fixture-final-ctest.log`:10/10, con8casi platform passati.

I log sono testo leggibile; rimossi solo spazi finali per Git, con hash originali
e suffissi esatti ricostruibili in log-format.json. Originali privati conservati.
Nessun raw dispositivo, stack, NVS o USB. Non confondere fake SDK, sanitizer,
compilazione target, misure fisiche e CI. Regressioni native precedenti restano
storiche: nessuna nuova esecuzione nativa attestata qui.

Controllo negativo privato: stesso HAL reale, alterato solo clear-on-entry della notifica; il nuovo caso del gap fallisce come previsto. Mutante mai incluso nel firmware o fra i CTest positivi. `negative-wake.json` conserva gli hash sorgente e `negative-wake.log` il fallimento atteso. `r2-last-test.log` contiene gli esiti Unity dei dieci gruppi, senza nuove esecuzioni.
