# R2 — fallimenti di avvio e checkpoint del21dicembre2026

Banco: una schedaB, solaUSB, nessun carico/peer/matrice,240MHz. Non è una prova
sotto carico né una qualifica di tutte le funzioni. R2 resta defaultOFF.

| Tentativo | SHA256 immagine | Esito |
|---|---|---|
|1|3ce8be94b919fec9815536967348f1df5aed21123e4973e5dfc66f32bf785a51|Avvio fallito, nessuna confermaSDK; rollback automatico. Archivio0x0D03,boot239.|
|2|563921aea0e586dad9a4343db7b92d785f4327c0ac24f01c121bfcd95d8ec28e|Runtime16KiB creato per primo; fallisce nuovo worker8192B (record0x0D03,arg0=5,arg1=8192),boot242; rollback.|

`candidate-build.json` e `resource-audit.json` descrivono ciascun artefatto.
Il secondo contiene modifiche non committate rispetto alla base45eff9a: i relativi
hash dei sorgenti sono nel manifest; non attribuirgli il sorgente pulito di quella
base. `installation.json` registra l’esito negativo, non una conferma positiva.
`failure-inspection.json` è una lettura strutturata dell’archivio e dello stato
successivo al rollback; nessun dump grezzo di flash/RAM/NVS/USB è pubblicato.

Formato corretto dei record16B: `<IHBBii>` = tempo_ms,message_id,source,level_boot,
arg0,arg1; livello=level_boot&3. Il primo decoder di lavoro aveva etichette source/
livello errate, corrette qui; non utilizzare il vecchio risultato intermedio.
Il secondo archivio conserva `isolation_confirmed=false`: la lettura delle16righe
isolate riguarda il riferimento successivo, non prova che il cleanup R2 sia riuscito.

Le regressioni dell’ultima correzione di avvio sono13gruppi ASan/UBSan,2pthread
ASan/UBSan e6gruppi con esperimentiOFF. I log non sono risultati MCU; gli hash
sorgente pertinenti sono in `latest-source-hashes.json`. Nessuna immagineSDK di
quest’ultimo sorgente è stata caricata; i due binari falliti restano distinti.
Nessun dato R2 di timing, usoCPU, margine stack o heap finale ancora disponibile.

## Ripristino

Riferimento esatto25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91
ricaricato e confermatoSDK,boot245. Screening60s completato senza riavvii/nuovi
archivi:31campioni,30,0645% CPU aggregata media (non attribuibile ai singoli core).
LivelliINFO invariati e16righe isolate. Archivio precedente preservato.
Prova reale10s di calcolo+monitor100ms superata, Stop/Delete e ritornoIdle,
SetRowsFREE e rifiuto della cattura invalida verificati. Non è VM07 o qualifica
completa di funzioni/timing. Sessione37 completata, portaUSB chiusa; risultati
strutturati in `final-reference/`. Nessuna variante R2 adottata.

## Ripresa

Non ritentare8KiB senza nuovi dati. [Proposta worker4KiB](../../../docs/architecture/PROPOSED_RUNTIME_R2_WORKER_STACK_4K_2026-12-21.md)
in attesa di conferma; gli stack esistenti non vengono ridotti. Continuare da
[statoR2](../../../docs/architecture/RUNTIME_R2_IMPLEMENTATION.md) e dal piano
approvato. Flow-REC è soltanto backlog e non modifica il firmware in questo giro.
