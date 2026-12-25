> **Esito corrente:** piano approvato; la variante R4 combinata con il controllo del Registry vuoto è stata consolidata e adottata nel profilo `v1-candidate`. [Contratti e prove](../docs/architecture/VM_BUS_RETRY_AND_QUIET_REGISTRY.md). Le varianti isolate non adottate e i loro risultati rimangono cronologia.

# DEC-VM-BUS-RETRY — implementazione e prove sulla scheda

**Esito: implementato e confrontato, non adottato. Il problema dei picchi temporali resta aperto.** Il piano è stato approvato esplicitamente dall’utente. Quattro varianti normali sono state provate, ciascuna con due finestre fisiche da 60 secondi. Nessuna soglia, frequenza, capacità o protezione è stata modificata. Codice applicativo ripristinato al riferimento; patch completa e risultati conservati.

## Comportamento provato

La sola pubblicazione VM tenta subito il mutex. Se è occupato, conserva argomenti e indirizzo dell’istruzione e cede il turno senza pubblicare; gli altri protothread possono avanzare. Il tentativo successivo ripete validazione e mapping; al successo usa lo stesso corpo di pubblicazione una sola volta. Stop/reset/unload cancellano i tentativi; Pause e Step mantengono lo stato coerente, senza ricontare il breakpoint per ogni tentativo. Nessuna coda, allocazione, nuova ISA/formato Flow o esecuzione utente in ISR. I servizi di sistema mantengono le API bloccanti originali.

R1 controlla il retry dopo ogni istruzione; R2 soltanto dopo SYSCALL; R3 ripristina il ciclo veloce originale e usa TURN_READY. R4 anticipa il tentativo nel wrapper, prima di preparare il corpo della pubblicazione, conservando il timestamp prima del tentativo. Sono esperimenti, non nuove baseline.

## Risultati normali

Una sola scheda nativa ESP32-S3, USB e rete, nessuna periferica esterna. SDK 5.5.4, 240 MHz, configurazione SDK/protezioni identiche al riferimento, due radio READY e bytecode originale con attese da 1 ms e calcolo concorrente continuo. Le tre scritture sono normali cambi del nome, ripristinato alla fine. READY non attesta un nuovo traffico GATT/TCP o carico ADC/digitale. Misure sul micro, riscaldamento/Start separati dai 60 s MCU.

**Sono tutti tempi aggiuntivi oltre il millisecondo richiesto:** 44 µs medi significano circa 1,044 ms totali. Le attese sono assolute per chiamata; questo non dimostra una cadenza periodica di 1 kHz o un limite universale. Zero superamenti in un minuto non prova assenza di eventi rari.

| Variante/carico | Attese | Extra medio µs | Extra massimo µs | Extra >1 ms | Anticipi |
|---|---:|---:|---:|---:|---:|
| R19 riferimento ordinario fresco | 29030 | 41.397 | 813 | 0 | 0 |
| R19 precedente con 3 scritture | 29127 | 40.938 | 1331 | 1 | 0 |
| R1 ordinario | 27995 | 60.387 | 716 | 0 | 0 |
| R1 3 scritture | 27957 | 60.537 | 699 | 0 | 0 |
| R2 ordinario | 28291 | 51.386 | 842 | 0 | 0 |
| R2 3 scritture | 28282 | 51.665 | 1407 | 1 | 0 |
| R3 ordinario | 28148 | 43.411 | 726 | 0 | 0 |
| R3 3 scritture | 28126 | 43.496 | 1407 | 2 | 0 |
| R4 ordinario | 28822 | 44.258 | 907 | 0 | 0 |
| R4 3 scritture | 28861 | 43.864 | 887 | 0 | 0 |

R4 non migliora la media: 44,258 µs contro 41,397 µs. Il contatore del calcolo concorrente è 1.977.786 contro 2.001.437 nel riferimento, circa −1,18%: non è una misura della CPU libera. R3 era 1.929.301. R1/R2 sono scartate per la maggiore latenza media; R3/R4 non adottate per mancato beneficio complessivo dimostrato. Il criterio stretto sui picchi non viene allargato.

## Diagnosi del ritardo residuo

La sonda dettagliata R3 è invasiva: media 244,883 µs, massimo 625 µs, nessun raro superamento riprodotto. Nel suo campione peggiore la ripresa era +524 µs, con syscall publish concorrente fino a 389 µs; il massimo lock 116 µs riguarda una scadenza diversa e non va sommato al campione peggiore. Questi non sono tempi del firmware normale.

La sonda successiva, più leggera ma ancora perturbante, ha raccolto 26.758 attese, media 102,799 µs, massimo 1.241 µs e un extra oltre 1 ms. Per la **stessa scadenza correlata**, con zero campioni invalidati:

| Passaggio | Osservato |
|---|---:|
| Interrupt rispetto alla scadenza | 0 µs |
| IRQ → programma pronto | 1.164 µs |
| Pronto → ripresa VM | 24 µs |
| Ripresa VM rispetto alla scadenza | 1.188 µs |
| Extra osservato dal programma | 1.241 µs |

Al momento dell’IRQ era corrente il task `runtime`, fase 2, che nel codice racchiude la gestione dispositivi. R2_REGISTRY_WORKER è OFF: quella manutenzione resta nel Runtime. Questo **non prova** che 1.164 µs siano CPU esclusiva della Registry, né esclude preemption, mutex o pause successive all’IRQ. In quel campione non era corrente TmrSvc: l’ipotesi dell’attesa fra task a uguale priorità resta non dimostrata. Nessuna priorità o politica IRQ è stata cambiata.

**Prossimo passo:** sonda selettiva della fase Registry per distinguere lavoro effettivo, attesa del suo mutex e descheduling. Solo dopo l’attribuzione concordare l’intervento necessario su manutenzione/contesti; non attivare alla cieca flag storici che cambiano più servizi. Il tentativo sul solo bus VM non elimina tutte le altre cause possibili.

## Funzioni e risorse

- **Scheda R4: 15 controlli fisici passati** su rate/deadband/threshold, ordine degli eventi senza duplicati nel carico, byte preservati, STALE→GOOD, unsubscribe e rifiuto di selezioni/operazioni non valide. Nessun riavvio, crash, nuova Safety o modifica dell’archivio nei controlli conclusivi delle prove.
- **Host R3 e R4: 6 gruppi passati**: bus, servizi, interprete, scheduler, debug e retry. I 7 casi nuovi verificano possesso HAL, PC/argomenti conservati, progresso del peer, int/bytes esattamente una volta, breakpoint/Step e Stop/reset/unload. Sono regressioni di stato, non timing MCU. Native pthread, 32 protothread e una nuova qualifica completa radio+ADC+digitale non sono attestati su questi candidati non adottati.
- R4: delta statica linkata 0 B e delta IRAM 0 B rispetto a R19; cluster selezionato 5.599 B. Bitset privato 4 B assorbito dal layout, nessun buffer/heap nuovo. Stack delle funzioni bus preesistenti invariato; wrapper try 48 B come quello normale. BIN +304 B. Non sono nuove misure della RAM libera a pieno carico.
- SDK senza differenze, protezioni HMAC/rollback/assertion/watchdog e verifica cache-safe LED conservate. Nessuna operazione eFuse/chiavi/erase o dispositivo estraneo.
- Prima build della sonda leggera fallita per un warning di indentazione, corretto prima di caricare; metadati conservati. Prima configurazione host R3 senza accesso DNS a Unity: riusata la copia locale già disponibile. Nessun fallimento viene trasformato in PASS.

## Artefatti e ripristino

| Immagine | BIN SHA-256 |
|---|---|
| R19 finale | `e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2b9f88501` |
| R1 | `1a6b3f215b6e0c28023f7a9ee361ae0935cb1171f2cde9e39b0730d315b9134d` |
| R2 | `126314168d89eb76e9c043dc69603eaff2443751e625a962b333488f0543677c` |
| R3 | `642dcdef690c3b857028b3c69348876cd28a554c5ef16eb92b02e96738b2bbb9` |
| R4 | `dc452719412b7e1e5517011607b62cfa1228c7f75e78cfcb8cca660b0e5ff387` |

Le immagini diagnostiche sono distinte e hanno hash nei rispettivi manifest. [Evidenze](evidence/2026-12-25-vm-bus-retry/MANIFEST.json), [patch completa R4 non adottata](evidence/2026-12-25-vm-bus-retry/v1-vm-bus-retry-r4-2026-12-25/DEC-VM-BUS-RETRY-R4.patch), sorgenti/fixture, budget, risultati e decisioni sono conservati. `git apply --check` della patch sul sorgente ripristinato passa; questo non la adotta automaticamente. Percorsi/identità normalizzati; nessun BIN/ELF, chiave, credenziale o log seriale grezzo incluso nelle evidenze della repository.

Ultima OTA: immagine R19 congelata, conferma SDK osservata e guardia 10 s completata. Boot 529/crash 0, nessun programma/slot FF, 16 righe FREE/isolate e radio OFF. Nessun JTAG dopo l’OTA finale: protezioni del boot ordinario. La porta USB è chiusa al termine, nessuna qualifica lasciata attiva.

La cache SDK locale contiene ancora R4: **non caricarla alla cieca**. Per ricompilare riconfigurare esplicitamente `v1-candidate` e rimuovere dalla cache il flag sperimentale VM_BUS_RETRY residuo: dopo il ripristino il sorgente non lo usa. Non dichiarare una ricompilazione identica al BIN congelato senza confronto. Restano aperti TIM-01/TIM-02 e gli altri criteri non coperti dei 106 ticket/256 criteri. Nessun tag/main/release o nuovo push.
