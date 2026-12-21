# DEC-RUNTIME-R2-WORKER-STACK-4K-20261221 — approvato

## Motivo e perimetro

Il piano R2 approvato specifica un nuovo worker da8KiB. Due immagini sperimentali
non hanno completato l’avvio e il rollback SDK è intervenuto. Nel secondo tentativo,
creando prima Runtime16KiB, il record353ms/0x0D03 indica precisamente
CONTEXT_SERVICE=5 e8192byte: fallisce l’allocazione del nuovo worker.
Non è ancora una misura di latenza R2. [Evidenze](../../tools/evidence/2026-12-21-runtime-r2-startup/README.md).

Proposta: cambiare **soltanto lo stack del nuovo worker da8192 a4096byte**.
Runtime16KiB e tutti gli altri stack, buffer, capacità, timeout, watchdog,
clock240MHz e protezioni SDK rimangono invariati. Nessun uso di PSRAM per stack,
nessuna modifica a partizioni o persistenza. R2 resta sperimentale/defaultOFF.
Il primo carico del worker resta esclusivamente la telemetria già prevista.

Moduli: `app/entry/contexts.c` per la dimensione; HAL ESP/strumentazione di banco
per leggere heap interno e minimo stack libero del nuovo task; documenti e test
di avvio/supervisione pertinenti. Nessuna nuova API Flow o modifica pacchetti.
Non abilitare allocazioni periodiche né trasferire altri servizi per questa prova.

## Alternative e rischi

Mantenere8KiB non ha consentito l’avvio con i due ordini provati. Ridurre stack
esistenti, togliere buffer o protezioni e spostare stack in PSRAM richiederebbe
un piano diverso. Questa proposta non garantisce che4KiB bastino o che il worker
sia la strategia finale migliore. Possibili rischi: esaurimento stack, RAM interna
residua insufficiente, nuova contesa e regressioni dei servizi.

## Verifiche e accettazione

1. Revisionare il percorso completo del worker e i frame compilati, non sommare
   solo i massimi di singole funzioni come se fossero una prova del call stack.
   Conservare i tetti R2 (4KiB statici,12KiB heap iniziale,64KiB testo/4KiB IRAM,
   frame esistenti≤+256B e nuovi≤256B, app≤1536KiB).
2. Costruire e registrare hash/configurazione. Avvio e conferma SDK obbligatori;
   misurare heap interno residuo e blocco massimo realmente disponibili sulla scheda.
   Se non avvia, fermare il tentativo e conservare rollback/errore, senza altri tagli.
3. Misurare il minimo stack libero del worker sul dispositivo durante il carico
   telemetria e le prove di lifecycle/cancellazione. Richiedere almeno2KiB liberi
   in questi scenari; ciò non qualifica servizi non ancora migrati. Controlli di
   overflow SDK invariati. Se il margine manca, non adottare la variante.
4. Solo dopo l’avvio valido: prova fisica60s, delay1ms singolo e concorrente,
   Stop/Delete, epoch e risposte obsolete,32contesti, supervisione, righe isolate,
   integrità USB/archivio. Confronto core1/core0 previsto da R2 solo su immagini
   valide e stesso assetto, conservando risultati peggiori e nessun anticipo.
5. Nessuna promozione senza beneficio misurato e regressioni pertinenti superate;
   alla fine ripristinare25d53 esatta, confermaSDK,60s e funzionali, porta chiusa.

Le successive migrazioni di servizi richiedono nuova verifica dello stack con il
loro carico reale;4KiB non diventano una capacità garantita per lavoro futuro.
Nessun criterio originale viene chiuso e nessuna precisione temporale è promessa.

## Approvazione

**Approvazione esplicita21dicembre2026:** «si approvo+».
Implementazione e verifica nel solo perimetro descritto; nessuna promozione
automaticamente autorizzata. R2 resta approvata nel resto del suo perimetro.

## Correzione emersa nella prova e ripresa controllata

Il primo4KiB (8f355c5f) ha avviato e ricevuto confermaSDK. Lettura aggregata a VM
ferma:3188B liberi sul worker; Runtime14360B, heap aggiuntivo task4456B/code1224B/
timer248B. Snapshot avvio:14759B interni liberi, blocco massimo7680B. Non è
qualifica dopo carico. Nessun dump RAM creato: il primo script è stato respinto
prima dell’esecuzione, poi sostituito con conteggio aggregato.

Prima di avviare i programmi di misura sono intervenuti falsi watchdog Runtime.
Difetto nel nuovo percorso atomico R2: System leggeva now prima dello stamp,
che l’altro core può avanzare nel frattempo; la differenza unsigned diventa
artificialmente enorme. Correzione nel perimetro R2: caricare prima lo stamp,
poi leggere l’orologio; applicare a Runtime e worker. Stesse soglie500ms e altri
lock/watchdog/cleanup invariati. Test deterministico di interleaving e confine
oltre wrap32bit; versione con ordine vecchio fallisce, corretta passa.

Il firmware di riferimento25d53 è stato ripristinato dal caricatoreUSB nella
sola partizione attiva0x1a0000, indirizzo confermato dai log; hash flash verificato.
Nessuna modifica bootloader, tabella, NVS o eFuse; archivio conservato. Safe resta
attiva dopo i falsi riavvii: non è stata aggirata per eseguire le misure.

Per proseguire servono, in quest’ordine: confronto hash/configurazione del binario
corretto; caricamento e verifica di avvio in Safe conVM ferma; consenso al normale
comando ExitSafeMode(confirm=true), che azzera il contatore crash e lascia il
programma fermo; eventuale Delete confermato del solo programma di banco già
usato, per ritornareIdle; nuovo minuto di timing e misure memoria dopo carico.
Consenso esplicito ricevuto21dicembre2026: «Autorizzo uscita Safe e ripresa dei test».
Conservare l’archivio,
nessuna modifica diretta delle impostazioni per bypassare la transizione.
Alla fine resta previsto il ripristino esatto del riferimento.
