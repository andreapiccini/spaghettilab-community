# DEC-REGISTRY-TOKEN-PSRAM-20261222

> **Limite emerso al banco il22dicembre:** la sola bitmap PSRAM porta la memoria
> esterna al95,364336% (97216B liberi su2097132), oltre D59. Non adottare quella
> combinazione né chiamarla salute completa. Il recupero DRAM8028B è reale,
> ma va qualificato insieme alla pressione di entrambi gli heap. Il recorder
> compatto è una soluzione candidata separata, non ancora qualifica integrale.


Piano prima del codice. Andrea autorizza22dicembre cambi architetturali per
l'ottimo fra tempi,CPU,RAM e tutte le funzioni con buon margine (CODEX-015).
CLAUDE-008/CODEX-016/017:spostare la bitmap token completa,non ridurne capacità.
Misura f0 attuale:131,277µs medi,DRAM ordinaria libera4631B,RTC7788B nonDMA.
La prova22simboliIRAM fallisce Runtime16KiB:prima recuperareRAM per funzioni.
DEV-01..04,HAL-01..03,CTX-01,PRG-03..05;D79/82/83/85 e token16bit invariati.

## Un esperimento di collocazione dati con lifetime esplicito

Nuovo SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM defaultOFF. Solo bitmap8192B di
RegistryState inPSRAM,metadati/lock/entry restanoDRAM. Tutti65536bit conservati,
nessuna lista sostitutiva:token tardivi conservano le regole originali.
HALbig usaPSRAMsuESP,memoria tracciatasuSIM. NessunSDKinMiddleware,nessun
accessoISR oDMA a questa bitmap. Flash/cacheoff impedisce giàRegistryflash;
API/ISA/Flow/protocolli/capacità e servizi invariati. Nessun altro datoSDKmigrato.

Nuove APIHAL sperimentali startup-only:hal_big_static_alloc(size,&slotstatico)
ehal_big_static_release(&slot). Massimo8prenotazioni private (96B suESP32).
Identità=indirizzo di slotstatico,nonvalore delpuntatore. Init ripetuta rende
lastessa prenotazione;memsetRegistry può azzerare slot senza perdere ownership.
SIMreset svuota tabella e libera blocchi dopo averfermato i thread;successiva
init ignora il valorepointerstale e assegna memoria del nuovo boot. Nonfree
vecchi pointer che malloc potrebbe averriusato perunaltromodulo.
HALbig_free rifiuta i blocchi riservati;release esplicito rimuove prenotazione,
libera solo il suo blocco,azzera slot. Se free fallisce ripristina ownership.
Slotdeve avere duratafirmware,API nonconcurrenti durante esecuzionecontesti.
Nessuna allocation o release in hotpath,ISR oprogramStop:bitmap vive fino reset.

Registryinit azzera stato,prenota/riassocia8192B,pulisce tutti i byte,poi crea
lock e registraHealth. Fallimento prenotazione lascia lock/bitmapNULL;fallimento
successivo rilascia la prenotazione e invalida lock,senza nuova memoria persa.
Init/cleanup non sono operazioni ammesse suVM/Registry attivi,comecontrattoattuale.

Contatore32bit token_used inDRAM,sotto lo stesso registry.lock:reserve conta
solo transizione0→1,retire solo1→0,cancel_all pulisce8192B solose count>0 e
azzera count;late replyPOSTED dopo cancellazione non causa underflow. Quiet
usa count dopo i controlli delle richieste,coda eposti originali. Modificare
entrambi gli usi sizeof del vecchioarray con REGISTRY_TOKEN_BYTES8192u.
Nessuna nuova pubblicazione dihint/B/worker nel confronto;capacitàinvariate.

## Risorse e verifiche rapide

Recupero atteso~8KiB DRAM meno pointer/contatore/tabellaHAL96B;PSRAM+8192.
Rischi:ownership su reset/initfallita,bit/count divergenti,tokens tardivi,
latency delle operazioni comandate inPSRAM,layout. Testmirati primaOTA sui
nuovi contratti (idempotenza/reset/errore/freeguard/bit65535/POSTED/quiet).
Nonqualificano tempiMCU. PoiSDKhash/configIRAMprofilebasef0,unupload e60s:
mean<=140µs senzaanticipi,picchi sempre riportati;non atteso beneficioCPU dal
trasferimento. Stessa sonda metadatafuoridallamisura,DRAMordinaria~12,7KiB
attesa,da misurare e noninferire. Controllare anchebus/pulse/ADC/capture/sampler
lazyecombinazioni ammesse:il recuperolibero nonqualifica da solo le funzioni.

Fallback:f0db9184esatto SDKconfermato se errori/regressioni,senza allargare
stack/buffer/soglie o ridurre operazioni. Solo dopo beneficioRAM e nessuna
regressione riesaminareestesaIRAM8KiB,oppure timercompensato;noncombinarli qui.
AggiornareClaude/Andrea e architettura;nessunmain/tag/release/eFuse/erase.

## Precisazione prima della correzione di init

La prova mirata ha rilevato che una initRegistry ripetuta alloca nuovamente
4096Bdi HealthPublications giàinPSRAM (comportamento preesistente). Nel nuovo
profilo anche questa memoria riusa una prenotazioneHAL idempotente e la
rilascia suerrore di registrazioneobserver. Non cambia la sua collocazione,
capacità o uso runtime. Serve a rispettare il contratto di reinit senza
mascherare una perdita con un test più debole. Bitmap eHealth occupano due
slot degli8privati;riservaBitmap gestita tramite slotstatico separato dal
RegistryState per renderne esplicita la proprietà fuori dal suo memset.
Sizeincoerente su stesso slot ritornaerrore eoutNULL,con ownership conservata
nel backend fino release/retrycorretto. Ricevuta del primo testfallito conservata.
