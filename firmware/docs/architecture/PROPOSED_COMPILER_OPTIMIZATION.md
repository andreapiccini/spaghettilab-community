# DEC-COMPILER-OPT-20261217 — confronto approvato

> **Controllo preliminare:** la choice SDK diretta elimina FREERTOS_TASK_FUNCTION_WRAPPER; esperimento fermato prima della build e del banco. Main resta invariato. La [revisioneR2](PROPOSED_COMPILER_OPTIMIZATION_R2.md) conserva questa protezione con un diverso meccanismo di build e richiede conferma per quel solo cambiamento.

**Stato: confronto approvato dall’utente con «Approvo il confronto e la scelta qualificata».** Non richiedere nuovamente questa conferma. Nessuna configurazione o codice di produzione ancora modificati; gli esperimenti iniziano in copie isolate. La versione qualificata resta main71a75b3, completo343f6ff3. La conferma autorizza soltanto il perimetro e i gate seguenti; ogni altra modifica richiede un altro piano. Le approvazioni RMT/CPU240/USB30/priorità/worker/rilettura restano valide e non vanno richieste di nuovo.

## Problema e fonte della proposta

CTX-01/2 richiede letteralmente «firmware sulla scheda /1 minuto acceso /nessun riavvio, hal_cpu_load<5%» nello [snapshot originale](reference/12_backlog/backlog_e1_hal_bsp.md). Il [completo verificato](../../tools/FW_READBACK_MMAP_2026-12-17.md) misura68–74% sui301 campioni funzionali con programma fermo. L’[attribuzione diagnostica](../../tools/CPU_ATTRIBUTION_2026-12-17.md) orienta verso Runtime/I²C/Safety; pause e stub non ne fanno misure di WCET.

La configurazione effettivamente compilata ha `CONFIG_COMPILER_OPTIMIZATION_DEBUG=y`. La choice standard di ESP-IDF5.5.4 associa Debug a GCC-Og, Size a-Os e Performance a-O2; il bootloader ha una choice separata. Il Kconfig locale e il binario/config corrente sono stati letti, non è un’ipotesi sul firmware installato. Questa proposta non promette che la sola ottimizzazione raggiunga5%: serve misurarlo.

## Modifica precisa autorizzabile

Confrontare **soltanto le due modalità standard dell’applicazione**: Performance-O2 e Size-Os, in copie/configurazioni e build isolate dello stesso sorgente71a75b3. Non applicare ancora una preferenza al main. Cambiare la sola choice `COMPILER_OPTIMIZATION` e le sue opzioni derivate automaticamente; confrontare tutte le altre opzioni, comprese quelle disabilitate, con la baseline.

Mantenere assertion enabled/level2, verifiche stack/heap, diagnostica e protezioni. Nessuna modalità silent/disable, LTO,fast-math, flag GCC personalizzato, patch SDK/NVS o aggiornamento SDK. Bootloader, partizioni, secure boot/antirollback/eFuse e provisioning conservati. I test host dei due esperimenti possono essere compilati con la corrispondente ottimizzazione per intercettare errori esposti dal compilatore; non cambiare fixture e limiti per farli passare.

Il codice C di applicazione, middleware e HAL rimane quello qualificato. Non aggiungere cache, buffer, task, callback, API o nuove logiche per adattarlo a un risultato. Dopo la scelta si può aggiungere una sola guardia di build per rifiutare configurazioni generate rimaste al vecchio livello e documentare il nuovo livello approvato. Gli audit IRAM devono conservare la prova anche con funzioni inlined: se occorre una modifica sostanziale dei checker o del codice, fermarsi e presentare un altro piano.

## Invarianti e criteri di scarto

Stessi cinque contesti, gruppi/core/priorità, stack e capacità; Safety1ms, letture1ms/freschezza3ms, tick1000Hz,watchdog1s/Comm2s/Flow3s,guard di avvio30s e finalizzazione30s. RMT34304B,16 descrittori e256TX/512RX invariati; nessuna riduzione di programmi, catture o registri. La matrice resta riconosciuta da U77 e Flow mantiene le capacità corrette.

Le immagini complete devono restare entro1536KiB; non allargare le partizioni. La baseline1439744B lascia133120B nello slot, ma la modalità performance può crescere: verificare il file effettivo. Non aumentare l’occupazione interna permanente rispetto al completo qualificato; confrontare ELF/map e heap dopo inizializzazione. Non spostare memoria o sopprimere servizi per far rientrare il confronto.

Worker4096B e budget interno aggiuntivo complessivo5120B conservati, includendo allocator/statici e MMU. Ripetere la misura sul nuovo ELF, senza riusare indirizzi o disassemblati. Il margine di stack deve essere misurato e almeno512B nel percorso SDK provato; confrontarlo coi1424B della baseline e registrare ogni differenza. Nessuno stack viene aumentato per compensare l’ottimizzazione. Restano aperti i carichi fisici non esercitabili con la sola USB.

Scartare il candidato con overflow, nuove incongruenze, regressioni dei test, mancato avvio/conferma, timeout, perdita di margini entro i limiti o aumento di memoria permanente. Non disabilitare assert, controlli o deadline, non ripetere una prova invariata fino a ottenere verde. Se entrambe le modalità falliscono o non migliorano la misura, conservare il main qualificato e riportare i risultati.

## Sequenza verificabile e scelta

1. Registrare sorgenti e configurazioni, build pulite dei quattro profili per ciascuna modalità, checksum/hash/limite slot e controlli IRAM. Suite host normali/sanitizzate e concorrenti per i due livelli, senza cambiare contratti o scala dei fixture.
2. Installare ciascun candidato preferibilmente come **trial OTA**, dopo verifica del fallback sano SDK VALID e backup aggiornato. Usare versioni private distinte in copie senza remote; non creare tag di produzione. Se la baseline non conclude l’ammissione entro il suo contratto, non forzare la selezione di un’immagine ignota o allungare i tempi: fermarsi e controllare lo stato.
3. Per ciascuna modalità:600s senza debugger con lo stesso banco Flow e programma fermo,60s senza Flow/Hello esplicito,risorse e stack in sessione diagnostica separata,OTA sana completa e nuova versione confermata al riavvio. Solo dopo, fixture con avvio bloccato,rollback automatico/FW_BOOT_FAILED,senza selezione manuale. Distinguere TaskWDT e scadenza del guard nelle prove negative.
4. Confrontare CPU per finestre e condizioni uguali, massimi e margini, memoria/stack/flash, End e continuità. Non riclassificare CTX-01/2 prima del suo minuto realmente dimostrato sotto5%. Un miglioramento che resta sopra5% lascia il criterio aperto e va dichiarato come tale.
5. Fra i soli candidati senza regressioni scegliere quello con minore carico osservato; a parità entro1 punto percentuale preferire più margine di memoria/flash e di finalizzazione. È autorizzabile applicare il miglioramento misurato anche se5% resta aperto, senza dichiarare il firmware completo. Nessun beneficio misurato significa nessuna promozione della modifica.
6. Fissare esclusivamente il livello scelto nei defaults e nella guardia di build; CI del candidato,binario completo finale e stesso collaudo di ripristino/riavvio/almeno60s senza debugger. Conservare una baseline ripristinabile. Se il banco richiede distacco USB per recupero o avvio a freddo, chiedere quell’azione materiale all’operatore; non simulare la prova.
7. Solo dopo gli esiti pubblicare il candidato qualificato su main, aggiornare architettura corrente,guide,manifest e ticket per le sole righe realmente dimostrate,allineare Desktop/Vault e controllare CI. Il confronto non autorizza altre modifiche architetturali o il completamento indiscriminato dei106 ticket.

## Perché serve la conferma

Il sorgente funzionale rimane uguale, ma cambiano il codice macchina, l’ingombro, gli stack effettivamente usati e i tempi di tutto il firmware. Rientra quindi nella regola dell’utente che richiede un piano confermato prima di variazioni che impattano architettura/risorse/contratti. Nessun valore di configurazione viene cambiato prima di questa conferma.

**Conferma richiesta:** approvare il confronto limitato-O2/-Os,la scelta e applicazione soltanto del miglior candidato qualificato entro gli invarianti sopra,e le prove sulla scheda. Se servono altri cambiamenti oltre questo perimetro,fermarsi per un altro piano.

Fonte primaria locale: ESP-IDF5.5.4 `Kconfig`, choice COMPILER_OPTIMIZATION; SHA256 31eea57d2e6570456f6f283633d0c1d33be698bcb1470ab21f619a1bc553a2ca. Baseline e prove restano quelle pubblicate,non una promessa di prestazioni future.
