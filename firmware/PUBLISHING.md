# Pubblicare il firmware nel repository community

Destinazione: https://github.com/andreapiccini/spaghettilab-community
Ramo: `main`. Percorso: `firmware/` direttamente; la vecchia `firmware/backbone/`
è sostituita, non mantenuta come seconda versione. Il commit di sostituzione
discende dalla precedente main `12d22ae2edecc85b76edef5efdc26020a064a3bc`.
La cronologia conserva quindi la vecchia versione senza copiarla nella cartella.

Baseline locali importate: `2b00657` per il codice verificato e `c1d60fd` per
documentazione/regole. Questi ID appartengono alla repository locale originaria,
non sono promessi come antenati della repository community. I file runtime
sono importati senza modifiche. I documenti di pubblicazione sono aggiornati;
LICENSE e LICENSE-POLICY.md della cartella community sono conservati.

## Dove lavorare

In un checkout del repository community, modificare soltanto la sua `firmware/`
per il firmware; eseguire build e verifiche da quella directory. Prima di ogni
modifica leggere AGENTS.md e CONTRIBUTING.md e rispettare l'arresto obbligatorio
per impatti architetturali. Il CONTRIBUTING.md alla radice community richiede
anche sign-off DCO e coordinamento preventivo del lavoro.

La cartella Desktop/firmware originale resta una repository locale indipendente.
Non impostarle il repository community come origin e non pusharne main alla
radice: il suo albero non contiene hardware/software/contracts della community.
Per aggiornamenti successivi usare un checkout community e applicare lì il diff
nel percorso firmware/, verificando che le altre aree restino preservate.
Non sostituire mai l'intera radice community con l'albero del solo firmware.

## CI e costi

Il workflow attivo è `.github/workflows/firmware-ci.yml` alla radice community;
la copia dentro `firmware/.github/` è il workflow standalone di riferimento e
GitHub non la esegue dalla sottocartella. Se cambi i comandi di verifica mantieni
coerenti i due file, adattando working-directory e percorsi al monorepository.

La CI community usa solo `ubuntu-latest` standard, timeout45min per il job SIM e30min per board e
annullamento delle esecuzioni superate sullo stesso ramo. Non configura runner
a pagamento né cache. La modifica FND-03/2 prepara due artefatti, soltanto per
repository pubblici e con conservazione di un giorno: backbone.bin e il rapporto
firmware-image-audit. Sono elencati file espliciti, senza chiavi, dump della scheda,
ELF o cartelle di build intere. Il run50231936341/d64ead1 è interamenteverde; download reale/hash/formato
verificati e riga originale FND-03/2 provata per questo sorgente.
Vedere il [rapporto FND-03/2](tools/CI_DOWNLOADABLE_ARTIFACTS_2026-12-18.md).
Per un repository pubblico l'esecuzione su runner standard è gratuita secondo
https://docs.github.com/en/billing/concepts/product-billing/github-actions .
Verificare nuovamente prezzi e quote prima di aggiungere runner o storage,
cambiare visibilità o attivare servizi aggiuntivi.

## Verificare un push

Confrontare SHA pubblicato e main remoto, controllare che esista una sola
versione in firmware/ e che il diff esterno contenga soltanto il workflow
aggiunto. Leggere Actions per gli esiti del commit, senza attribuirgli vecchi
test locali. Gli hash di tools/final_verification.json restano riferiti alla
campagna locale, non a binari ricompilati in CI con descrittori Git diversi.

La CI non prova RF, cablaggio, accuratezza/tempi elettrici, avvio/rollback reale,
heap/stack MCU o eFuse. Delle52 righe fisiche originali ne restano49 aperte;
le3 provate, il conflitto PRG-01 e gli altri criteri sono tracciati nello
[stato corrente](docs/backlog/STATUS.md). Non trasferire al binario CI le prove
della diversa immagine fisica343.

## Checkpoint storico matrice opzionale — 16 dicembre 2026

Questa sezione precede le approvazioni RMT/CPU/USB/priorità/worker successive. Lo stato corrente è nel [rapporto del17 dicembre](tools/OTA_FINALIZATION_2026-12-17.md) e nella [ripresa](tools/RESUME_2026-12-17.md); le note sotto non revocano quelle approvazioni.

La revisione DEC-MATRIX-20261216 e le capacità Flow sono descritte in
[OPTIONAL_MATRIX.md](docs/architecture/OPTIONAL_MATRIX.md); risultati e ripresa
in [MATRIX_VARIANT.md](tools/MATRIX_VARIANT.md). La scheda è stata riportata
alla diagnostica USB dopo la prova del firmware completo: non presumere che
stia eseguendo Flow. Un problema di memoria all'avvio resta aperto; la proposta
RMT è esplicitamente non approvata. Non applicarla solo perché è presente nel
repository o perché la modifica della matrice era già autorizzata.


## Scaricare e verificare il binario CI (FND-03/2)

Dopo un run Firmware CI con sim e board verdi, aprire Actions, il run e la sezione
Artifacts. Scaricare backbone.bin e firmware-image-audit prima della scadenza
(un giorno). Estrarre gli ZIP; il SHA256 del binario deve coincidere con
image_sha256 e stored_readback_sha256 nel rapporto, riferito allo stesso commit.
Un upload riuscito non basta: il primo collaudo deve effettuare il download reale
e confrontare i byte. Un artefatto CI non è una release né una qualifica fisica;
non flasharlo automaticamente e non attribuirgli le prove della baseline343.

Gli upload richiedono github.event.repository.visibility uguale a public. Rendere
privato il repository non disattiva gli altri job: prima del cambio di visibilità
verificare quote/budget e disabilitare il workflow se non si desiderano nuove
esecuzioni. Non si modificano budget, piano o impostazioni di fatturazione.
Fonti verificate il18 dicembre2026: [fatturazione GitHub Actions](https://docs.github.com/en/actions/concepts/billing-and-usage)
e [upload-artifact v4](https://github.com/actions/upload-artifact/tree/v4).
