# Core1: integrazione R1 scartata dopo confronto ordinario

Piano esplicitamente approvato DEC-CORE1-IDLE-WAIT-INTEGRATION, source4322cbf. I nuovi predicati/notifiche hanno preservato lo stato sicuro nel banco, ma ripetere tutte le verifiche di inattività a ogni giro ha annullato il risparmio netto. Nessuna adozione produttivaR1.

| Misura | Riferimento | Candidato | Esito |
|---|---:|---:|---|
| ON Core0, stesso binario/boot1ms→2ms |52,1614%|47,4064%|solo confronto internoR1|
| ON Core1, stesso binario/boot1ms→2ms |54,1192%|38,2609%|solo confronto internoR1|
| ON wait_policy, lordo per campione |332,68µs|335,44µs|nuovo controllo costoso|
| OFF aggregato, riferimento storico |41,9677%|42,2903%|nessun guadagno|
| OFF aggregato, riferimento fresco |41,8710%|42,2903%|+0,4194punti: scartato|

B/UID30962499065124, USB singola/nopeer/noapp/16righe isolate,240MHz/configSDK byte-identica. Segmenti60s; controller con warmup8s attivo. ON98cd7280cd520a65ab494b042bf49515196cda5c2aa8eafc2e7771208bc12a58/1449648byte, OTA75,64s confermata. Controlli di copertura, cause, tabelle32livelli e stato passati. Il filtro ON è passato, ma il suo riferimento include già il costo dei nuovi predicati: non equivale a guadagno sul prodotto precedente.

OFF81d1b469a6ca974f283213089859ec508fb962e14ee14be6ec144b88589dccb5/1442464byte, tutte6sonde OFF, OTA86,17s confermata,60s/31campioni42–43%. RAMstatica produttiva0byte, frame esistenti0delta, helper massimo48byte, extra annidato144byte; IRAM/checksum/config passati. OFF anticipato rispetto alle regressioni host per verificare il beneficio netto prima di investire nel consolidamento; la precedenza delle prove fisiche è istruzione utente. Nessuna regressione nuova applicata/eseguita né qualifica funzionale completa dichiarata.

OFF2716 ripristinato con conferma avvio;60s aggiuntivi **senza altro flash** sul riferimento già ripristinato: media41,8710%,31campioni41–43%, boot158 invariato, Idle/16righe isolate. La differenza negativa del candidato è confermata anche con misura fresca, stesso banco e modalità. Nessun nuovo readbackSDK/slotseq o misura OFF separata percore. Nessun criterio originale chiuso.

[Evidenze ON](evidence/2026-12-20-core1-idle-integration-r1/comparison.json) · [Decisione e confronto fresco](evidence/2026-12-20-core1-idle-integration-r1-off/final-decision.json) · [Ripristino](evidence/2026-12-20-core1-idle-integration-r1-off/bench-state.json).

L’utente ha approvato esplicitamente la [revisioneR2](../docs/architecture/PROPOSED_CORE1_IDLE_HINT_CACHE_R2_2026-12-20.md): riutilizza i predicati/notifiche come base sperimentale, conservando il suggerimento finché non arriva un evento. Budget produttivo nuovo massimo8byte. R1non è mantenuto da solo: la R2 deve dimostrare un guadagno netto e superare correttezza/sempreOFF prima della selezione. Non ridurre le verifiche o allungare le attese oltre2ms senza un altro piano.
