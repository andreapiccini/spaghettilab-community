# DEC-SDK-SIZE-20261218 — estendere Size al codice SDK mantenendo le protezioni

**Stato: approvato il18 dicembre2026 con «Approvo il piano SDK Size». Nessuna modifica di compilazione SDK ancora applicata a questo checkpoint.** La revisione R2 approvata limita l’ottimizzazione ai componenti del progetto e conserva SDK-Og. Questo piano estende quel perimetro con la conferma esplicita ricevuta; non richiederla nuovamente. Non richiedere nuovamente le approvazioni RMT/CPU240/priorità/worker/mmap o R2 già ricevute.

## Problema ed evidenze disponibili

Obiettivo: ridurre CPU e RAM sulla scheda fisica, preservando comportamento e architettura. Il criterio originale CTX-01/2 resta CPU<5%, senza riavvii per almeno60s. Il completo qualificato343f6ff3 misura68–74%, media73,9037% sui301campioni del600s originale; una nuova prova60,058s conferma media73,806% e l’hash letto dalla flash è identico.

R2 Size: progetto-Os/SDK-Og, stessi sorgenti funzionali e configurazione SDK. Quattro profili compilati,153test normali+153ASan/UBSan+38concorrenti+38concorrenti sanitizzati superati; trasferimenti immagine e fixture verificati, wrapper nell’ELF, assert level2. Statico interno board344944B contro344968B baseline, delta-24B. Il binario completo1385632B/SHA75c57f1f93a92c3229569a1f886a7d1953470cac3610278d9de2ea150f4d39b8 è stato aggiornato realmente nello slot0, confermato SDK VALID e riletto per hash. La prima finestra post-OTA60s rileva70–73%, media71,3548%; il600s con assetto identico è in corso al momento della proposta. Queste prime letture dimostrano che il5% non è raggiunto; non sono ancora il confronto finale600s.

Performance-O2 del progetto non compila per cinque maybe-uninitialized in mode_manager.c: non sono stati nascosti e il codice C non è stato modificato per aggirarli. La variante resta esclusa. Le istantanee RTOS precedenti orientano verso Runtime, Safety e workerI2C; includono pause diagnostiche e non sono WCET. Il carico elevato non viene risolto cambiando la formula della telemetria o riducendo il servizio.

## Modifica precisa proposta

Aggiungere **un profilo sperimentale `size-with-sdk`** al selettore CMake esistente, mantenendo i profili R2 e il default attuale fino alla qualificazione. Il nuovo profilo applica la sola standard-Os PRIVATE al C/C++ delle librerie statiche del progetto e dei componenti sotto il percorso SDK configurato `$IDF_PATH/components`.

Conservare integralmente la configurazione Kconfig della baseline, incluse tutte le opzioni disabilitate: choice SDK Debug, `FREERTOS_TASK_FUNCTION_WRAPPER=y`, assertion enabled/level2, stack/heap checks, diagnostica e watchdog. **La configurazione delle protezioni resta Debug; la generazione del codice C/C++ SDK passa da-Og a-Os.** I due aspetti vanno riportati separatamente nel manifest e nei rapporti: non chiamare l’SDK interamente invariato dopo questa modifica.

Escludere header-only/INTERFACE, assembly, bootloader, managed components e componenti esterni non riconosciuti. Non propagare opzioni globali o INTERFACE. L’ancora ELF generata rimane esattamente quella vuota della baseline, con comando completo espanso confrontato. Non sovrascrivere eccezioni intenzionali del compilatore; una differenza inattesa interrompe la prova.

Nessuna patch SDK, sorgente C/C++ funzionale, protocollo, ISA, dato persistente, partizione, task, buffer o logica applicativa modificati. Nessun aggiornamento SDK/toolchain, LTO,fast-math,NDEBUG, rimozione warning-as-error, coredump/GDBstub o protezione attivata/disattivata per aggirare dipendenze. Se Size SDK espone un errore di compilazione, fermare quella variante e documentarlo; questa proposta non autorizza correzioni di logica o deroghe ai controlli.

## File e compatibilità

- `cmake/firmware_optimization.cmake`: selezione, classificazione dei componenti progetto/SDK e opzioni PRIVATE per lingua.
- `tools/check_compiler_profile.py`: leggere opzioni effettive incluse response-file, controllare separatamente progetto/SDK/assembly/esterni, configurazione identica e wrapper nell’ELF. Non affidarsi alla sola etichetta Kconfig.
- `tools/test_compiler_profile.py`: casi reali CMake e negativi per confini SDK, esclusioni, propagazione, protezioni, ordine delle opzioni, response-file e ancora vuota.
- Documenti di profilo, rapporti/evidenze, ripresa e registro della decisione.

Nessuna migrazione di dati e nessuna nuova capacità da annunciare a Flow. Scheda disponibile senza U77/CH446Q: capacità matrice/riferimento bufferizzato semprefalse. Repository e Vault mantengono le specifiche originali e i precedenti risultati.

## Invarianti e gate

1. CPU240MHz; stessi core/task/priorità, stack e ownership; Safety1ms/freschezza3ms; WDT1s, Comm2s, Flow3s, boot/finalizzazione30s e Begin60s invariati. RMT16descrittori,256TX/512RX,pool34304B; catture262144campioni/512KiB e limiti programmi invariati.
2. Sorgenti funzionali C/C++ e SDK hash-identici alla baseline dell’esperimento. Configurazioni SDK complete confrontate in tutti e quattro i profili. Verificare anche i comandi: l’unica variazione di codicegen autorizzata rispetto a R2 è l’ottimizzazione SDK-Og→-Os. Preservare gli altri flag e le protezioni; distinguere solo metadati attesi di versione/data e radici di build nei confronti.
3. Nuovi test della selezione/guardia. Le suite funzionali host Os già completate sono riutilizzabili **solo se** sorgenti, header, definizioni e comandi effettivi host sono identici: la modifica SDK-only non deve cambiare il ramo SIM. Conservare il confronto degli input; rieseguire ciò che cambia, senza attribuire a un nuovo input il risultato vecchio.
4. Nuove build SDK board/bench/demo/usb_echo, audit IRAM allarme/campionamento, immagini/checksum/slot, pool e memoria. Nessuna crescita della memoria interna permanente rispetto al completo qualificato344968B; misure libere/minime/blocco massimo e stack restano separate dal conto statico. Bootloader sulla scheda e partizioni non riscritti.
5. Trasferire i nuovi binari nei runner normali/sanitizzati, conservando i nuovi hash. Versioni private distinte0.7.x e sorgenti isolate; nessun tag di release creato automaticamente. La sola startup negativa di collaudo è una fixture isolata, come già autorizzato, mai codice di produzione.
6. Prima di nuovi esperimenti SDK completare la misura R2 in corso e, se il5% resta non raggiunto, non dichiararla soluzione finale. Conservare il risultato; ripristinare il completo qualificato343 e verificarne hash, SDK VALID e60s, prima di usare quel riferimento come fallback del nuovo trial. Nessuna promozione main a seguito delle sole prime letture.
7. Solo dopo gate software/approvazione: backup fresco, identità/slot/hash, OTA controllata con fallback sano;600s+60senzaFlow, stesso assetto, programma fermo e righe libere, nessun debugger. Verificare versioni, clock, qualità/freschezza sensori, archivio e CPU. Aggiungere prove su programma senza carichi con attese/topic/stop per controllare i servizi temporali SDK sul dispositivo, senza dedurne accuratezza elettrica non misurata.
8. Risorse con diagnostica separata e indirizzi ricalcolati dall’esatto ELF: worker4096B, budget aggiuntivo complessivo5120B, minimo residuo osservato>=512B; confronto col precedente1424B e4720B. Nessun aumento per far passare il test. Ripristinare il normale avvio SDK dopo debugger.
9. OTA sana completa senza debugger, End<30s, nuova versione/notifica/60s e conferma SDK VALID al riavvio; solo dopo startup bloccata, ritorno automatico e FW_BOOT_FAILED. Registrare se interviene TaskWDT: non chiamarla prova della scadenza30s. Ripristino completo/verifica immagine/60s finali.
10. Applicare un nuovo default solo dopo beneficio CPU misurato e assenza di regressioni nei gate approvati. Nessun beneficio significa mantenere la baseline. Se CPU<5% non è dimostrato, mantenerlo aperto e riferire il valore reale; non chiudere per deduzione gli altri criteri o le prove elettriche/CAN/radio/matrice mancanti.

## Rischi, alternative e ripristino

Ottimizzare anche l’SDK cambia inlining, costo dei driver/kernel e possibili margini di stack/cache/ISR: per questo è una modifica del contratto di build R2 e richiede conferma. Usare un flag standard non rende superflua la qualificazione. Resta obbligatoria la verifica delle protezioni effettive.

Alternative: mantenere R2 (beneficio preliminare modesto); analizzare e proporre ottimizzazioni mirate dei percorsi inattivi, con un piano separato se cambiano contratti; scelta SDK globale Size scartata perché rimuove il wrapper della baseline. Nessuna promessa che questa sola modifica raggiunga5%.

In caso di errore conservare log e immagini, interrompere la propagazione, tornare al precedente slot sano/immagine completa verificata. Non fare erase globale, riscrivere NVS/calibrazione, alterare eFuse o improvvisare pin/cablaggi. L’approvazione richiesta riguarda soltanto questo perimetro di compilazione e i gate; altri cambi richiedono la valutazione prevista da AGENTS/CONTRIBUTING.

Confronto600s R2 completato:71,0199% contro73,9037%, CPU<5% non soddisfatto. [Diagnosi per core](../../tools/CPU_PER_CORE_2026-12-18.md): core0 circa97,2%, core1 circa42,1%, programma fermo. Ripristino della baseline in corso prima dell’attuazione SDK, secondo il gate6.

## Attuazione iniziale e ripristino

Baseline343 ripristinata: slot1/seq6/SDKVALID, hash letto dalla flash e60s senza debugger superati, archivio515 stabile. La prima lettura risorse durante il ripristino non è qualificata: l’osservatore ammetteva solo due distanze stack/end e ha respinto una valida allocazione con span4089. SDK tasks.c e portmacro.h confermano `end=(base+4096-sizeof(StackType_t)) & ~15`; la correzione riguarda soltanto l’osservatore, non stack o limiti del firmware. Tentativo fallito conservato.

Profilo `size-with-sdk` implementato, default invariato.35casi della guardia superati; codice C/SDK non modificato. Equivalenza verificata dei comandi host per tutti i profili (281unità SIM/ASan,301native/nativesanitizzato) e dei sorgenti/header funzionali: riutilizzate soltanto le suite Os con input identici, nuova guardia provata separatamente.

La prima build SDK board è riuscita; la prima guardia si è fermata su metadati storici diversi: nella baseline `PROJECT_VER` IDF è69c257b-dirty mentre il tag firmware è0.0.0. Non sono lo stesso identificatore. Ora sono validati separatamente contro descrizione SDK e manifest/regola Git di cmake/version.cmake, mantenendo il confronto rigoroso di tutti gli altri flag. Non sono stati nascosti warning o cambiati parametri di protezione. Restano le build/gate completi e i collaudi fisici del nuovo SDK prima della scelta.

### Esito iniziale sulla scheda: adozione bloccata

Quattro profili e guardie completati; prima OTA0.7.0 trasferita e avviata, ma gate avvio sano fallito su`esp_task_wdt_reset:task not found`. Esito non ignorato: default invariato e candidato non qualificato. Il confronto diagnostico per core misura95,59%/39,24% contro97,21%/42,07%, beneficio insufficiente a risolvere il carico inattivo. Dettagli, limiti e prove ancora mancanti nel [rapporto CPU](../../tools/CPU_PER_CORE_2026-12-18.md#candidato-sdk-size-diagnosi-non-qualificazione). L’SDKVALID osservato e l’archivio invariato non annullano il messaggio iniziale. La misura continua successiva è diagnostica, non approvazione del candidato; nessuna modifica funzionale o patch SDK è autorizzata per aggirare il problema nell’ambito di questo esperimento.
