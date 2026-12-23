> **Rettifica23dicembre2026:** `TOPIC_MEMORY_USED` è il massimo fra occupazione heap interno e PSRAM. Nel fallimento simultaneo95,65562% il log3331 riporta `arg1=0`: è **RAM interna**, non PSRAM. La precedente attribuzione e la stima13,43KiB PSRAM sotto sono errate e conservate come cronologia. Con pool interno239911B il deficit nominale per la sola soglia è circa1573B, senza margine di carico. Il recupero recorder resta valido, ma non risolve da solo questo limite. Nessuna qualifica radio simultanea da quei risultati.

> **Approvato e implementato come esperimento il23dicembre2026.** [Esiti fisici e stato di ripresa](../../tools/RAM_TABLES_PSRAM_2026-12-23.md): +15096B interni, entrambe radio avviano ma manca marginePSRAM; nessuna qualifica complessiva o tag.

# DEC-RAM-TABLES-PSRAM-20261223 — proposta da confermare

Motivo: dopo recupero recorder/metadati e FIFO, WiFi+BLE con workerADCgiàcreato esaurisce RAMinterna: primaBLE22407B DMA, duranteinit599B ordinari residui eUSBtimeout, PSRAM168380B. Stato recuperato con resetcontrollato, firmwarea866, radioOFF. Andrea chiede se spostare altro inPSRAM: questa è una proposta concreta, non già implementata né coperta dalla precedente approvazione dei3layout.

Perimetro: RegistryState.entries32(3072B), requests32(1280B), raw128(3072B); Discovery.slots32(4096B), view32(2304B), expected32(1280B). Dimensioni daELFa866. Totale15104B=14.75KiB, recupero netto minore per6puntatori interni e overheadPSRAM. Capacità, timestamp, precisione, token/generazioni, snapshot, messaggi,task/core/lock rimangono invariati. Nessun datoDMA/ISR/portMUX spostato.

Impattoarchitetturale: collocazione/durata/inizializzazione di tabelle condivise tra Registry,Runtime,Comm,CAN eTopology. Conservare metadati caldi/lock/conteggi/epoch all'interno diRegistry/Discovery inRAMinterna; spostare soloarray in2blocchiPSRAMpersistenti startup-owned con2slot aggiuntivi (totale6/8bigstatic). Due flagdefaultOFF indipendenti per misurareprimaRegistry epoiDiscovery; niente migrazione dati persistenti o wire.

File: registry_private.h,device_registry.c,commands.c e ogni sizeofarray utente; discovery_private.h,topology_discovery.c e ogni sizeof/reset/snapshot; allocatoreHALbigstatic esistente senza cambiarne limiti. Auditcompletochiamanti: startupfallito deve lasciare lockNULL eAPIpreinit sicure; nessuna dereferenziazione di pointerNULL, pubblicazione soltanto dopo tutteallocazioni. Reinitprogrammideve usare detach e non liberare tabelle. Eventuali puntatoriDeviceEntry/RemoteBoard sono già task-only e non devono attraversare lifetime o IRQ.

Alternative: controllerBLEinflash recupera16.45KiB ma lascia16.78KiB nello slotapp e rischiOTA/prestazioni; ridurre buffer/capacità o stack nonèperimetro. Spostare indiscriminatamenteTopics/VMcontexts avrebbe rischioIRQ/tempi maggiore.

Rischi: latenzaPSRAM nei percorsi dispositivi/CAN, lockpiùlunghi, cacheoff, nuovi fallimenti startup e pressionePSRAM. Prima di adozione misurareRAMfisica e timing, verificareprogrammi/dispositivi/snapshot/inizializzazionefallita e concurrency, recorder/ADCstopriuso; radio60s e dati conentrambeaccese solo se margine sufficiente, stopalfallimento. CANmulti-board restanonverificato senza banco. Niente dichiarazione sotto caricopieno o tag.

Ripristino: flagOFF e immaginefaseprecedente congelata; se bootfallisce attivare solo OTA/SDKrollback normale, niente erase/chiavi/eFuse. Nuovocaricamento solo dopo confermautente di questo piano.

## Approvato il23dicembre2026

Andrea risponde «si» alla richiesta esplicita di approvare questo piano. Perimetro: Registryprima,Discoverypoi, dueflagdefaultOFF e confronti fisici; capacità e tempiprotetti da verificare. Controllerflash escluso. Registrato prima delle modifiche.
