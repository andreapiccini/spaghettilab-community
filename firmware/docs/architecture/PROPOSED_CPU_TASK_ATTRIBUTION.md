# DEC-CPU-TASK-ATTRIBUTION-20261219 — piano approvato

Stato: **IMPLEMENTATA; MISURA TEMPORANEA QUALIFICATA, CONSOLIDAMENTO APERTO**. Il19 dicembre2026, dopo
l’elenco dei sei passi (punto2: diagnostica temporanea proposta e misura del
suo peso), l’utente conferma «procedi ma dimmmi quando passi ad un punto
successivo mentre operi». Approvazione limitata alla misura descritta qui;
le ottimizzazioni saranno scelte sui dati al punto5. L'utente chiede le attività del
core0, il loro consumo e opzioni da scegliere insieme. Il confronto10Hz ha
misurato73,90→61,25% complessivi, ma non il costo di ogni task. Questa proposta
è distinta dalla R2 del18 dicembre, che resta non approvata; non ne applica
il diradamento dei report. Nessun altro taglio a cadenze/servizi è incluso.

## Obiettivo e requisiti

CTX-01/HLT-02 e mappaD83/D84: ottenere tempiCPU dei contesti e dei principali
worker sul banco reale, per scegliere le ottimizzazioni. Le percentuali devono
provenire da contatori effettivi, non dal numero di risvegli o da stime. SDK
corrente5.5.4 ha già USE_TRACE_FACILITY, GENERATE_RUN_TIME_STATS e contatori
ESP_TIMER attivi, con INCLUDE_xTaskGetHandle=1: **nessun cambioSDK/configurazione**.

## Modifica proposta

- Riutilizzare SBB_DIAG_CPU_PROFILE, defaultOFF, solo per immagine temporanea.
  Protezioni, CPU240MHz, stack richiesti, core, priorità, code e API funzionali
  restano invariati. Nessun nuovo task, heap o accesso alle periferiche.
- Nuova funzioneHAL di snapshot con record portabili limitati a12ID: Safety,
  Runtime, Comm, CANapp, System, USB, CANHAL, I2Cinterno, LED, esp_timer,
  timerFreeRTOS, finalizzatoreOTA. I due `can` sono distinti; non individuarli
  entrambi per nome. Eventuali altri task restano residuo non attribuito.
- Registro privato Platform, solo col flagON, degli handle dei task progetto
  persistenti dopo creazione/inizializzazione riuscita. Pubblicazione atomica,
  nessuna esportazione di puntatori. Registrazione una sola volta perID; una
  sostituzione inattesa invalida il campione. CANHAL si può eliminare su errore
  iniziale: non registrarlo prima dell'esito positivo. TaskSDK permanenti
  esp_timer/timerFreeRTOS risolti con API ufficiale; assenza dichiarata come
  NON_PRESENTE, non0%CPU. OTA è pigro: può legittimamente essere assente.
- Leggere vTaskGetInfo con scansione stack disattivata, un TaskStatus locale
  alla volta. Solo contatori e identificazione/affinità; niente stack/memoria
  grezza, nomi arbitrari o dati dei programmi. Il tempo può includere ISR
  addebitate dal kernel al task interrotto: non è WCET né tempo puro funzione.
- Delta modulari nel tipo dei contatoriSDK, intervallo reale in microsecondi;
  primo campione non primed, overflow/discontinuità/task assenti espliciti.
  Non trasformare contatori mancanti o incoerenti in carico zero. AffinitàSDK
  sconosciuta/libera resta tale, senza attribuzione arbitraria a un core.
- System/Health proprietario dei delta e pubblicazione, intervallo minimo2s.
  Riusare record16B/stream log, aggiungendo ID diagnostici in definitions e
  decoder; nessun nuovo FrameFlow o formato persistente. Massimo24record
  diagnostici nuovi per secondo complessivi, includendo i reportR1 esistenti.
- **Massimo256B statici interni aggiuntivi complessivi rispetto al candidato
  attualeOFF79ab8ac8**, inclusi i contatoriR1, registro e delta. Un solo snapshot
  limitato sullo stack del System esistente, senza aumentarne la dimensione;
  controllare frame compilati e arrestare se il bilancio non torna. Nessuna
  scansione watermark durante il profilo e nessuna nuova asserzione sui margini
  stack fisici senza misura pertinente.

## Confini e file

Interfaccia in hal/system/include/hal_system.h; implementazione/registro privati
in platform/esp32s3/ e letturaSDK sottoHAL. Punti di registrazione condizionali:
hal_platform_services_esp32s3.c, hal_bus_esp32s3.c, hal_can_esp32s3.c,
hal_comm_esp32s3.c, hal_led_strip_esp32s3.c, hal_boot_finalize_esp32s3.c.
System/Health in middleware/health_supervisor/resources.c; ID da definitions,
prodotti generati rigenerati; decoder e documentazione in tools. BackendSIM
con contratto esplicito unsupported/modello solo se necessario, senza fingere
che la CPUhost sia quella del micro. Nessuna dipendenzaSDK sopraHAL.

## Ordine prove e criterio di scelta

Seguire l'istruzione utente del19 dicembre: **prima build/caricamento/prova
sulla scheda**, niente lunghe simulazioni prima di verificarne l'utilità.
Conservare il candidatoOFF79ab8ac8, hash/config/backup, programmaEMPTY e righe
isolate. Acquisire ON con gli stessi600s+60s e senza debugger/halt; confrontare
con OFF e verificare copertura/coerenza dei delta. Misurare entrambi i core,
i12ID ed eventuale quota non attribuita, senza affermare che le sole12voci
esauriscano SDK/interrupt. Prime finestre informative prima del risultato finale.

**Respinta la misura se il carico medio cresce oltre1punto percentuale,
compaiono fault/reset o dati incoerenti**. Non allargare protezioni/budget per
promuoverla. Dopo la prova ripristinare il flagOFF tramite percorsoOTA esistente,
rileggere l'immagine e verificare stato/continuità. End resta30s; nessun secondo
job alla cieca dopo timeout. Recupero solo secondo guide/immagine validata,
senza chiavi/eFuse/partizioni cambiate. La buildOFF restaurata può avere metadata
SDK/hash diversi se ricompilata: identificarla, non chiamarla SHA79 se non lo è.

Solo dopo utilità verificata completare decoder/regressioni/SDK/CI necessari
al consolidamento. Le prove precedenti rimangono legate alle loro immagini.
L'approvazione di questa diagnostica **non approva** modifiche a CAN, USB, LED,
Safety, polling o soglie: ogni intervento sarà proposto con i dati ottenuti.

## Alternative

Riutilizzare solo i contatoriR1 dà carico percore e frequenze, non costo per
attività. Spegnere servizi a tentativi altera il carico e può mascherare difetti.
Un dump di tutti i task richiede array/scansioni maggiori e include dati non
necessari. Debugger/halt altera le misure e può disabilitare watchdog: escluso.

## Esito fisico

[Rapporto del19 dicembre](../../tools/CPU_TASKS_BOARD_2026-12-19.md): 224B statici aggiuntivi, nessun incremento osservato oltre1punto, ripristinoOFF79ab esatto SDKVALID. Core0 81,43%, core1 39,35%, assetto senza peer. Nessuna ottimizzazione implicita; regressioni di consolidamento ancora aperte.
