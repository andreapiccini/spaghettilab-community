# DEC-RUNTIME-R2-WORKER-STACK-4K-20261221 — da approvare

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

**In attesa di conferma esplicita; non implementato.** Cambia il budget di stack
specificato nel piano R2. SecondoAGENTS.md, arrestare soltanto il lavoro dipendente
fino alla conferma; R2 resta approvata nel resto del suo perimetro.
