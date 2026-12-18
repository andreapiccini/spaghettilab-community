# DEC-WDT-IDLE-HOOK-20261218 — serializzare il callback Idle con la rimozione dal watchdog

**Stato: PROPOSTO, NON APPROVATO, NON IMPLEMENTATO.** La precedente approvazione SDK Size autorizza solo flag di compilazione e vieta patch SDK; questa proposta richiede conferma esplicita perché modifica la sincronizzazione del watchdog SDK. Non dedurre approvazione da inviti generici a continuare o dal goal automatico. Il diverso piano a maschere degli slot remoti rimane separato e non autorizzato.

## Problema, necessità ed evidenze

Ticket interessati:HAL-03,HLT-02,CTX-01,FW-02; contesti, watchdog e conferma del boot descritti nel manuale esistente. Nessuna riscrittura diHealth/Safety/Runtime o delle loro responsabilità.

Il candidato SDK Size0.7.0/SHAdd383107 ha mostrato CPU inferiore nelle misure precedenti, ma la prima OTA sana è fallita sul messaggio `esp_task_wdt_reset: task not found`; non è stato adottato. Il confronto non soddisfa comunque CPU aggregata sotto5%. La correzione proposta serve a rimuovere una concorrenza e permettere la qualificazione, non promette di raggiungere quel requisito.

Diagnosi separata sull'esatta immagine fisica:al secondo riavvio controllato, fermata esclusivamente nel ramo di lookup fallito del watchdog. OsservatiCore1/taskIDLE1,PC42066c83,entryNULL,handle uguale al TCB corrente del kernel e ritorno42066cd6 corrispondente alla call daidle_hook_cb. Fermata preliminare prima del primo health round:armed0/state0; breakpoint verificato su entrambi i core. Nessuna API del firmware chiamata o codice target alterato. [Manifest](../../tools/evidence/2026-12-18-wdt-idle-hook/caller-diagnostic.json).

Nel sorgente SDK5.5.4,esp_vApplicationIdleHook può avere già letto/iniziato il vecchio callback mentre l'altro core esegue esp_task_wdt_reconfigure. Il cambio idle mask3→0 rimuove le registrazioni; il callback in corso entra successivamente inesp_task_wdt_reset e non trova più IDLE1. Il chiamante della riproduzione è osservato; il primo errore storico non aveva un trace e non viene retroattivamente qualificato. Il successivo riavvio normale e60s stabili,archivio515invariato, non costituiscono correzione.

Questa è una correzione del callback già esistente: non aggiunge una nuova logica di supervisione e non cambia chi deve alimentare il watchdog. Prima del codice occorre la conferma di questo piano.

## Modifica precisa proposta

Modificare **solo idle_hook_cb** della copia privataSDK5.5.4 di `components/esp_system/task_wdt/task_wdt.c`:

1. Acquisire lo spinlockSDK già esistente prima di verificare oggetto e mascheraIdle.
2. Chiamare l'attuale reset/reset_user solo se l'oggetto esiste e il bit del core è ancora iscritto, mantenendo lo stesso lock fino al ritorno.
3. Se il callback è ormai disiscritto, terminare senza chiamare reset e senza alimentare il timer. Rilasciare sempre il lock e mantenere il normale ritorno del callback.

Il portMUX della piattaforma supporta nesting sullo stesso core; la riconfigurazione SDK usa già lo stesso schema quando rimuove le registrazioniIdle. il reset interno acquisisce ricorsivamente lo stesso lock. Questo deve essere verificato in build/test e su stack/tempi reali; non eliminare assertion o cambiare primitive per far passare il test. Il controllo e il reset diventano indivisibili rispetto alla rimozione esistente. Nessun nuovo lock,task,cache,contatore persistente o handle.

La funzione pubblicaesp_task_wdt_reset rimane invariata:un task non registrato che la chiama direttamente deve ancora ricevereESP_ERR_NOT_FOUND. Non filtrare log, non trasformare errori generici in successi e non alimentare il watchdog per conto del System daIdle. Restano identici l'insieme dei task effettivamente monitorati prima/dopo il passaggio, la disiscrizioneIdle intenzionale dell'applicazione e la registrazioneSystem.

## Consegna della patch senza modificare l'SDK condiviso

Non scrivere in$IDF_PATH e non influire sugli altri progetti del Mac. Dopo la registrazione dei componenti ESP, sostituire **una sola sorgente** del targetesp_system con una copia generata nella build contenente la modifica approvata. Il target originale, le sue opzioni e gli altri sorgenti rimangono; mantenere gli include privati originari, aggiungendo solo per quella sorgente l'equivalente della directory di header relativa al fileSDK. Nessuna libreriaesp_system duplicata.

Guardie obbligatorie:SDKesattamente5.5.4, file originaleSHA256b885a3115fdaba43e3beca3461a35ef443e75c6517c7626389c309b1178c5450, un solo sorgente sostituibile, hook/versione attesi, originali SDK immutati. Se un controllo non coincide, fallire senza patch parziali o fallback silenzioso. La patch va disattivata/revisionata esplicitamente per un altro SDK; non dichiarare compatibili automaticamente le altre5.5.x. Il supporto corrente senza patch non viene retroattivamente modificato dalla sola proposta.

La sostituzione resta un’opzione sperimentale disattivata nel riferimento: abilitarla solo nelle build private di qualifica0.9.x fino al superamento dei gate. Conservare le intestazioni di licenza SDK nella copia generata.

File previsti dopo conferma:patch revisionabile sottoplatform/esp32s3/patches/,cmake/firmware_sdk_patches.cmake,CMakeLists.txt,guardie/test pertinenti,rapporti e registro. Integrare solo i già approvati helperSize/R3 dal ramo sperimentale, con revisione mirata; non promuovere l'intero ramo né la variante copie vuote scartata. La guardia di compilazione deve riconoscere solo questa copia verificata come sorgenteSDK sostituita e controllarne provenienza/hash/opzioni; nessuna whitelist generica delle sorgenti generate. Non aggiornare semplicemente hash per aggirare verifiche.

## Invarianti e compatibilità

SDKconfig completo immutato, comprese opzioni disabilitate; wrapper task,assertion,stack/heap check,watchdog e livelli di log invariati. Nessun aggiornamento SDK/toolchain,LTO,fast-math,NDEBUG o warning disabilitato. Il profilo di compilazione resta quello R3 già approvato; la sola eccezione nuova è questo hook verificato. C/headers funzionali del progetto restano quelli della baseline corrente, non quelli della variante copie vuote.

CPU240MHz,stessi core/task/priorità/stack/buffer/capacità; Safety1ms/freschezza3ms,WDTapplicativo1s,Comm2s,Flow3s,Boot/End30s,Begin60s invariati. Nessun cambio a partizioni,bootloader,eFuse,NVS,calibrazioni,ISA,Flow o formati persistenti. Variante senzaU77:matrice e riferimento bufferizzato restanofalse. Nessuna migrazione di dati richiesta.

Rischio principale:lock annidato, durata critica e stack del callback durante l'avvio; devono essere misurati. A maschera0 e callback disregistrato non aggiungere lavoro periodicoRuntime. Non aumentare stack o budget né allargare tempi per superare una regressione. Il nuovo blocco critico può influire sull'avvio/IRQ:questa è la ragione della conferma richiesta, non una modifica da applicare prima dell'approvazione.

## Verifiche prima di scegliere un nuovo default

- ControlliCMake/provenienza con casi negativi reali:SDK/hash inatteso,sorgente mancante/duplicata,sostituzione sbagliata,opzioni aggiuntive,SDKglobale alterato. Nessun doppiooggetto e nessuna patch aSIM/assembly/bootloader.
- Buildboard/bench/demo/usb_echo e confronti completi di configurazioni/comandi; manifest separa il cambio intenzionale del solo hook da tutti gli altri input. Verifica wrapper,IRAM allarme/campionamento,checksum/slot,RMT34304B/capacità e memoria permanente interna non aumentata rispetto ai rispettivi riferimenti; candidatoSDKSizeboardentro344968B. Riutilizzare testhost solo con input identici verificati; nuova guardia e ciò che cambia vanno eseguiti.
- Fixture controllate dimostrano che task non registrati restano errori,reset pubblico non è mascherato,taskSystemrimane obbligatorio e mancato feed produce ancora il watchdog previsto. Distinguere le fixture negative dal firmware candidato sano.
- Binari privati nuovi0.9.x,mai riusare0.7/hash/indirizzi; trasferimento dei payload normali/sanitizzati prima della scheda. Nessun tagrelease automatico.
- Baseline343 ripristinata e verificata prima del nuovo trial,backup fresco,unico proprietarioUSB,fallbacksano. Ripetere osservazione del primo health round con indirizzi ricalcolati dall'ELF nuovo, poi riavvii senza debugger e controlli funzionali. Non chiamare una diagnosi con pause prova di latenza o startup sana.
- Almeno20riavvii caldi normali senza debugger conversione/righe/archivio/assenza del messaggio; conservare anche i fallimenti. Confronto600s+60ssenzaFlow conlo stessoIdle1/programma vuoto/sottoscrizioni del riferimento; CPU percore separata,sensori,programma con attese/topic/stop,recorder e deadline. Nessuna qualifica elettrica/CAN/radio per deduzione.
- Heaplibero/minimi/blocco massimo,PSRAM e prefissi delle pile con storie comparabili; controllare ancheIdle0/1 eSystemper il lock aggiunto, senza inventare un limite512B per tutti i task. Worker4096B,budgetaggiuntivo5120B,minimo residuo osservato>=512B invariati; confronto col riferimento4720B/1424B quando ripetuta quella prova.
- OTA sana senza debugger,End<30s,notifica/60s/confermaSDKVALID; negative/rollback autorizzate con fixture isolate e ripristino finale. Non chiamare scadenza30s una prova intervenuta prima tramiteTaskWDT.

Solo beneficio misurato e assenza di regressioni consentono una scelta successiva del default. CPU<5%,deadline±1ms,tutti i carichiRAM e le prove hardware mancanti restano aperti finché non dimostrati. La conferma di questa proposta non approva il piano a maschere o altri cambi ai servizi.

## Alternative e ripristino

Mantenere baseline343 è l'alternativa immediata. Non basta ripetere una startup riuscita o nascondere il log. Disabilitare i controlliIdle di avvio toglierebbe una protezione; mantenerli monitorati anche dopo la riconfigurazione cambierebbe la politica e potrebbe produrre nuovi reset sotto carico. Entrambe sono escluse da questa proposta. Un aggiornamentoSDK avrebbe un perimetro più ampio e richiederebbe un altro piano.

In caso di errore conservare tutte le prove,fermare la propagazione,rimuovere breakpoint e ripristinare normali resetSDK,baseline343/hash/SDKVALID/60s. Disabilitare/rimuovere la sostituzione del singolo sorgente e ricompilare il riferimento; nessunSDKglobale da riparare. Non riscrivere partizioni protette,eraseglobale o improvvisare collegamenti hardware. Se unaOTA è incerta,verificarne lo stato prima di un altro comando. Questa proposta non autorizza alcuna implementazione fino alla conferma dell'utente.
