# FND-03/2: binario CI scaricabile

## Stato

Modifica compatibile preparata il18 dicembre2026. Primo run e download non ancora
verificati; FND-03/2 rimane aperta. Il run50229112155 è terminato verde sul precedente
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

## Prova ancora necessaria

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
