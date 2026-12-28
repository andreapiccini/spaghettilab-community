# Provenienza delle prove FLOW-REC-01

`final-host-regression-162.log`: suite finale dopo HAL R1, build riuscito;162PASS.
`final-host-targeted.log`: regressioni mirate dopo correzione del build di test.
`final-client-fixtures.log`: ultima modifica Client.send e fixture completa.
`final-threaded-lifecycle.log`: query con veri thread Comm/Runtime, non timing.
`identity-budget.json` e `exact-budget.json`: ELF finale ESP32-S3, confrontato
con riferimento R50 della campagna timer, immagine indicata dai file.
`board-install-receipt.json`: OTA normale confermata dal SDK; nessun bootloader.
`board-functional-pass.json`:13checkpoint fisici, fixture A/B e pulizia finale.
`board-host-attempt1-failed.json`: errore del namespace host prima di Hello.
`failed-host-build-retained.log.gz`: fallimento intermedio del test, poi corretto.

`host-regression-161.log` e `threaded-lifecycle.log` sono prove precedenti ad HAL R1,
non attestazioni dell'ultimo sorgente. I log che seguivano un build fallito non
sono inclusi come PASS. Le metriche finali sopra sostituiscono quelle preliminari.
Nessun sanitizer eseguito o test di prestazione fisico del timer in questa fase.

Sorgenti degli audit conservati per riproducibilità (percorsi del banco locale).
`source-manifest.json` lega i sorgenti modificati agli hash, non è un commit
alternativo: lo SHA della consegna è quello del commit contenente questi file.
Fixture decoder pubbliche sotto docs/protocol/fixtures/flow-rec-01-v1; generate
con codec C. I risultati fisici sono separati, non prove sintetiche del decoder.
