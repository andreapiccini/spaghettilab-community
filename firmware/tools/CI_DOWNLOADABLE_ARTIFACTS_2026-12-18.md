# FND-03/2: binario CI scaricabile

## Stato

Modifica compatibile pubblicata nel commitd64ead1. Download reale e formato
verificati sul run50231936341,interamente verde. **FND-03/2 provata** per
questo sorgente e run;nessun ticket intero o criterio fisico chiuso. Il run50229112155 è terminato verde sul precedente
commit4fa022d (153SIM/38POSIX/1demo eboard) e non contiene questi upload. La modifica non tocca sorgenti C,
SDK, build flags, immagine fisica, protezioni, capacità o architettura runtime.

## Comportamento e limiti

Il workflow attivo alla radice e il riferimento standalone pubblicano a fine
job board due file espliciti, backbone.bin e firmware-image-audit.json, con
retention1giorno e errore se il file è assente. Nessuna directory intera, chiave,
dump di flash/RAM, ELF o dato della scheda viene incluso. Gli upload richiedono
visibilità public: se il repository diventa privato vengono saltati. I job di
build/test restano attivi come prima; per impedirli disabilitare il workflow.
Un binario compilato non è una release né una qualifica fisica e non va
installato automaticamente sulla scheda collegata.

La verifica dei costi usa la [documentazione ufficiale GitHub](https://docs.github.com/en/actions/concepts/billing-and-usage),
consultata il18 dicembre2026: runner standard in repository pubblici gratuiti;
per repository privati quote e utilizzo aggiuntivo dipendono dal piano.
Non vengono modificati piano, budget o impostazioni account. Retention minima,
file espliciti e upload solo pubblici evitano l'attivazione implicita di storage
privato attraverso questa modifica. Riferimento tecnico: [upload-artifact v4](https://github.com/actions/upload-artifact/tree/v4).

## Verifiche prima della pubblicazione

Parsing YAML dei due workflow riuscito. Verificati esattamente due upload per
workflow, percorsi adattati al monorepository/standalone, condizione public,
retention1giorno e if-no-files-found error. Il confronto strutturale con il
precedente commit, esclusi gli upload, è identico: nessun comando, job, trigger,
permesso, timeout o politica di concorrenza cambia. actionlint non è installato;
nessuna attestazione di quel controllo. I test runtime non sono stati ripetuti
per questa modifica locale ai soli upload.

## Sequenza di verifica (stato aggiornato sotto)

1. Lasciare concludere il run precedente; poi pubblicare il nuovo commit.
2. Verificare che sim e board del nuovo SHA terminino verdi.
3. Enumerare gli artefatti del run esatto e scaricare realmente entrambi gli ZIP.
4. Verificare che il binario estratto e il rapporto siano dello stesso run,
   dimensione e SHA256 corrispondano a image_sha256/stored_readback_sha256 e
   il rapporto attesti i controlli previsti. Conservare ID/run/SHA/hash/esiti.
5. Solo allora registrare la prova di FND-03/2, conservando tutti i criteri
   originali e senza chiudere altri ticket o prove fisiche.

Ripristino: rimuovere soltanto i due nuovi upload dal workflow attivo, tornando
alla politica precedente senza artefatti; il riferimento standalone resta
coerente con la politica scelta. Non cancellare esecuzioni o prove storiche.


## Download reale verificato, CI complessiva ancora in corso

Scaricati tramite il connettoreGitHub i due ZIP del run50231936341,headSHA
d64ead1a28347f22a31601ba136f059d35807339. Gli hash ZIP coincidono con i digest
restituiti daGitHub; contenuti esattamente backbone.bin e firmware-image-audit.json,
senza file aggiuntivi. Binario1439744B,SHA256
179b299860bfa537315ba1e0e22501232f039cf22ca12336d2b0f1e90fd8104d,
uguale a image_sha256/stored_readback_sha256 nel rapporto. Dimensioni,
2812chunk/2815richieste e3casi corrispondono; checksum e appended hash verificati
nuovamente sul file scaricato tramite SDKesptool image_info. Nessuna porta seriale
aperta da questa verifica, nessun flash o prova fisica del binarioCI.

[Manifest con ID,scadenze,digestZIP,hashbinario e limiti](evidence/2026-12-18-ci-download/download-verification.json).
Il jobboard è verde; finché sim non termina verde non aggiornare FND-03/2 come
superata. I punti download/hash della sequenza sono provati; il punto CIglobale
resta aperto. Gli URL temporanei per scaricare i file sono privati e non pubblicati.


## Qualificazione finale della riga originale FND-03/2

Run50231936341/d64ead1 terminato interamenteverde:153SIM,38POSIX,1demo eboard.
[Manifest finale](evidence/2026-12-18-ci-download/qualified-summary.json) collegato
al precedente download verificato; i paragrafi di attesa sopra sono cronologia.
La riga originale è ora provata. Conteggi106ticket/256criteri conservati:
201software/build/storiche,3fisiche e2CI provate,49fisiche e1conflitto aperti,
0CI aperte,0ticket interi provati. CPU<5%,deadline e tutte le prove fisiche
restano distinti e aperti. Il binarioCI non è stato flashato.

La registrazione dei12test host ResetFence in CTest è verificata localmente
(1gruppo selezionato/12casi;154gruppi registrati),ma non appartiene al run con153.
Una successiva CI dovrà eseguirla prima di attribuirle un esito hosted.

## CI successiva con il gruppo diagnostico incluso

Run50235451600/0f61b16 completato verde:154SIM(compresi12casiResetFence inungruppo),38POSIX/1demo/board. I due nuovi artefatti sono stati scaricati e verificati:immagine1439744B/SHA84c994996892008dcfb09c8d34b897a7ff5b34bb909e75c5f8b5dc41965132ec. [Esito e download](evidence/2026-12-18-observer-ci/summary.json). Le precedenti note di attesa sono checkpoint storici. Restano distinti il precedente positivoFND-03/2 sul d64ead1 e questa regressione successiva;nessun binarioCI flashato sulla scheda e nessuna nuova chiusura fisica.
