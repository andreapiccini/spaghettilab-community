# DEC-COMPILER-OPT-20261217-R2 — protezioni SDK conservate

**Stato: revisione approvata dall’utente con «Approvo la revisione R2».** Non richiedere nuovamente questa conferma; iniziano soltanto le modifiche di build e le prove descritte. L’utente ha già approvato il confronto Performance/Size e la scelta qualificata del piano iniziale. La sua attuazione diretta è stata scartata al confronto delle configurazioni, prima di compilare un’applicazione o scrivere la scheda. Main71a75b3 resta qualificato, la sua CI50163718953 è success. Nessun valore di produzione è cambiato.

## Vincolo emerso e modifica del piano

In ESP-IDF5.5.4, `FREERTOS_TASK_FUNCTION_WRAPPER` dipende da Debug oppure da funzionalità coredump/GDB. La baseline ha il wrapper attivo. Impostando la choice standard Performance, il suo valore scompare. Il wrapper registra e provoca abort se un task termina per errore; serve anche all’unwinding di task top-level. Il Kconfig e il codice `portable/xtensa/port.c` sono stati letti. La configurazione non rispetta l’invariante di conservazione delle protezioni e non è stata usata per un binario.

La presente revisione conserva **tutte le opzioni e il livello di compilazione dell’SDK**, incluso Debug-Og,wrapper,assertion level2,watchdog e diagnostica. Applica-O2 oppure-Os solo alle librerie compilate dai componenti del repository. Nessuna patch SDK, dipendenza Kconfig forzata, coredump,GDBstub o altra funzione attivata per aggirare il vincolo.

## Meccanismo concreto

Aggiungere un helper CMake del progetto e una scelta dichiarata `SBB_FIRMWARE_OPTIMIZATION` con valori `sdk-default`, `performance`, `size`. Nel ramo board, dopo `project(backbone)`, enumerare i componenti registrati. Per le sole librerie statiche dei percorsi del repository `app/`, `middleware/`, `platform/`, `lib/`, `bsp/` applicare `target_compile_options` PRIVATE con la standard-O2/-Os per C/C++; saltare i moduli solo header. Non propagare opzioni INTERFACE o globali e non applicarle a componenti SDK,managed components,assembly o bootloader.

La baseline `sdk-default` non aggiunge override. Le due varianti isolate usano rispettivamente performance e size. Dopo i collaudi fissare come default solo la scelta qualificata, con controllo che i comandi effettivi corrispondano al profilo. Nelle note e nei metadati distinguere esplicitamente **profilo del codice del progetto** e **profilo SDK Debug conservato**; non dedurre l’ottimizzazione effettiva del firmware dal solo menu SDK.

Verificare `compile_commands.json`: l’ultima opzione di ottimizzazione deve essere quella richiesta per ogni sorgente del progetto compilato; per ogni sorgente SDK il livello e le opzioni di protezione rimangono quelli della baseline. Un’eccezione intenzionale di compilazione non va sovrascritta silenziosamente. Ogni differenza delle opzioni SDK è un errore, incluse quelle disabilitate; richiedere wrapper=y e assertion enabled/level2. La guardia non autorizza flag non standard o nuove modifiche di codice C.

## Invarianti, prove e selezione

Tutti i limiti e i gate del [piano iniziale approvato](PROPOSED_COMPILER_OPTIMIZATION.md) restano vincolanti:240MHz,contesti/core/priorità e stack,capacità RMT e catture,1ms/3ms,watchdog e heartbeat,Flow,guard e finalizzazione30s; nessun nuovo task,API,buffer o riscrittura di logiche. Codice C funzionale identico al71a75b3, SDK5.5.4 e bootloader invariati. Sono ammesse soltanto la logica di selezione/controllo CMake descritta e le relative prove/documentazione.

Quattro profili SDK per entrambe le varianti,stesse suite host ottimizzate normali/sanitizzate e concorrenti,audit IRAM/hash/slot. Le suite host già avviabili sono indipendenti dal wrapper FreeRTOS e possono procedere con l’approvazione originale; verificare che la revisione SDK-only della build non ne cambi sorgenti C o comandi effettivi. Non riciclare una prova se cambia il suo input.

Memoria permanente interna non aumentata rispetto al completo qualificato; nessun ridimensionamento delle partizioni o delle altre risorse. Worker4096B,budget complessivo aggiuntivo5120B e minimo512B di residuo osservato nel percorso SDK provato; misurare e confrontare col margine1424B della baseline. Isolare la diagnostica dai test dei tempi e ricavare gli indirizzi dal nuovo ELF.

Ogni candidato sulla scheda deve mantenere fallback sano,trial OTA e limiti originali. Stesso banco:600s,60s senza Flow,risorse,OTA sana completa/conferma al riavvio,solo dopo avvio bloccato/rollback automatico/FW_BOOT_FAILED,poi ripristino completo e60s finali. Conservare tutti i tentativi e non aumentare timeout,disabilitare controlli o falsare la telemetria.

La selezione resta quella approvata: beneficio misurato e nessuna regressione; a parità entro1 punto percentuale preferire più margine di memoria/flash e finalizzazione. Nessun beneficio significa conservare main71a75b3. Se5% non è raggiunto il criterio resta aperto,anche in presenza di un miglioramento; nessun ticket viene chiuso per deduzione. CI,manifest e ripresa devono descrivere il codice realmente provato.

## Conferma aggiuntiva ricevuta

L’utente ha autorizzato **soltanto il diverso meccanismo CMake limitato ai componenti del progetto**, mantenendo l’SDK interamente alla configurazione protetta della baseline e il resto del confronto già approvato. È una variazione del contratto di build rispetto alla sola choice SDK iniziale: per la regola dell’utente è stata segnalata e confermata prima del codice. Non è richiesta nuovamente l’approvazione dei limiti e delle prove rimasti uguali.

## Implementazione e verifiche in corso

L’helper CMake e il controllo `tools/check_compiler_profile.py` mantengono `sdk-default` come default finché nessun candidato supera i gate. Il controllo verifica configurazione SDK completa rispetto alla baseline, elenco dei componenti ammessi, opzione effettiva dei comandi C/C++ e assembly, assenza di flag che indeboliscono i controlli e simbolo del wrapper nell’ELF. `tools/test_compiler_profile.py` supera14 casi, inclusi tentativi di propagazione all’SDK, ordine delle opzioni errato, disabilitazione delle assertion e sorgenti esterni mascherati.

Le suite host usano esplicitamente Command Line Tools21 e MacOSX26.5.sdk, come la baseline già qualificata. Una prima esecuzione con Xcode17 è fallita nel runtime AddressSanitizer prima di `main`: la riproduzione minima, priva di codice firmware, non parte con quel runtime e parte con CLT21 mantenendo ASan/UBSan attivi. Tentativi e log restano conservati. Nessun candidato R2 è ancora qualificato o installato sulla scheda; main resta71a75b3.

## Ripresa CPU del18 dicembre2026

La scheda reale, ancora completa0.0.0/main71a75b3, ha confermato in60,058s CPU68–74%, media73,806%, programma fermo e archivio invariato. Nessun candidato ottimizzato installato.

Performance-O2 è fermata dal compilatore per cinque segnalazioni `maybe-uninitialized` in `mode_manager.c`: chiamate a `mode_manager_current` senza verificare il ritorno. Il getter restituisce errore per puntatore/lock nullo; i percorsi inizializzati sembrano garantire il lock, ma non viene dichiarato risolto né disabilitato il warning. R2 conserva il codice C identico: nessuna correzione C incorporata nell’esperimento e nessun `-Wno-error` aggiunto. Questa variante non è qualificata.

Size-Os compila il completo. La prima guardia è fallita sull’ancora ELF vuota generata dall’SDK: è un file vuoto compilato senza flag-O anche nella baseline, non un componente SDK con ottimizzazione modificata. La guardia ora richiede file esattamente vuoto, target `backbone.elf`, baseline disponibile e comando espanso identico salvo le sole radici source/build. Espande anche i response-file e rifiuta cicli/differenze di flag.20 casi passano, inclusi tentativi di modificare contenuto/protezioni dell’ancora o nascondere flag nel response-file.144unità progetto-Os,1095SDK-Og, wrapper nell’ELF e configurazione SDK identica. Memoria permanente interna344944B contro344968B baseline, delta-24B: non equivale a memoria libera/stack misurati sul dispositivo.

Restano gate degli altri profili, prove software mancanti e campagna fisica approvata prima della scelta. Il fallimento della prima guardia e quello di Performance restano registrati; nessuna promozione main basata su questi soli dati.
