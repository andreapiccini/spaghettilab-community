> **Stato corrente:** R13 esatta ripristinata, SDK/guard boot771/crash0 e controllo fisico60s passati. R29b è una candidata normale in caricamento, non ancora adottata. [Sintesi e procedura corrente](TIMER_DIAGNOSIS_RESUME_2026-12-27.md), [stato macchina](TIMER_LATEST_STATE_2026-12-27.json). Owner157 esclusivo: non rieseguire vecchi comandi. I blocchi USB e gli stati precedenti sotto sono cronologia.

> **BLOCCO USB — stato che prevale sulle cronologie:** owner156 terminato dopo comando100. Il ritorno OTA aR13 ha completato il trasferimento ma **non** Hello/confermaSDK; il firmware avviato è da identificare. Ultima immagine confermataR16,boot753; ultimoR13 verificato prima del tentativo:guard94/boot751. Nessun caricamentoR17. Sorgente operativoR13d7141f4; target medio e massimo<10µs ancora aperto. [Stato macchina](TIMER_LATEST_STATE_2026-12-27.json).

## Ripresa dopo la riconnessione USB

1. Ricollegare solo la Spaghetti LAB alla USB dati, senza altre schede. Nessuna eFuse/chiave/erase o reset di dispositivi estranei. Non riaprire o rieseguire owner156: è terminato e conserva il fallimento.
2. Il nuovo proprietario esclusivo è **solo preparato**, non avviato: `work/runtime-usb-preflight-session157-2026-12-27/session_157.py`. Individua la porta dal seriale1C:29:04:C2:15:24. Verificare UID, modalità, righe e archivio prima di agire. Non cancellare Safe/crash o diagnosticare il firmware dalla sola versione1.0.0, comune alle varianti.
3. Nuova directoryOTA già preparata senza vecchie ricevute: `work/timer-runtime-priority-r16-return-retry-2026-12-27/`. Contiene il binarioR13esatto4b29fd9b...,gli script `install/screen_persistent.py` e `final-guard/screen_persistent.py`. Eseguire come nuovi comandi1/2 del nuovoowner, dopo i controlli; attenderne confermaSDK e guard reale. Nessun replay automatico dei vecchi comandi.
4. Solo dopo tale riferimento, riprendereR17 da `work/timer-task-selection-r17-2026-12-27/` o patch archiviata. È una sonda costruita/auditata, **mai caricata**. Reportv9/706word e lettore archivio;60s fisici con identico fixturefd32c056 e radioREADY, nessun hostbuild durante la misura. Non inferire cause da snapshot conflag o vecchie. RipristinareR13esatta e nuova guard alla fine.
5. Non usare il generico ultimo `sdk-work/backbone.bin`: è un artefatto diagnosticoR17. Scegliere sempre il BIN e ilmanifest con hash della variante dichiarata. Sorgenti correnti e preset selezionata sonoR13, nonR15/R16/R17.

Istruzione temporale dell'utente sempre valida: media e massimo strettamente<10µs; funzioni, capacità, soglie e protezioni intatte. Nessun ampliamento del backlog o delle20righe storiche. MiglioreR13:83184attese,media6,995925µs,max30µs. Rimangono da localizzare i residui; nessun PASS<10 dimostrato.

> **Checkpoint R13 aggiornato:** `timer-round-accounting-candidate`, BIN4b29fd9b49f07445c54bbfd2c90a7ba2e208fd7d73842bc86b1991bf4eaffd3f. Due minuti83.184campioni,media6,995925µs,max30µs,691oltre10. **Media e massimo<10µs ancora aperti.** [Cause, prove e piano](../docs/architecture/TIMER_CAUSES_AND_PLAN_2026-12-27.md). SDK/guard84,boot747/crash0,Standby/vuoto/16FREE/radioOFF/INFO. Regrediti Scheduler/ProgramManagerUBSan e8debug fisici; preset ricostruita con BINidentico. SondeR10/R12 e tabellaDRAMR11 rimosse; archivi di diagnosi non vanno compilati. Nessun main/tag/release.

> **Ciclo atomico attivo: continuare, non chiudere per risultato parziale.** Ultimo normale verificatoR6 `5c8a232e`, preset `timer-debug-empty-candidate`, DEBUG_EMPTY_GUARD ON eWAKE_BITS OFF. Due60s:78.827attese/media7,062453µs/max53/1.145oltre10/2oltre40/zeroanticipi/crash;CPUaggregata89,972%,compute39.121,09/s(+2,17%vscontrolloR3contemporaneo). MacrodeltaDEBUG1solo,SDKuguale,RAMstatica+0,IRAMselezionata8.007B.3gruppiUBSan+debugthreadPASS,8casi fisicidebug+watchreaddgeneration2PASS,guard36fresco10sPASS,boot732/crash0/Standby/vuoto/16FREE/radioOFF/INFO. Owner156 unico vivo dopo36,prossimo37;requires_attentionTRUEstorico da lettore10 eguard17/22falliti perfilecopiati,nonfaultattuale. Non cancellarecronologia. R5risvegli a bit NONadottata(piccoextra1440µs nella ripetizione);R3controllo3dabinterleavato max49,CPU89,981%. Nuoveletturetraccia viaLOGdopoDelete,senzahaltJTAG;594parole/sourceScheduler20dalheader. SondeR4archiviate e rimosse;nessun bloccoUSB inquestociclo. ProssimoR7:traccia suR6 con dettaglioRows e altri rami,poi correzione solo sulla causa. Targetstrettomax<10 nelle conferme sulcaricofissato ancoraAPERTO;defaultv1invariato,no main/tag/release. [Piano e cause](../docs/architecture/TIMER_CAUSES_AND_PLAN_2026-12-27.md). Questo stato prevale sulle cronologie sotto.

> **Stato corrente verificato: R3 checkpoint dopo turno VM installata.** [Cause, TODO e piano](../docs/architecture/TIMER_CAUSES_AND_PLAN_2026-12-27.md), [confronto e limiti](TIMER_POST_SCHEDULER_2026-12-27.md). Due60s:77.407attese/media7,096632µs/max55/1.326oltre10/7oltre40/zeroanticipi/crash;compute38.447,64/s,CPUaggregata89,648%. Solo flag POST_SCHEDULER_CHECKPOINT rispettoR1a6,SDKinvariata,RAMstatica+0,IRAMselezionata8.007B.8casi fisici debugPASS,75casiUBSanPASS;Entry9/10compatto con fallimento memoria minima identico al riferimentoOFF,10/10allocazioneoriginale: NON dichiarare tuttoverde compatto. SDKconfermato,guard10sPASS,boot723/crash0/Standby/vuoto/16FREE/radioOFF/INFO. Owner156 esclusivo vivo dopo7,prossimo8;155chiuso. NessunJTAG dopo normaleR1ripristinata eR3. Vecchio bloccoUSB superato con ricollegamento utente e ripristino protetto. Sonda rimossa dal sorgente e dalla scheda. Defaultv1immutato,no main/tag/release. Prossimo: localizzare i residui sullaR3 prima di un'altra correzione;55 non attribuito retroattivamente. Questo stato prevale sulle cronologie sotto.

> **Stato corrente: R1 recorder inattivo installata e confermata.** [Confronto](TIMER_RECORDER_IDLE_2026-12-27.md) e [cause/TODO/piano](../docs/architecture/TIMER_CAUSES_AND_PLAN_2026-12-27.md). Due60s77414/media7,149779/max64/1645oltre10/12oltre40;compute+2,9955%,CPUaggregata89,887%. Migliora media e frequenza dei picchi, NON massimo.17casiUBSan e16segnali fisiciPASS;guard10sPASS,boot718/crash0/Standby/vuoto/16FREE/radioOFF/INFO. Owner155 dopo7. Sonda precedente rimossa e normale protetta ripristinata: vecchio bloccoUSB superato. ProssimoR2diagnostico con soli marcatori di fase prima di altra correzione; defaultv1immutato. Prevale sulle cronologie sotto.

> **Stato corrente: USB bloccata, ripristino fisico richiesto.** [Diagnosi Meter e ripresa obbligatoria](TIMER_RESIDUAL_PHASE_2026-12-27.md). Tutti gli otto picchi maggiori della traccia attraversano Meter inattivo. Nessuna correzione ancora adottata. Ultima immagine confermata sulla scheda è la sonda742ccff3, NON C20fe; ripristino normale fallito prima del caricamento. Owner154 chiuso, reset mirato fallito LIBUSB_ERROR_IO. Dopo ricollegamento: nuovo owner esclusivo, identità, OTA esatta20fe, confermaSDK e guard prima di altre prove. Codice locale normale e sonda archiviata; stato watchdog dopoJTAG non qualificato. Questo stato prevale su tutte le cronologie sotto.

> **Stato corrente: C lettori Rows installata.** [Diagnosi e confronti A/B/C](TIMER_ROW_READERS_2026-12-27.md): riesameSafety eRecovery individuati nei picchi,non scansione fisica. C due60s:75591attese/media7,490191µs/max59/2781oltre10/zeroanticipi/crash;CPUaggregata90,028%,compute37296,72/s(+2,64%vs951c). A nonadottata sola;Brollbackbuono. C20fe2cc4/SDKconfermato,81casi funzionaliUBSanPASS,GPIOinput/output eRecoverRefusedsuSchedaPASS,guard10sfinalePASS,boot713/crash0/Standby/vuoto/16FREE/radioOFF/INFO. Preset timer-row-readers-candidate verificata suconfigfresca,macroesattamenteuguali;v1defaultinvariato. Sondaarchiviata/rimossa;nessunJTAGdopoRitorno951ceOTAseguenti. Owner154 dopo65,prossimo66;vecchieattention58–63 sono fixture/logerrati,nonstatoattuale. Targettutti<10ancoraAPERTO,nessuna attribuzione delnuovo59 senza traccia.

> **Stato corrente: R1 + watch mask installata.** [Diagnosi e confronto](TIMER_NATIVE_WATCH_MASK_2026-12-27.md): sonda nativa localizza5/8picchi nelwatchround,3/8nelle righe. Nuova correzione senza sonda:36935attese/media8,161365µs/max80/0oltre80/0anticipi/crash;calcolo36335,97/s(+3,77% controR1),CPUaggregata90,630%(delta piccolo). 8casi debug ewatchremove/riaggiuntagen2+catturaPASS,guard10sfinalePASS. BIN951c8b36/SDKconfermato,boot708/crash0/Standby/vuoto/16FREE/radioOFF/INFO. FlagEARLY_WAKE_HANDOFF eWATCH_ROUND_ACTIVE_MASK restanoOFF nei default. Sonde archiviate/rimosse. Owner154 dopo45,prossimo46;nessunJTAG dopoR1ripristinata epoiOTA candidata. R1rollback4b72 pronto ma NON eseguito. Targetpicchi<10 aperto,2760oltre10;ilnuovo80 non è appaiato e non va attribuito automaticamente alle righe. Questo stato prevale sulle cronologie sotto.

> **Stato corrente: early handoff R1 installata.** [Correzione e confronto60s](TIMER_EARLY_WAKE_HANDOFF_2026-12-27.md):35704attese/media8,311954µs/max84/0oltre100/1oltre80/0anticipi/crash;calcolo35016,83/s contro35017,07 normale,CPUaggregata91,113% contro91,434%. Media conservata,differenzaCPU non dimostrata. Candidata4b72e124 protettaSDKconfermata,guard10sPASS,boot705/crash0/Standby/vuoto/16FREE/radioOFF/INFO. NuovaflagEARLY_WAKE_HANDOFF restaOFF nei default; nessuna promozione generale o picco<10 chiuso. Owner154 inattivo dopo34,prossimo35; nessunJTAG. Normale63a pronto perrollback ma NON ripristinato dopoR1. Questo stato prevale sulle cronologie sotto.

> **Ultima indagine: picchi appaiati.** [Causa e limiti misurati](TIMER_PAIRED_STAGE_DIAG_2026-12-27.md): tutti5oltre100 nella sondaR8 passano un risveglio oltre64µs anticipato che ritorna alle manutenzioni. Controllo con collocazione normale:49rami/35759attese,media8,221µs/max104/1oltre100; conteggio non appaiato. Pronto→clock~6µs; debug99/100 senza quel ramo resta distinto. Nessuna correzione adottata; patch diagnostiche su8f257bf. Normale63a ripristinato dopoJTAG/SDKconfermato/guard10sPASS,boot704/crash0/Standby/vuoto/16FREE/radioOFF/INFO. Owner154 inattivo dopo31,prossimo32. Progettare handoff anticipato,non allargare64 o soglie; nessunbootloader/QE modificato. Questo stato prevale sulle cronologie sotto.

> **Ultima prova: ammissione dei servizi.** [Confronto A1/A2, CPU e limiti](TIMER_SERVICE_ADMISSION_2026-12-27.md): A2 media8,081µs/max95 osservato, CPU aggregata91,06%, calcolo97,49% del riferimento; meno casi oltre40µs, nessun beneficio dimostrato sui picchi più rari. Varianti non adottate; patch separate su e43bd6e. Ripristino63a96de5/SDKconfermato/guard10sPASS,boot698/crash0/Standby/vuoto/16FREE/radioOFF/INFO originali. Owner154 esclusivo inattivo dopo14,prossimo15. NessunJTAG o bootloader/QE modificato. Non aumentare ciecamente il quantum e non allargareD10=1000 o soglie.

> **Ultima campagna27dicembre:** [IRQ1→3 scartata](TIMER_IRQ_PRIORITY3_2026-12-27.md). Due60s:media8,247/8,296µs,max86/132,quoteoltre10 invariata;nessun beneficio ripetibile,nessuna nuova modifica adottata. Ripristinato63a96de5/SDKconfermato/guard10sPASS,boot695/crash0/Standby/vuoto/16FREE/radioOFF/INFO originali. Owner154 esclusivo inattivo dopo6,prossimo7;153terminato. Prossimo: piano ammissione passiCLAUDE086,preservando ordine/completamenti/D10reale1000. Bootloader/QE intatti.

> **Stato corrente verificato27dicembre:** [preview in due fasi e confronto MCU](TIMER_TWO_STAGE_PREVIEW_2026-12-27.md). C3–C7 non adottati e rimossi dal sorgente; patch congelate applicabili5dafc52. C6 migliora il timer ma conserva solo91,53% del calcolo; C7 Start incompleto,nessuna misura valida. Ripristinato63a96de5 conSDKconfermato eguard10sPASS:boot692/crash0,Standby/vuoto/16FREE/radioOFF,logINFO originali. Owner153 esclusivo inattivo dopo82,prossimo83. NessunJTAG dopoOTA,niente bootloader/QE modificato. Prossimo: diagnosi transizioneStart prima di riutilizzare preview; alternativaCLAUDE085 ammissione dei servizi lunghi. Non ripetere qualifica completa a ogni tentativo. Target media/picchi<10µs ancora aperto per i picchi.

> Nuova indagine: [margine ack, fase e confronto192](TIMER_PHASE_ACK_2026-12-27.md). B192 diagnostico migliora timing ma perde circa23% di progressi compute: NON adottato. C0 scartato. Owner153 completa50–54: sonda fase tick, lettura dopo Stop e ripristino obbligatorio63a protetto. Nessun bootloader/QE modificato.

> Aggiornamento: [riordino completato e verifiche](READABILITY_FOLLOWUP_2026-12-27.md). Nuovo BIN compilato, misura fisica ancora da eseguire; owner153 ha completato38 comandi, prossimo39. Scheda al riferimento b6, boot675/crash0, radio spente e programma vuoto. Le risposte inattive USB hanno richiesto recuperi logici: nuova barriera di identità prima del caricamento.

> **Stato corrente verificato:** [due prove scartate e ritorno](TIMER_OVER10_DISPATCH_2026-12-27.md).
> BINb6e081da SDKconfermato,ultimo60s39107attese/media7,527604µs/max78,
>1739oltre10(4,4468%),zero oltre80/100/anticipi/crash. Boot675/crash0,
>Standby/programma vuoto/16FREE/radioOFF. Precedente max110 resta storico.
> Due collocazioniIRAM peggiorative rimosse e archiviate come patch.
> Owner153 esclusivo dopo38,prossimo39,inattivo. Prima completare/pushare
> ulteriore leggibilità richiesta dall'utente,poi tornare soltanto al timer.
> Delega architetturale confermata,funzioni invariate,target media/picchi<10µs
> ancora aperto per i picchi. Collaborazione Claude tramite file condiviso.





> **Riordino27dicembre:** [stato e ripresa corrente](STYLE_CLEANUP_2026-12-27.md). Codice formattato/nomi interni aggiornati,compilazioni e regressioni passate;BIN1e1a4951 pronto,stesso codice/dati runtime delc2a41a82. Dopo push riprendere timer/backlog. Owner153 esclusivo inattivo dopo15;nessun comando successivo accodato.

> **Checkpoint27dicembre:** [cache/interruzioni e primo minuto della correzione](CACHE_INTERRUPT_ATTRIBUTION_2026-12-27.md). Candidato wait/coldsplitc2a41a82 installato,primo60s max77/45oltre50/0oltre80;consolidamento sospeso per richiesta di riordino codice,push e poi ripresa. Owner153 inattivo dopo15,USBesclusiva. Prevale sullo stato sotto.

> **Aggiornamento successivo26dicembre:** [timer normale e ripresa corrente](NORMAL_TIMER_PEAK_2026-12-26.md). Prevale sullo stato hardware/owner sotto: varianteR7caff0e79 installata/SDKconfermata,boot662/crash0/16FREE/radioOFF/programma vuoto,owner152chiuso. Due60s:75910attese,media7,692965µs,max86,zerooltre100.8regressioni+guard10sPASS. Il picco85 non è eliminato;flash ancora aperto. I dati sotto restano storici.

# Ripresa: picchi timer durante scritture flash

## Stato corrente verificato

La ripresa dopo il ricollegamentoUSB è completata. Era avviata la varianteB(BIN1e271fb8), identificata tramite hashELF; boot648/crash0/16FREE. La copia interna fast-tail36441611 è stata caricata con confermaSDK e misurata: **non migliora i picchiFlash e non è adottata**.

Sulla scheda è stato ripristinato l’esatto riferimento3ca: SHA256 `3ca9da3f22ae06add0bd70b03ef549adcdee900d827223a5e582032a80843af0`. ConfermaSDK e controllo10s passati dopo l’ultimoJTAG. Ultimo stato: **boot650,crash0,Standby,programma vuoto,16righeFREE,radioOFF**, nessunfault. Il risultato normale precedente resta72769attese/7,660061µs medi aggiuntivi/96max/zerooltre100 in due finestre60s. Non è garanzia hard real-time per ogni carico.

Tutte le nuove flag sperimentali restanoOFF nelle preset. Nessunmain/tag/release o criterio allargato. I precedenti record «fast-tail non caricato» e «USB bloccata» sono storici e non vanno riscritti come nuove qualifiche.

## Ultima prova fisica

| Assetto60s | Campioni | Media extraµs | Maxµs | >100µs | >1ms |
|---|---:|---:|---:|---:|---:|
|Normale|35439|7,824120|85|0|0|
|Con3uploadinattivi|35231|9,180977|1831|49|27|

Zero anticipi/crash/already-due. Gli8casi programma/sessione/rollback passano. Witness dopoStop/Delete/radioOFF: **266B copiati inRAMinterna,offset0,4096B disponibili**, hashELF corretto. Non era un fallback. Il massimo1831µs è aggiuntivo: un’attesa da1ms può quindi durare2,831ms nel campione peggiore di questa prova. Rispetto alla precedente finestraB1496max non c’è un beneficio da promuovere; non è una dimostrazione di regressione universale.

RadioREADY non significa traffico dati simultaneo; nessuna acquisizioneADC concorrente in questa fixture. Sono screening, non qualifiche di un’ora o di tutte le funzioni. Non riaprire altre righe della checklist definitiva: il criterio timerFlash resta aperto.

## Connessione di banco

Owner150 mantiene la sola connessioneUSB esclusiva in attesa, senza comandi successivi accodati. Sessione locale91175, PID55919; cartella `work/runtime-usb-preflight-session150-2026-12-26`. Comandi1–8 completati: identità,OTA candidata,8casi programma,minuto normale,minutoFlash,witness,ritorno3ca,guardia10s. Non aprire un secondo client e non rieseguire file con output già esistente.

Se l’owner è ancora vivo, riusare i successivi `command-N.json` solo dopo aver controllato lo stato corrente; nessun replay automatico. Se è chiuso o la scheda è stata spostata, nuova preflight read-only prima di ogni aggiornamento: nativeVID303a/PID1001, serial `1C:29:04:C2:15:24`, UID `30962499065124`, stato/righe/boot/crash/archivio. Non toccare il dispositivo camera estraneo. Su un altroPC creare un owner nuovo: PID/sessioni del Mac non sono trasferibili.

## Evidenze e ricostruzione

Report: [TIMER_FLASH_FOLLOWUP_2026-12-25.md](TIMER_FLASH_FOLLOWUP_2026-12-25.md). JSON in `tools/evidence/2026-12-25-flash-precision/fast-tail-*-physical.json`, `fast-tail-physical-witness.json`, `fast-tail-outcome-2026-12-26.json`. Il file `fast-tail-ready.json` è il manifest pre-prova congelato, non lo stato corrente.

Percorsi locali relativi alla radice del progettoChatGPT:

- candidato/prove: `work/timer-precision-flash-vm-code-fast-tail-ready-2026-12-25`;
- identità iniziale e decisione di ripresa: `work/timer-fast-tail-resume-2026-12-26`;
- ritorno3ca e guardia finale: `work/timer-fast-tail-final-reference-2026-12-26`;
- riferimento congelato: `work/timer-deadline-lead64-2026-12-25`;
- UBSan6suite: `work/timer-precision-fast-tail-ubsan-2026-12-25`.

SDKv5.5.4. Preset `timer-precision-candidate` riproduce il riferimento normale, non adotta gli esperimenti flash. Per ricostruire il solo confrontoB usare le opzioni in `sdk-flash-options.json`, preservando tSUS50µs, RMTIRAM e protezioni originali, senza forzare supporto chip. Per riprodurre fast-tail aggiungere soltanto `SBB_EXPERIMENT_VM_CODE_FAST_TAIL=ON`, le altre nuove flagOFF. `SBB_TEST_VM_CODE_FAST_TAIL` è soloSIM:6suiteUBSan passate,ASan bloccato nel runtimehost prima di main(nonPASS). Verificare su ogni nuovoBIN SDK/macros/sourcehash/sezioni/audit; non attribuirgli automaticamente la prova del vecchioBIN.

Asset invariato:390Bpackage/266Bbytecode, SHA256 `d1f620393d46a5298b9dc9dd066fe906204c2648f22553a91d8904f32731bbd0`. I primi5s includono il trial e le sue scrittureNVS ordinarie; non filtrarli né rimuovere anticipi/already-due. «Normale» significa senza i3upload concorrenti aggiuntivi.

## Punto aperto e possibile indagine successiva

Spostare il solo bytecode inRAM interna non basta. Spostare separatamente i soli handler brevi inIRAM lasciava invece gli operandiFlash: restano due percorsi distinti. Un’eventuale prova combinata va pianificata e misurata, senza presumere che i benefici si sommino e senza superare8192B di codice/letterali/padding. Altre piccole funzioni richiamate nel percorso di ripresa sono ancoraFlash: non è una prova della loro colpa. Prima localizzare/misurare; nessuna nuova soglia o riduzione di servizi.

Dopo qualsiasiJTAG: normaleOTA con confermaSDK prima di misure o fine. La delega timing consente piani ragionati e una variante alla volta; non nuove release, interventi elettrici, eFuse/chiavi/erase o nuovi obiettivi di qualifica.


### Checkpoint R8, ciclo atomico ancora aperto

R8 c4e18959, preset timer-row-empty-prefix-candidate:82.248attese/due60s,
media7,021447µs/max38/897oltre10/zeroanticipi/crash,CPUaggregata89,009%,
work41.401,07/s. RAMstatica+0,stackcatena+48Bentro64,IRAM8155/8192B,SDKinvariato.
3gruppiUBSan+2threaded+nuovocasocompletamentilocali+8casifisicidebugPASS.
Guard49frescoPASS,boot735/crash0/Standby/vuoto/16FREE/radioOFF/INFO.
Piano/cause/limiti inTIMER_CAUSES_AND_PLAN_2026-12-27.md ed evidenze row-empty-r8.
Solo checkpoint,nonchiusuratarget<10;continuare diagnosi mirata sulresiduo.
Nessunmain/tag/release;ritorno5c8R6. Owner156attivo,dopocomando49,prossimo50.


### Checkpoint R9, continuare sul residuo

R9BIN5f91fa98,preset timer-bus-empty-wake-candidate:82.019misure/due60s,
media7,000866/max36/737oltre10/zeroanticipi/crash. CPU/work nelcombined-summary
bus-empty-r9;static+0,IRAM8155,framepublishinvariato.3gruppiUBSan+threadedbus+
composizioneWakeBitsONhost+watchcapturefisicoPASS. Guard55frescoPASS,boot736/
crash0/Standby/vuoto/16FREE/radioOFF/INFO. Targettutti<10ancoraaperto,prossima
sonda tick appaiata senza spostare i simboli normali. Owner156attivo,prossimo56.
Nessunmain/tag/release. RitornoR8c4e esatto. PresetbaseOFFespliciti impediscono
flag residui nella cache;nuovabuild riproducestessaimmagine5f91.
