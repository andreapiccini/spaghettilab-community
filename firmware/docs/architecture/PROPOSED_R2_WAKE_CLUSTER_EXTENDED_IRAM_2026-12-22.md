# DEC-R2-WAKE-CLUSTER-EXTENDED-IRAM-20261222

Prima del codice. Andrea approva esplicitamente22dicembre la prova finoa8KiB
RAMcodice:«facciamo una prova evediamo se migliora epoidecidiamo se tenere».
CLAUDE-004 propone estensione,CODEX-010 registra risposta e perimetro.
Deroga SOLO per questa prova:totaleIRAMR2vs25d53<=8192B;nonpromozione,non
aumento dei buffer/stack,nessun'altra capacità/protezione modificata.

## Un cambiamento,solo collocazione

F0db9184 ha mostrato131,277µsmedi su57346attese (2x60s),0anticipi/oltre1ms;
primaqualifica1/10/100+pause/resume passata. Cluster17simboli attualeconsuma
2560Bvs e10,totaleR2vs25d53=3840B. Il tetto8192 permette altrialmassimo4352.

Nuovo SBB_EXPERIMENT_R2_WAKE_CLUSTER_EXTENDED_IRAM defaultOFF,richerdeWAKE_CLUSTER
ON,R2firstresume e vieta vecchioHOT_CODE/worker/osservatori. Solo mappingldgen
separato al posto del file17simboli,conservando tutti i17eaggiungendo:
interpreter:interpreter_run_fragment,services:run_service,svc_time:svc_time_now,
scheduler:scheduler_deadline_refresh,hal_deadline_esp32s3:hal_deadline_arm.
Totale5simboli3231Bprima di literal/relax. Non spostare oggettiinteri o copie
omonime;nessun C/ISA/protocollo/API/task/clock/configSDK diverso e nessunIRQflag.
Dati,tabelle/bytecode e altri chiamati possono restareflash:non cache-off-safe.

## Risorse e rischi

IRAMnuova totalevs e10<=6912 (1280R2preesistenti),vs25d53<=8192.
Statici invariati;aliasDRAM consumato quantoIRAM,verificare al link.
Se oltrecap togliereprima hal_deadline_arm;seancoraoltre fermarsi/scrivereClaude,
non elevareilbudget. IlcostoCPU puòmigliorare,ma internalheapdisponibile cala:
nonconfondere lo startupfree storicoe10 con minimoheaplive delcandidato.
Nessun nuovo monitoraggiospacciato per misuradellostessobinario. L'eventuale
letturametadata/debug si faràfuoridallemisure e richiederàavvionormale dopo.
SDKOTArollback,bootconfirmation,isolamento e stop restano attivi. Noncaricare
se hash/config/placement/memoria/immagine falliscono. Heap/stack completi
restano criterio di consolidamento,non dichiarare v1qualificata da60s.

## Misura e scelta

Una compilazione/link,stessabancosingolaUSB,OTA/verificaSDK,assetb2e427...60s
concompute,osservatoriOFF,Q16/firstresume. Confronto con131,277f0db:<=105µs
beneficioforte→replica60s;105..125parzialevalutareRAM;>=125nonbeneficioutile.
Soglieperinterpretarequestaipotesi,nonriscrivono i criteriVM07originari.
Riportaremedia/min/oltre100/max/oltre1000/early/giàscadute/progressocompute,
boot/archive/crashcounter ecleanup. Funzioni restanoabilitate,nonridurrate.

Sepeggiora/invalidoripristinaref0db9184esattoSDKconfermato+salute10s;e10rimane
ripiego. Dopo beneficio repliche/qualifiche sul vincitore,non suitecomplete
perogni negativo. AggiornareClaude/Andrea conricevuteeconclusioni,nessunmain/tag.


## Nuova prova dopo recupero memoria — 22 dicembre

La prima immagine22simboli9f0a03cf è fallita all'avvio Runtime16KiB e ha
ripristinato f0 via SDK: nessuna sua misura temporale. Non ripeterla invariata.
La bitmap inPSRAM recupera circa8KiB interni ma, da sola, supera D59PSRAM;
quella combinazione non è adottabile. Il recorder compatto conserva43690record
wire12B risparmiando87388B esterni. Dopo download fisico e verificaD59 del nuovo
profilo17simboli, si può confrontare22simboli sullo stesso bilancio.

La delega dell'utente resta valida e il tetto è sempre8KiBR2 totali contro25d53.
Non aggiungere simboli oltre i22 già previsti. Caricare una volta, confermare
avvio/SDK e misurare60s; se manca memoria o peggiorano le funzioni, ripristinare
il recorder compatto17simboli, senza ridurre stack/capacità o alzare soglie.
Confrontare la media contro la nuova baseline compatta, separatamente dai picchi.
Un beneficio temporale non autorizza adozione senza verificare memoria e servizi.
