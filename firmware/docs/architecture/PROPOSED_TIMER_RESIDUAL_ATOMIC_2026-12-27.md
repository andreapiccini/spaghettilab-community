# DEC-TIMER-RESIDUAL-ATOMIC — ciclo R4 e seguenti

Andrea richiede una sessione unica: iterare sulle cause del residuo fino all'obiettivo osservato di tutti i picchi sotto10µs, senza peggiorare media,CPU o funzioni. La delega temporale autorizza modifiche ragionate anche architetturali; ogni variante mantiene un checkpoint e viene provata60s. Non fermare la sessione soltanto per comunicare un miglioramento parziale. Se il banco non è recuperabile senza intervento fisico,registrare il blocco e chiedere quel solo intervento.

## Riferimento e questioni aperte

Base df4b74d, normale3dab8419:77407attese/media7,096632/max55/1326oltre10/7oltre40,compute38447,64/s,CPUaggregata89,648%. SondeOFF,stessaSDK,240MHz,radioREADY,noADC/traffico radio. Owner156 vivo dopo7. Non assegnare i sette eventi alla causa precedente senza una nuova traccia.

## R4 — localizzazione con lettura finale via log

Riutilizzare la sonda nativa solo-fasi,stesse collocazioni e callback appaiato. Eliminare la necessità di JTAG per leggere il report: la USB ha perso risposte dopo le precedenti sessioni con debugger; è una correlazione,non una causa elettrica dimostrata.

Aggiungere soltanto sotto SBB_DIAG_NATIVE_TIMER_PHASE un getter HAL di una parola del report congelato e un numero di parole costante verificato staticamente. Il getter rifiuta report non congelato o raccolta ancora abilitata. Application Entry emette una parola per giro nei log esistenti, solo dopo Delete e ripristino del livello INFO. Durante il programma non emette log né copia il report. La raccolta rimane a valle del clockVM,otto eventi maggiori,ring64/32confini; i tempi diagnostici non attestano prestazioni normali.

Confine diagnosticoHAL→Entry→diagnostics,nessuna nuova APIFlow/persistenza/chiave. Nessun puntatore arbitrario o dato utente: solo il report temporale privato di questa sonda. Report2376B,594parole,meno di10KiB di log finali nelring esistente64KiB. Nuovo cursore4B,nessuna allocazione/task/coda. Totale dati diagnostici≤4096B,IRAMselezionata≤8192B contando callback/literal/padding. Lettura autenticata attraverso canaleFlow/log già esistente. Nessun arresto core/debugger/reset durante la prova o lettura; getter/cursore/sonda rimossi dal normale prima delle correzioni.

File:headerHAL,hal_deadline/native_timer_phase,interpreter/svc_time/debug,Entry,CMake. Rischi: log persi o incompleti,costo della sonda e marcatori,nuovo indice tra Load/Delete. Validare594indici e payload coerenti,versione/frozen/count,stato privo di programma e radioOFF. Un report parziale non è un risultato valido. Conservare timeline invalide e non attribuire gli intervalli a CPU esclusiva.

## Sequenza e decisioni

1.Compilare e verificare SDK invariata,budget effettivo e percorsi ISR originali.
2.Caricare sonda con confermaSDK;misurare60s stessafixturefd32 e radioREADY.
3.Stop/Delete/radioOFF,leggere tutti i log congelati senzaJTAG.
4.Archiviare e rimuovere sonde;ritorno normale esatto3dab protetto/confermatoSDK.
5.Localizzare la causa e rivedere implementazione/chiamanti/ownership prima di scegliere una correzione;aggiornare il piano con quella causa.
6.Prova60s senza sonda,confronto media,massimo,quoteoltre10/40,anticipi,CPU e lavoro compute. Non tenere varianti peggiorative o che risparmiano lavoro togliendolo.
7.Se utile,conferma e regressioni pertinenti. Se resta un residuo,nuova localizzazione sul candidato,senza chiudere il ciclo come risolto.

Per R5 e successive registrare prima del codice i file e contratti della causa specifica,risorse,rischi e rollback; la delega non autorizza cambi di soglie/capacità,protezioni,clock,SDK,bootloader,eFuse/chiavi/erase o main/tag/release in questo ciclo.

### Revisione della lettura R4 prima del caricamento

La prima compilazione si ferma prima di produrre un'immagine: il getter già esistente diagnostics_profile_level è compilato solo per altri profili diagnostici. Estendere il medesimo guard aNATIVE_TIMER_PHASE in diagnostics.c/header,senza attivare quei profili e senza cambiare la funzione. È usato soltanto a raccolta disabilitata. Il getter del report rifiuta anche versioni diverse da1 o report privi di campioni,evitando emissioni vuote durante init/Load. Conservare il fallimento di compilazione; nessuna immagineR4 iniziale caricata.

## R4b esito e R4c prima della correzione

Report completo letto senzaJTAG:594parole,37014attese/media7,149457/max48,460oltre10/4oltre40,0anticipi/crash;157timelineinvalide contate,8massimi validi.5/8 attraversano Scheduler ordinario,1Rows,2debug. Primo48:callback−66,52µs,pronto+42,65µs,pronto→clock5,35µs,nessun confineEntryintermedio. Non sappiamo ancora se sia il frammento di istruzioni,una syscall o il prefisso Scheduler.

Il primo lettore cercava erroneamente source7:il sorgente generato definisce Scheduler20. Dati già presenti,corretti offline senza nuova misura;1124copie identiche dei record,594indici senza conflitti. Errore conservato. Ritorno normale3dab conSDK eguard passato,boot725/crash0;nessun bloccoUSB in questo ciclo senzaJTAG. Flagattentionowner156 si riferisce al lettore fallito,non a un fault della scheda.

R4c aggiunge marcatori soltanto nelle funzioniFlash scheduler_round (drain/refresh/wake/turno/contabilità) e svc_publish (validazione/istanza/commit/ritorno). Nessun cambiamento funzionale,nessuna istruzione aggiunta al corpoIRAM dell'interprete,nessun dato statico nuovo;stesso tettoIRAM e dati delR4b. Stesso minuto e lettura finale via log con source derivata dalheader. Se la classe diventa interna al frammento o a publish,leggere quel percorso prima di pianificare R5;non abilitare flag di preemption senza verificarne impatto su lavoro utile.

## R4c esito e R4d di localizzazione interna

Report36553attese/max66:due eventi maggiori callback nella richiesta publish,seguiti da contabilità/riarmo;cinque neldebug,unoRows. Primo66:publishoccupa33,48µs dopo la scadenza,poi7,45µs di resto frammento,9,79contabilità,3,51comandi,10,83checkpoint;pronto→clock5,46. Secondopublish53ha22,23µs residui inrichiesta. Tutti8validi,114timelineinvalide contate. Ritorno normale3dab previsto dalciclo.

R4d inserisce marcatoriFlash solo sul percorso preparedVM:prima/dopo trylock,selezione inblocchi32,ultimo confine senzaeffetti,commit,unlock,callback/remoti/risvegli. Gli altri publisherCore0 non scrivono la sonda:marcatori di publishAt ammessi soltanto con prepared nonNULL,unico chiamanteattuale RuntimeVM. Nessun campo o comportamento nuovo,stessi budget. Serve distinguere scansione preparatoria dal commit e distribuzione;non ridurre granulosità o cambiare algoritmo prima deldato. Gli intervalli restano wall inclusivi di interrupt/cache/sonda.

## R5 — enumerazione dei soli risvegli effettivi

R4d localizza i maggiori eventi nel tratto finale publish:il ciclo destinatari occupa26,88–37,75µs nei casi mostrati,seguito dalla contabilità/riarmo delturno. La preparazione non è la causa di questi eventi:callback incommit/delivery,poi ilritardo attraversa risvegli e turno. Source attuale INTERNAL_BUS_SUBSCRIBERS=48,maschera64bit. Corretto il numero64 inizialmente comunicato come numero destinatarî.

Provare il percorso esistente SBB_EXPERIMENT_BUS_WAKE_BITS=ON,senza nuove logiche. Enumera to_wake|overflow conctz e cancellazione delbit meno significativo,in ordine crescente. Per ogniindice mantiene prima warningoverflow,poi hook;nullhook e mascheravuota conservano comportamento. Le maschere sono prodotte da sottoscrizioni validate entro48;ctz chiamato solo suwordnonzero. Capacità48/256,filtri,commit,code,callback eordine restano invariati. Effetto su publisherCore0 eCore1,stessa semantica per entrambi.

Filemodificato per il candidato:soltanto nuova preset timer-publish-wake-bits-candidate derivata daR3. Flag già esistente eOFFdefault. RAMstatica0B prevista,framepublishAt da confrontare(incremento massimo64B ammesso perquesta prova),IRAMselezionata≤8192B eSDKinvariata. Nessun nuovo task/API/persistenza. Rischio:ordinecallback/overflow o limiti maschera; verificare testbus attraverso confine31/32 ecapacità48 dopo beneficio. Prima60s stessafixture,poi conferma e regressioni pertinenti. Ritorno esatto3dab8419 se peggiora. Se altri picchi restano,continuare la localizzazione senza chiudere il ciclo.

### Correzione del riuso delle ricevute prima del consolidamentoR5

I guard17 e22 non hanno girato:assertout-esistente li ha fermati perché la copia delle cartelle aveva incluso una ricevuta precedente(boot725). Tali file sono rinominati come copie non valide,non usati come prova di nuovi guard. Restauri16 e21 invece completati e confermatiSDK;recuperi di sola lettura dopo i guard falliti attestanoStandby/vuoto/16FREE ai boot727 e729. Le cattureR4c/R4d hanno proprie ricevuteOTA/SDK e propri stati iniziale/finale,quindi non dipendono da quelle copie per i valori misurati. Errore conservato e guardfresco R5 accodato dopo24;in seguito copiare solo script/fixture,mai risultati. La precondizione basata sulla copia ininstallR5 non costituisce un nuovo guard;il preflight realeR5 eSDKrestano necessari e registrati.

## R5 non qualificata: ripristino e controllo interleavato

Prima60s:media7,033283/max47,CPU89,963%,compute38329,58/s. Ripetizione:media7,079503/max1440,2oltre100/1oltre1000,CPU90,000%,compute38275,47/s. Nessuna adozione:CPU/lavoro non migliori e picco aggiuntivo reale. Non attribuire automaticamente il1440alla enumerazione dei bit;si verifica a+5,029s dall'inizio della misura,causa nonaccertata. Ripristinare3dabesatta conSDK/guardfresco,e fare60s di controllo nelle condizioni correnti prima di un'altra variante. R5 resta solo preset sperimentale/archivio del tentativo.

## R6 condizionata al controllo R3 — debug realmente inattivo

La classe debug è riprodotta inR4b/c/d. Il giro attuale,anche con activeWatches=0,visita la coda e il ciclo32notifiche. Provare la flag esistente DEBUG_EMPTY_GUARD sulla solaR3,con BUS_WAKE_BITS esplicitamenteOFF(R5nonqualificata). Se il controlloR3 rivela un picco comparabile al1440,prima chiarire quella causa;non avanzare attribuendolaR5.

La guardia include mailboxclaimed,triggerpending,reply,notices,allocated,snapshot,reconfig e tutte le epoche. Le trelettureepoca attuali sono atomiche:Flowtx.c,bus program_epoch_snapshot,VMdebug.c. Ogni differenza impone il percorso completo di cleanup. Watchidle usa la maschera atomica già mantenuta nelriferimento. Publisher mettegliHit sotto watches.lock;remove disabilita sotto lo stesso lock e,quando non restanowatch,svuota i soli eventi vecchi prima delriuso. Unpublisher partito prima può finire prima della rimozione;uno partito dopo vedeenabled0 e non accoda. Ilfiltro publication/cut impedisce che una nuova watch riceva dati precedenti. Nessuna nuova cache o API. Non serve un nuovo contatorependenti:la serializzazione giàesistente copre quelcaso.

Precedentetentativo25dicembre conaltroprofilo:media18,936884/max274;non presumere unbeneficio nella nuovaVM. R6deve superare unnuovo confronto fisico. RAMstatica0B prevista(activeWatches giàpresenteperWATCH_ROUND_ACTIVE_MASK),stack massimo aggiuntivo64B,IRAMselezionata eSDKinvariati. Solo nuova presetderivataR3 conflagON eWakeBitsOFF,nessun cambioalgoritmo o codicedei moduli. Rischi lifecycle,risposte inbackpressure,ultimawatch rimossa/riaggiunta;dopo beneficio verificaretestdebug/watch e casi fisici di generazione2. Rollback3dab esatto se peggiora.

### Controllo interleavato completato e avvioR6

R3esatta dopo rollback:38562attese/media7,101317/max49/679oltre10/zerooltre80/100/1000/anticipi,compute38290,53/s,CPU89,981%. Quindi la piccola differenzaCPU R5 non è attribuibile con certezza alla variante;R5 resta nonadottata per il picco1440 e il risultato misto. R6 viene confrontata conquesta R3contemporanea oltre alla cronologia,senza ereditareWAKE_BITS. Nessuna nuova provaè chiamataqualifica completa.

## R6 confermata e R7 sul residuo corrente

R6due60s:78827/media7,062453/max53/1145oltre10/2oltre40,work39121,09/s,CPU89,972% contro89,981%controlloR3contemporaneo. MacroDEBUG1solo,WakeBitsOFF,staticdelta0,IRAM8007immutata.3gruppiUBSan piùDebugThreadedPASS;8casifisici ewatchreaddgeneration2PASS;guardfresco36PASS,boot732/crash0/Standby/vuoto/16FREE/radioOFF/INFO. È unnuovo checkpoint utile,nonla chiusura deltarget.

R7riusa sonda root-only congetter/log postDelete(R4b),riferimentoR65c8a232e e aggiunge solo inrow_manager_round marcatoriFlash per settingVportRound,completion/fault,epochrecheck,ammissionepending e recovery. Le altre fasi restano osservate; non presumere che53siaRows. Niente nuova logica funzionale,stessi≤4096Bdati/8192BIRAM,nessunJTAG.60s medesimafixture/radioREADY;report594parole/versione/count/doppionicoerenti,poi ritorno5c8esattoSDK eguardfresco. Archiviare/rimuovere la sonda prima della correzioneR8,descritta solo dopo il dato.

## R7 esito e R8 — prefisso righe vuote

R7:38401attese/media7,218093/max53,709oltre10,5oltre40;8massimi validi,354timelineinvalide contate.6/8 attraversano Rows,2Scheduler. Primo53:callback−64,47µs nelcheckpoint13,poi Rows:setting20,30µs,completion/fault17,40,recheck29,46,pending3,53,recovery16,41,ritorno3,76,checkpoint9,38;pronto→clock5,45. L'interrupt arriva prima dell'ingressoRows ma il controllo iniziale può aver già letto pending0:è una finestra reale fra check e servizio. Non dimostrato unlockconteso o una durataCPUesclusiva. Getterrecheck e recoveryhint sono atomici nelprofilo,ma ilreport non separa ilramocondizionale;non chiamare quelle durate attesamutex o cacheprovata. RitornoR6esatto/SDK/guard41PASS.

R8 prova unprefisso privato compatto dirow_manager_round,senza ritardare unservizio. Controlla inizializzazione,prima ricezione locale(comeparte delle32originali),hintwork/source/fault euguaglianza dei dueepoch atomici. Solo quando tuttoprovaassenza dilavoro ritorna;altrimenti chiama ilcorpooriginale conilcompletamento eventualmente copiato,eseguendo setting prima di applicarlo econtinuando fino almedesimo budget32. Se la prima ricezione è vuota ilcorpo riprova dopo setting,comeprima. La copia libera unposto della stessa coda anticipatamente,non conserva puntatori oltre lachiamata;ordine/consegna invariati,nessun dato statico nuovo,stack extra massimo64B. Nessunhint concedeisolamento o modifica Safety:la verifica fisica e ilpercorsoerrori restano identici. Nuovo getterSafety confrontoepochsololettura,compilato soloconentrambi glihintatomici;nessuna querydi ammissione sostituita. Eventi concorrentipubblicanocomeprima e sono elaborati nelgirocorrente o successivo,senza cambiare cadenza. Rischi:primoitemperso/doppio,limite32,statoerrore/fault/recovery,epoche0iniziali. Dopo beneficio testmirati concompletamenti eSafety/recovery,poi fisici debug/row. FlagdefaultOFF,presetderivataR6;SDK/ISA/storage/protocolli invariati.

Prima tentare prefix+getter inIRAM entro8192Btotaliselezionati(code/literal/pad);se nonentra noncaricare e registrareilfallimento,poi rivedere ilpiazzamento senza aumentareilbudget. RAMstatica0Bprevista,capacità/frequenze/stackallocati invariati.60smedesimafixture/radioREADY,confrontaremedia/max/CPU/lavoroutile,conservare solo benefici econtinuare pertarget<10. Rollbackesatto5c8R6,checkpoint182ea79. Autorizzazioneutente temporale/architetturale corrente valida,nessunmain/tag/eFuse.

R8prima buildNONcaricata:opzione aggiunta tardialCMake,dopolacreazionedeicomponenti,quindi macro nonpropagata e piazzamento selezionava ilcorpovecchio intero(+4352BIRAM). Controllominimofallito,nessunflash. R8bsposta ladefinizione prima deicomponenti e verifica lamacro inogniunità,nonallarga ilbudget. FallimentoR8conservato.

R8bcompilamacrocorretta maIRAMesatta8211B,19oltre8192:NONcaricata. R8c mantiene le due lettureepochacquire sempre edaccumula differenze locali;nessuna atomicitàdoppia promessa. Controllorm.lock integrato nellacondizionequiet,casoNULLtorna dalcorpooriginaleHAL_INVALID_PARAM;hal_queue_receive(NULL) è validatoHAL_INVALID_PARAM. Medesimointervento,nessunlimiteallargato.

R8c8203B,ancora11oltrecap:NONcaricata. R8daccumula i treindicatoriatomici work/source/fault inuna mascheralocale;ogni valore nonzero richiede ilcorpocompleto. Sempre stessi acquire/seqcst,trelettureancheinpresenzadilavoro,nessun dato persistente o protezione rimossa.

R8d8203B,ancoraoltrecap:NONcaricata. R8e lascia ilnuovogetterepochcompatto inFlash,e sposta soltanto ilwrapper inIRAM:nessun cambiologicoultimo,stessocontrollohelper. Nonaumentareilcap né cambiareprotezioni/compiler. Misurare ilpercorso complessivo,nonpresumerecheilgetterFlashimpedisca ilbeneficio.


## R9 — nessuna scansione dei risvegli quando entrambe le maschere sono vuote

CheckpointR8fd4f59a,immaginec4e,82.248misure/media7,021447/max38/CPUaggregata89,009/work41.401,07. R7aveva anchedueeventiScheduler;R4didentifica ilciclodelivery/wake26,88–37,75µs nei massimi diagnostici. Ilcorpodi publishAt è invariato fraR4d eR8 salvoflagprovenientiR6che riguardanodebug. Non attribuire retroattivamente il38normale a quelciclo senza una traccia appaiata:è un costoevitabileaccertato,non ancora ilmassimo normaleaccertato.

Ilcodice visita48destinatari anche con to_wake=overflow=0. Inquestocaso ogniif èfalso,nessunhook/log vieneeseguito. R9aggiunge soltanto uniflocale attorno allostessociclo:entrambevuote→nessunloop;altrimenti identicoordine0..47,warningprima hook,stessemaschere e callback. Nessunreturnanticipato che salti epiloghi/sonde. BUS_WAKE_BITS restaOFF:nonriusaR5ctz,non nascondeil1440fallito. Nessuna variazionepercallbackazione/observer/remoti giàeseguiti prima delciclo o commit/qualità/code/payload. Zero RAMstatica/heap/API/stati nuovi,stackframepublishmassimo+16B ammesso senza ridurre stack. CompatibilitàtotaleISA/Flow/storage,nessunperiodo o soglia cambiati;flagdefaultOFF,presetderivataR8.

Rischio:graffe condizionali e composizione conWakeBitsON nelle buildnondibanco. Dopo beneficio testbus con entrambezero,solowake,solooverflow econfine31/32/47 piùsuiteoriginale,compilareancheflagcombinata. PrimaSDKinvariato/IRAM≤8192B/cachesafe,unminutoscheda stessa fixture/radioREADY,confrontomedia/max/CPU/lavoro. RitornoesattoR8c4eSDK/guardsepeggiora. Se utileconfermare econtinuare sulla causaresidua fino target<10;nessunmain/tag. Piani timing giàautorizzati dall'utente.


Riproducibilità delle preset: impostare esplicitamente OFF per i due nuovi flag
nelle basi board/sim, prima delle sovrascritture ON delle candidate. CMake
conserva i valori nella cache: il solo default OFF dell'opzione non ripristina
una precedente build R8 dopo R9. Questa correzione di configurazione non cambia
il profilo R9 già compilato; verificarne immagine e macro con una ricompilazione
prima del checkpoint. Per il ritorno immediato usare sempre il BIN R8 esatto.


## R10 — sonda tick appaiata, prima di correggere il residuo

R9 checkpoint08df496/5f91fa98:media7,000866µs/max36,737oltre10su82.019,
CPU88,991%aggregata/work41.501,07/s. Inentrambe lefinestre la maggiorpartedegli
eventioltre10 cade inunabin di100µs delmillisecondo. È correlazioneperiodica,
nonprovaesclusiva deltick o dell'interaduratadell'ISR.

La sondaNativeprecedente aggiunge174Bselezionati e nonentra conR9IRAM8155B.
R10nonsposta i simboli normali:riusa solo ilringEntryFlash e iltrasferimento
logfinale,ma nonstrumenta callbackGPTimer o interpreter_resume. Registra invece
una singola CCOUNTvolatile inunpiccolohookTickCore1 SDKregistrato all'avvio.
SDK5.5.4port_systick.c chiama esp_vApplicationTickHook prima delkernel tick;
è un punto internoall'ISR,noningresso/uscitacompleti. NessunSDKmodificato,
nessunaIRQmascherata e nessun tick rimosso. Contare l'interohookIRAM+letterali+
padding entro8192B insiemeaisimbolinormali;se nonentra,noncaricare.

Nelservizio time_now due CCOUNT inquadranolastessa lettura originaledell'orologio.
La copia sullo stackVM e laraccolta vengono delegate aunhelperFlash dopo la
lettura;stessi risultato/errori push,nessun dato osservatore prima deltimestamp.
Questocoldsplit è solodiagnostico,nonèpresentatocomemiglioramentonormale.
Un'IRQfra lelettureè rilevata dall'intervallodiCCOUNT;le associazioni diventano
ambigue e sono contate,noneliminate dalle statisticheVM. Ilcollectorricostruisce
lafasealtick dalringgiàcompletato e conservagli8massimiglobaliancheseassociazione
nonvalida. Intervalliwall,nonduratacertificataSysTick. Confrontare anche iltasso
coincidenzeticksottosoglia/oltresoglia,non solo lamaggiore traccia.

Reportversion3 e602word(18header+8record73):conteggiosampleallineatoallafixture,
invalid/futuretick/spanclock>2µsvisibili,nessunfiltro dei tempi reali. Dati≤4096B,
stackextra≤64B,nessunaAPIwire/prodnew,stessiflagfunzionali/SDK/radioREADY.
La sonda è ammessa solo per fixturefd32c056:ilpeer nonusa time_now;perwait si
registrasoltantoctx0. Gli altriprogrammimantengonorisultatifunzionalima nonsono
una campagnadiagnosticavalida.60sfisici,reportvialogdopoStop/Delete,nienteJTAG.
Poi ritorno5f91esattoSDK/guard,archiviare/rimuoveresonda. NessunacorrezioneIRQ
prima deldato,nessunclaimcausaleesclusivodalsolocoincidere. Autorizzazionetiming
correntevalida,nessunmain/tag/eFuse.


R10 prima del caricamento: build/audit8171BIRAM,2968Bdati. Le frame ENTRY dirette
sono svc_time_now32B,helper32B,collector64B:rispettoalservizionormale32B,
+96B,quindinonrispettanoilpreventivo64B. Nessuncaricamentoancora. Perlasola
sondarivedere ilpreventivo afino128Bdi frame diretteaggiuntive;nostatoheap,
nessunarrayautomaticogrande,nessunostackallocatocambiato(16KiBRuntime).
La revisioneè unbudgettemporaneodeldiagnostico,nonunasogliatimer/safetyallargata,
né unnuovocosto delnormalR9. Nonèunaprovadelmassimostackdell'interotask:
memcpy/memsetsonoicallcondivisigiàpresenti,controllare avvio/protezioni/cleanup.
Delegaarchitetturaleutentevalida;preferirequestapiccolaumentotemporaneo a
cambiareilpercorsoosservatoperinseguireunaframearbitraria. Restano8KiBIRAM e
4KiBdati comeprima. DefaultsondaOFF,ritornonormaleesatto5f91.


## R10b — durata kernel e persistenza appaiate

Prima di correggere:misurare la routine xTaskIncrementTickOtherCores,non soltanto
un punto prima delkernel. È definita in tasks.c e chiamata da port_systick.c:
provare linker --wrap sull'undefinedreference e verificare sulcallsite finale.
Ilwrapper registra CCOUNTprima/dopo e chiama lafunzioneoriginale esattamenteuna
volta,preservando ilvalore ritornato. NessunSDKmodificato,IRQsbloccate,nessun
hookaggiuntivoregistrato. Singolersr.ccount perconfine;contare l'interowrapper
IRAM+letterali+padding. Se nonentra8192B noncaricare.

Nellostessominuto registrare due soli timestamp hal_time_us attorno algruppo
SHA/nome/slot inPM_TRIAL_OK (CommCore0). Seqlockdiagnostico consnapshotdopoStop,
nessunpayload,nome,chiave ocredenzialenelreport. Ilbloccocontiene lemedesime3
settings_write,nellostessoordine econstessipercorsierrori/rollback. Nessunarichiesta
di ritardarle o sopprimerle. Ilreportconfrontaintervallo complessivopersistenza
con ciascunpicco:non èancora una misura esclusiva disingola flashAPI.

Reportversion4,617word:25header e8record74. Uncampoperrecord è ilterminekernel;
header aggiunge massimo kernel,begin/end/seqpersistenza,prioritàRuntime eTmrSvc
eaffinitàTmrSvc,letteSDKdopoStop. Stessobracketorologio eflagambiguitàR10.
KernelEnd→clock restaseparato dalla duratainternakernel. Contare ancheroutine
kernel lunghe senzapicchi;nessunfiltro dei tempiVM. Statici≤4096B,frameobserver
Runtimeaggiuntive≤128Bdirette ewrapperIRQ≤64Bdiretti,stackallocati invariati.

Solo diagnosi60s sufixturefd32c056/radioREADY,versione/count/duplicatiprovati,
nessunJTAG. RitornoR9esatto5f91SDK/guard,poiarchivio e sorgentenormale. Non
implementarepinning/priorità/compiler/masking finché questa misura non distingue
kernel,cambio ditask/prefisso e finalizzazione. Autorizzazionetiming giàvalida.


## R10c — registrare la decisione di cambio task

R10b38.859attese/media7,018837/max34;kernel1µs nei massimi33–34,25–28µs dopo
ilritornokernel. Massimokernelcampionato5,5375µs,Runtimepriorità1/TmrSvc1 senza
affinità. Persistenza3settings_write7571µs a5s,nessuno degli8massimi la interseca;
non è ricomparso796. L'intervallopersistenza è misurato,ma la causalità796nonè
ancoraprovata. Iltempo nonè attribuibile alla sola routinekernel.

Aggiungere alwrapper la sola copia delvalore ritornato xSwitchRequired e
conservarla nelrecord dello stesso tick. Noncambiare ilreturnoriginale né lo
SDK. La fonte xPortSysTickHandler chiama portYIELD_FROM_ISR quando quelreturn
è diverso da0. Prima di fare untestpriorità/affinità verificare questa decisione
sugli eventi maggiori. Version5,625word(25header+8record75),report+32B,entro
4096Bdati,medesimi frame ecap8192IRAM;se ilnuovo store nonentra,nonflashare.
Stessa fixture/radio/60s ebracketambigui contati,normalR9restorataSDK/guard.
NessunmaskIRQ o modificafunzionale/autorizzazionenuova. È diagnosi,nonpromozione.


R10c audit8195B,3oltrecap:NONcaricata. R10c2 dichiara ilsolo slotdiagnostico
irqSerial(kernelYield) come atomic_uint32 allineato eusa store/loadrelaxed,
invece delgenerico volatile conbarriera MEMW nonnecessaria persingoloCore1.
Èunoggettoatomicoreale,nonuncast. La decisione ècopiatadopo ilkernel e letta
nelRuntime dellostessoCore;timerbegin/end eflagfuture continuano a invalidare
le coppie attraversate daun'altrainterruzione. Nessuna protezione/lock/IRQ del
firmware cambia. Assertdimensione4B;nonrinunciare a coerenza/metadati per3B.
Verificare codicegenerato ericalcolarecap8192,nessunflash seoltre.


R10c2atomic produce8199B,NONcaricata:nonha ridotto ilcodiceXtensa eintroduce
unletterale inpiù. R10c3ripristina lo slotvolatile32Core1 come tutti glialtri
snapshotISRdelprobe;nessuncast o oggettoatomicofinto. Solo sulwrapperdiagnostico
applica ilprofiloGCCOs peristruzionicompatte,invece dell'O2delprogetto. Ilbody
rimaneCconunachiamataoriginale;controllaredisassembly/return/storeprima del
caricamento. GliSDK eicompilatoriflagdelprogettorestano invariati;èunattributo
solodell'osservatore,nonunanuovaottimizzazioneadottata. Cap8192immutato.


R10c3NONcaricata8199B:ilformatteravevaspezzatolastoreatomicaduerighe e larimozione
nonl'avevacorrisposta. Ilgettereraturnatovolatile,ma lastoreeraancoraatomicmacro;
quella build nonprova ilplainstoreOsdescritto. R10c4ripristinalastorevolatilereale
conassertsostituzione,stessa revisionedi piazzamentoOs. Nessunesitosullascheda
ereditatodal tentativoerrato;nessunfilediauditallargatopersuperarecap.


R10c4plainOs8195B,NONcaricata. R10c5 sostituisce solo lastore delnuovovalore
osservatore con unsingolo s32iXtensa allineato,clobbermemory eoffsetofstatico.
Legittimo solo inquestawrapperISRCore1:lettoreRuntimeCore1 nonpuòeseguire fra
le storesISR;la successivastorevolatilekernelEnd contiene giàMEMW eordina
anchequestometadato prima delritornoISR. Inlettura volatile la coerenza delword
allineato restainvariata; nessunaltroCorelegge irqSerial. Nonèunamodificadelle
primitiveKernel o disincronizzazionedelprodotto. AssertBaseType_t32 eoffset%4=0,
disassemblyverifica unS32I senzaMEMWintermedio,conMEMW prima ditimestampEnd;
chiamata/returnoriginali intatti. Nonusarequestometodo perstato condivisofunzionale.
Compilare/verificare cap8192;seancoraoltre fermarequestavia,nienteulteriori
cambi aifilefunzionaliperfarentrareunasondata. SondaOFFdefault,normaleR9intatta.


## R11 — confronto controllato della sola tabella dei servizi

Vincolo ribadito dall'utente:noncambiare lefunzioni e rispettare le specifiche
Obsidian;target medio emassimo entrambistrettamente<10µs. R10c nonassocia7/8
massimi a un cambio ditask:non cambiare priorità su quellabase. Restano eventi
nelgiroordinarioVM;ilpercorso di ogni SYSCALL cerca nella service_tableFlash e
legge i conteggi argomenti/risultati prima di dispatch. Questo èaccertato nel
codice,mentre il contributo cache al singolopicco nonèancoraisolato.

Esperimento causale a unavariabile:spostare soltanto i medesimi oggetti const
service_table(38×16=608B) e service_count(4B) inDRAM interna con lo schema IDF
noflash_data giàusato nelprogetto. Niente edit alle definizioni/generati o a
funzioniC,nessuna cache derivata,nessunnuovo algoritmo o ABI. Identici tuttii
valori,id,controlli di stack,errori,permessi,risorse e switch. Le stringhe
puntate restanoimmutabili;verificare i loro valori dai due ELF. La tabella
rimaneconst e nonèesposta allaVM per scrittura. Nonèuna scorciatoia delsolo
time_now:siapplica a tuttii38servizi,senza bypass deicontrolli.

OpzioneCMake solo link,nessuna macroCPP nuova:verificare SDKconfig e compile
flagsidentici aR9,sourceC/header identici e bytecodedeisimbolicritici confrontati
separando i letteralirelocati. Resource revisionemassimo640Bstaticiinterni
(612piùallineamenti),nessunheap/stack/buffer/capacità ridotti;IRAM≤8192B
selezionati invariata. Nuova presetderivataR9,defaultOFFespliciti nellebasi.
La nuova occupazioneRAM è ilcosto da confrontare,nonuna sogliaSafety diversa.

Audit ELF:service_count38/size4,service_table608 inDRAM,38recordprimi6byte
identici +stringhearg/resultsidentiche,nessuna residua copia della tabellaFlash;
HMAC/wrapper/assert/WDT/clock e firmwarecompleto invariati. Prima60sfisici
stessafix/radioREADY,media/max/quotelate/CPU/lavoro. Sesenza beneficioo regressivo,
rollbackR95f91esattaSDK/guard. Seutile ripetere60s,VM/debug e radio+ADC/digitale
pertinenti perverificare ilnuovomargineRAM,primadell'adozione. Nessunanuova
qualificaore o requisitoaggiunto. Nonchiamare lacachecausaesclusivadal soloA/B:
riportare la differenzamisurata e continuare la localizzazione se picco≥10.


## R12 — fase alla scadenza dalla lettura originale della VM

R11negativa,rimossa:nessunaltro spostamentodati prima di localizzare meglio il
percorso. R10c colloca7/8massimi inSchedulerordinario,senzatickvicino/yield;
servono i sotto-passaggi dipublish e iltratto ordinario,preservando ilclockVM.

Nuova sonda soloinFlash:nessun hookIRQ/kernel,nessun cambio a time_now,
interpreter_resume o ai30simboliIRAM normali. Schedulerlegge SOLO ilfixture
approvatofd32c056:ctx0L0(count),L10(clockoriginale),L3(extra) fra frammenti;
L0 èincrementatodopoL10/L3,quindileggeungruppocompletato. IlcodiceVM e lafixture
noncambiano. Se countsalta,registraremissed e rifiutare l'attribuzione completa;
seen/countdevono coincidere colrisultatofisico. PeerPC è solounasnapshotalla
raccolta,nonvienechiamataPCall'interrupt.

DueCCOUNTracchiudonounalettura hal_time_us successiva alcampione(percalibrare,
nonpersostituire ilvaloreVM). A240MHzfissi si ricostruiscono CCOUNTdelclock e
dellascadenza dalvaloreVM;incertezza bracket+quantizzazione1µs esplicita.
Monitorareoffsetmin/max/jump fra campioni:bracket>2µs,jump>2µs,storiaringcorta
rendonolatimelineambigua,senza filtrare i tempiVM. Prima verificare lastabilità
dellarelazioneCCOUNT/clock;senonregge nonattribuire le fasi. Nessun JTAG/DVFS.

Ring128inDRAM,8massimiglobalie32marcatoriperpicco,reportv6/628word(20header+
8record76),≤4096Bdati. Marca sottopassiFlash delloScheduler e delpublish solo
preparedVM(Core1);publisherCore0 non toccanoilring. La stessa sonda raccoglie
prima delservizio successivo dopoicheckpoint,senzarientrare nellaVM o trattenere
lock. Ilcampionatore èmoduloScheduler→HALdiagnostica,nonHALcheleggeVM.

Tuttii30corpicriticiscelti e piazzamenti devono risultareidentici alnormalR9;
nessunanuovaIRAMoltre8155B,SDK/protezioni/capacità/stackallocatiinvariati.
TemporaneaAPIpoll soloNATIVE sulloScheduler;frameRuntimeextra≤256Bdiretti
sondafuori dalclock,nessunISR.60sfisici,reportvialogpostDelete,poiritornonormale
5f91SDK/guard earchiviorimozione. Distinguere le fasi accertate da eventuale
interferenzadell'osservatore;nessunaverificatempoinventata se conteggiodiverge.
Autorizzazionetiming/diagnosivalida;noncambiare funzioni perpromuovere iltarget.

## R13 — contabilità ordinaria in IRAM, senza nuovo checkpoint

R12 completa: 37.955 campioni, zero perdite, media7,039837/max57 µs. Nei due
massimi57/51 si vede la coda publish e poi il tratto406→407, rispettivamente
16,31/16,00 µs. Il tratto termina prima del checkpoint408. Le fasi non provano
che tutto questo tempo sia CPU esclusiva (interrupt/cache restano possibili).
Calibrazione dei massimi <1µs, nessun flag; sull'intera prova il bracket supera
2µs in3544 casi, offset globale -730..1205cicli: non attribuire eventi al
singolo microsecondo da questa sonda. Anche fasi meter/program manager compaiono
fra gli otto massimi: nessuna causa unica dichiarata.

Esperimento successivo: spostare soltanto l'identico blocco di contabilità dopo
r2_run in un helper privato IRAM, conservando ordine, orologio di fine turno,
aggiornamenti slowest/turn_us_max/STATUS_DIRTY prima dei comandi e del checkpoint.
Nessun checkpoint anticipato: evitata così la possibilità di applicare metriche
vecchie a un contesto sostituito da Start/Stop/nuovo programma. Non eseguire VM
sotto lock o ricorsivamente. Niente nuova coda/task, soglia o scadenza diversa.

Finanziare lo spazio entro8192 B separando in Flash il solo corpo eccezionale
che completa/fallisce la prova iniziale del programma: condizioni, atomiche,
CAS, durata5s, emit e restore invariati e nello stesso ordine. Il controllo
normale del timer di prova resta nella funzione IRAM; helper chiamato solo
quando occorre fallimento o completamento. Questo è layout, non rinvio del
commit o modifica del rollback. Rischio esplicito: percorso raro di conferma
potrebbe peggiorare; i primi5s restano inclusi nella prova60s.

Nuovo flag sperimentale defaultOFF, nessun cambio dei profili esistenti. Se
il budget non basta, non caricare. Dati statici invariati; differenze dirette
di stack≤64 B e stack allocati invariati. Build SDK/config/protezioni; confronto
fisico60s con stesso fixture/radioREADY, media/max/CPU/compute. Se nessun beneficio
netto o regressione, rimuovere e ripristinareR95f91. Solo se utile ripetere e
regredire VM/debug/lifecycle/rollback pertinenti prima dell'adozione.

## R14 — fase ordinaria e tick sullo stesso evento R13

Dopo R13 qualificata, target massimo30µs ancora aperto. Non assumere che i
massimi della nuova immagine abbiano la medesima causa della precedente.
Riprendere solo diagnosticaR12, aggiungendo un ring di8routine kernelCore1
(inizio/fine/decisione/sequence). Collegamento --wrap della medesima routine
xTaskIncrementTickOtherCores, originale eseguita una sola volta e risultato
conservato; nessun editSDK, priorità o affinità diversa. WrapperIRAM conOs
solo per la diagnosi, nessuna funzione di programma spostata/ridotta.

La snapshot del ring è presa DOPO il clock originale dellaVM. Se il cursore
cambia durante la copia o mancano tick precedenti al clock, marcare la timeline
non attribuibile, non scegliere il tick successivo. Usare aritmetica modulare
perCCOUNT; associare l'ultimo tick completato PRIMA delclock stimato. Mantenere
i limiti di calibrazioneR12 (quantizzazione1µs+bracket), non chiamare il tempo
dopo kernel 'tempo di contesto' senza evidenza della decisione e del percorso.

Reportv7:24header+8record80word=664word. Nuovi campi perpicco dopo i12originali:
tickBegin,tickEnd,tickYield,tickSequence. Headeraggiunti:maxKernelSpan,
allTickWithin40,lateTickWithin40,tickCopyChanged. Dati statici temporanei≤4096B,
IRAM totale selezionata≤8192B includendo ilwrapper; stessi31corpiR13 invariati.
Frame aggiuntivoISR≤64B, Runtime≤256B, stackallocati invariati. ConfigSDK e
protezioni identici,60s/fixture/radioREADY, nessuna compilazione durante la misura.

Dopo report, rimuovere tutte le sonde e ripristinareR13esatta4b29/SDK/guard.
Questa è diagnosi, non adozione. Se non localizza il residuo in modo valido,
registrare il limite e affinare, non cambiare casualmente politica di scheduling.

AuditR14 prima del flash: l'aggiunta del wrapper sposta gli indirizzi finali,
quindi il confronto grezzo dei byteELF fallisce per le rilocazioni PC-relative.
Non ignorato: ricompilati gli oggettiR13 originali separatamente e confrontati
tutti i31corpi/literal prima del link, con tipi/simboli/addend di ogni rilocazione.
Sono identici. Nuovo audit esplicita questa distinzione; non si afferma identità
degli indirizzi finali. Wrapper94B, due rami esclusivi entrambi chiamano una volta
l'originale e preservano il ritorno; callsiteCore1 disassemblato al target reale.
IRAM8135/8192B;temporanei3832B;frameRuntime176B/ISR32B entro256/64. Nessuna
routine di programma cambiata per far superare il confronto.

### R14b — correggere l'osservatore prima dell'attribuzione

R14:37374campioni,media7,016054,max72,368oltre10,missed0. Ma36747bracketdi
calibrazione>2µs e tutti gli otto massimi flag4. Quindi non usare queste
ricostruzioni per decidere una causa temporale certa. Il collector è inFlash;
il bracket può includere il proprio fetch,oltre al clock e agliIRQ. L'ipotesi
specifica di cacheline delcollector non è ancora una causa esclusiva provata.

Intervento SOLO sulla sonda: piccolo helperIRAM che racchiude i dueCCOUNT e
hal_time_us, poi scrive i tre risultati dopo il secondoCCOUNT. Chiamata e ritorno
restano fuori dalbracket. Non sposta il clock originale dellaVM. Riutilizza la
stessa struttura report664word,versione8 per distinguere il nuovo metodo.
Dati statici invariati; helper entra nel medesimo tetto8192 con codice/literal/
padding; se non entra non caricare. Nuovi frameRuntime≤256B/ISR≤64B complessivi
aggiuntivi,stackallocati invariati,31corpi normali verificati prima del link.
60sfisici,reportvialog,poiR13SDK/guard. Se bracketnonregge nonattribuire.

## R15 — uscita diretta soltanto se tutta la consegna è vuota

R14b calibrazioneIRAM valida negli otto massimi:49/42/39µs nella coda publish,
tick precedente distante423/570/480µs e nessuna richiesta di cambio. Altro caso
30µs con tick a-2,47µs,1,01µs di routine e richiesta cambio; classe distinta.
Non attribuire tutto al tick, né tutto a publish. La sonda altera layout/carico:
le durate sono inclusive, non costo esclusivo delle sole istruzioni marcate.

Intervento locale sul caso documentato della coda: dopo commit, qualità,
selezione sottoscrizioni e unlock, uscire direttamente SOLO se err==ERR_OK,
action_count==0,observer_count==0,forward==NULL,observeRemote==NULL,to_wake==0,
overflow==0. Tutte le operazioni precedenti sono già completate. Questi sono
esattamente i predicati che rendono vuoti tutti i successivi rami/loop. Restano
ordine,consegna,seriali,epoch,timestamp,qualità,errori e percorsi non vuoti.
Nessun rinvio di callback o notifica, nessuna nuova RAM/coda/task, nessuna capacità
ridotta. Anche gli hook della diagnosticaR2 vengono conservati nel percorso
vuoto, nell'ordine originale. Il cambio di sottoscrizioni dopo unlock non muta
la snapshot della pubblicazione, come già prima. Errori non passano la guardia.

FlagdefaultOFF, solo compilazione del moduloBus per evitare buildSDK inutili;
stesso SDKconfig e stessi flagSDK, IRAM≤8192B e DRAMstatica+0,stackinvariati.
Rischio: guardia aggiunge pochi controlli ai percorsi nonvuoti. Prima60sfisici
normali con fixtureidentica/radioREADY/media/max/CPU/compute. Se utile ripetere,
poiUBSanBus/Scheduler/watch e regressione fisica debug/watch-capture. Se non
migliora o regredisce,rimuovere e ripristinareR13esatta4b29/SDK/guard. Non chiudere
il target<10 da un mero guadagno medio o da un contatoreoltre10 azzerato conmax10.

## R16 — confronto mirato della priorità Runtime, dopo il verdetto R15

Fatto verificato nel codice SDK locale:
`freertos/esp_additions/freertos_tasks_c_additions.h:xTaskIncrementTickOtherCores`
richiede il round-robin se la ready-list globale della priorità corrente ha più
di un task. Quel controllo non filtra l'affinità. Quindi yield1 non identifica
un task diverso realmente eseguito suCore1. InR14b un evento30µs ha tick vicino,
routine1,01µs e31,45µs dopo; non è accertato che tutto queltempo sia un cambio
versoTmrSvc. Spostare solo l'affinità diTmrSvc non risolve necessariamente la
condizione globale. Nessun wrapper che scarti la decisione originale proposto.

Esperimento successivo condizionato all'esitoR15: riutilizzare il flag esistente
`SBB_EXPERIMENT_RUNTIME_PRIORITY_TWO`, senza riscrivere ilkernel. Cambia soltanto
Runtime1→2 sullo stessoCore1, stessi16KiB e corpo/loop/budget. Tutti i task di
progettoCore0 osservati nelcodice usano3/4/5/6; il daemonSDK resta1 conaffinità
originale, preemption/time-slicing e tick invariati. Nessun cambio aSafety,
System,I2C,CAN,radio,servizi,32contesti,ISA o protocolli. Non alzare a priorità
arbitrarie né disabilitare le richieste di cambio delkernel.

Ipotesi da verificare: ridurre richieste alla priorità1 e il relativo percorso
di salvataggio/ripresa, non togliere lavoro di sistema. Rischio esplicito: conVM
sempreREADY il daemon1 avrà meno spazio suCore1 e deve trovare margine sugli
altri intervalli/Core0. Perciò il solo timer migliore non basta per adottare:
servono stessi dati/radioREADY, CPU+calcolo non peggiori, poi prove radio+ADC,
VM/debug e controlloRAM pertinenti. Se interviene una protezione,non allargare
soglie: scartare e ripristinare. Questo è un esperimento di scheduling e una
modifica architetturale solo se adottato; registrare ilcontratto nel registro e
nella guida delvault senza riscrivere requisiti originari.

Prima60sfisici sul medesimo fixture, SDKconfig identico/protezioni preservate,
IRAM≤8192B/DRAMstatica+0/stackinvariati. Solo un flag rispetto al checkpoint
selezionato dopoR15; ripetere solo se migliora, poi regressioni mirate. Ritorno
alla precisa immagine di partenza conSDK/guard, nessuna adozione anticipata.
Autorizzazione temporale/architetturale dell'utente valida, piano registrato
prima di qualsiasi implementazione. Nessuna provaR16 ancora iniziata.

VerdettoR15: scartata. 41595campioni,media7,025267/max38µs,479oltre10,
compute42406,95/s,CPUaggregata88,264%;nessun anticipo/crash. Media,picco e
quota ritardi peggiori diR13, quindi nessuna adozione. Sorgente ripristinato
esattamenteR13,flag/predicato/CMakeBusR15 rimossi e patch archiviata.

SnellimentoR16 prima della prova: nessuna OTA intermedia solo per tornare alla
R13 già misurata. R15 è ferma/vuota/16FREE/radioOFF dopo cleanup verificata;
caricare direttamente il nuovo esperimento costruito dal sorgenteR13 con il
solo flagRuntime2. Non conservare né sommareR15. Backup e ritorno esattoR13
pronti; seR16nonmigliora ripristinareR13SDK/guard prima di concludere. Non è
adozione del negativoR15: è passaggio fra candidati quiescenti con lo stesso
riferimento fisico già qualificato e un solo cambiamento nel prossimo binario.

VerdettoR16: non adottare. Primo minuto41620/media6,991446/max26/344oltre10;
secondo41669/media6,995056/max43/348oltre10. La riduzione dei ritardi non è
confermata e il massimo peggiora rispettoR13. Non sommare questo flag ai progressi.
Ritorno esattoR13 conSDK/guard prima della nuova diagnosi. Nessuna suite ampia
su un esperimento che non supera il criterio temporale.

## R17 — identificare la selezione del task e il costo del selettore

Ripartire da R13 normale, non da R16. Sonda di fase/calibrazioneIRAM invariata,
ma ring tick sostituito da snapshot ultimo kernel e ultimo selettoreCore1.
Kernel originale una chiamata/ritorno invariati. Nuovo --wrap vTaskSwitchContext:
legge task precedente, dueCCOUNT intorno all'originale e task selezionato dopo.
Solo registrazione, nessun veto/yield/priorità/affinità diverso. Verificare che
il vero call4 di _frxt_dispatch indirizzi ilwrapper windowedABI; nessuna modifica
all'ASM/SDK. Gettertask IRAM, nessun heap/FPU/lock nuovo dalwrapper. SoloCore1
scrive la snapshot del selettore; codice nativo dei task di programma invariato.

Snapshot task viene letta DOPO il clock originaleVM. Gen=endCycles, verifica
prima/dopo e flag se cambia o se record è successivo alclock. Non attribuire
un cambio vecchio alla scadenza attuale. Registrare handleRuntime/TmrSvc dopo
Stop tramite API standard, non leggereTBC arbitrari. Così distinguere rielezione
dello stesso task, ritorno da un altro e tempo speso nel solo selettore. Iltempo
dopo ilselettore resta inclusivo di assemblyrestore e altri lavori/IRQ: non
chiamarlo automaticamente costo esclusivo di una funzione.

Reportv9:26header+8record85word=706word; registri metadata ultimi,non8tick,
per restare≤4096B dati. Conservare tutti i massimi senza filtri. IRAMinclude
entrambi iwrapper ecalibrazione≤8192B; se non entra non caricare o indebolire
il conteggio. Runtimeextra≤256B,ISRnuovo≤64B oltreSDKoriginale,stackallocati
invariati. Compare31oggetticodice/literal/rilocazioni R13,SDKconfig/protezioni
invariati.60sfisici,reportvialog poiR13SDK/guard. Questa è diagnosi, nessuna
correzioneKernel proposta finché non è identificato il percorso reale.

## Ripresa autorizzata — R17 eseguita, R18 layout dei getter Meter

Dopo il ricollegamento utente,owner157 identificaUID corretta/boot755/Standby/
16FREE; OTA esattaR13 e nuova confermaSDK/guard2,boot756/crash0. R17 quindi
SDK confermata e60s fisici:38056attese,media7,033346,max85,423oltre10,missed0.
Il reportv9 è completo. Gli otto massimi non hanno selettori task vicini:
l'ultimo è80..704ms prima. Perfino il33 con snapshotkernel non valida ha
snapshotselettore valida e lontana111ms. Non attribuire questi eventi al cambio
task; il vecchio selettore registrato non è il lavoro del picco attuale.
Quattro massimi29..31 attraversano il controlloMeter,85 la coda publish e64
ProgramManager. Marcatori costano: non sostituire max30 normale col85 sotto sonda.

R18 esperimento di disposizione, non nuova politica di scheduling. Mettere in
IRAM le sei funzioni canoniche del predicato meter_runtime_idle, inclusi tutti
i getter chiamati (quiescent,freq/capture,recorder,samples). Non cambiare i corpi,
le letture atomiche, l'ordine degli && o la decisione di eseguire meter_round.
Sono controlli di stato software, non nuove misure fisiche o mutex da togliere.
L'assenza di selettori vicini e i corpi letti motivano questa prova di fetch/layout,
non dimostrano ancora che ogni microsecondo residuo sia cache.

Finanziare lo spazio separando il corpo di aggiornamento status_input_cache
quando cambia interpreter_status_revision in un helperFlash privato. Stesse
letture32contesti,stesso fresh locale,copia,revision/valid/posted nello stesso
ordine e prima dell'invio al worker. Nessuna nuova cache o invalidazione diversa,
nessuno spostamento di checkpoint o comandi. Rischio esplicito: percorso raro di
aggiornamento potrebbe rallentare, incluso avvio;60s senza filtri deve rilevarlo.

Nuovo flag sperimentaleOFF,definizione privata del solo ProgramManager; Meter
cambia solo link. Richiede R2/status_revision/ROUND_ACCOUNTING,SDKconfig e flagSDK
invariati; dati statici+0,stack allocati invariati,frame diretti extra≤64B,
IRAM completa con literal/padding≤8192B. Se non entra,non caricare. Un confronto
normale60s con stesso fd32c056/radioREADY/media/max/CPU/compute. Se migliora,
ripetere e regressioni pertinenti Meter/ProgramManager/VM/debug e radio+capture;
se regredisce,rimuovere eR13esatta conSDK/guard. Nessun servizio ridotto/soglia
allargata e nessuna attribuzione certa prima del confronto. Delega timing valida.

R18 primo preflash:IRAM8171/8192,DRAMstatica+0,ma chiamataPM128+helper192
controPM224 dà+96B diretti, oltre il limite+64B dichiarato. NON caricata.
RevisioneR18b prima della prova: separare anche il solo ramo di pubblicazione
lifecycle (changed/workerassente) in helperFlash privato, stesso input immutabile,
loop32contesti,lock/copie/statusflag e ordine. È un ramo raro,non nuovo lavoro
rinviato. Permette di togliere il buffer running[16] dal frame caldo; i due
helper sono chiamati in sequenza,non annidati. Il limite extra64B resta uguale,
non viene allargato. Se il nuovo audit non passa,non caricare. Conservare il
preflight negativo. Nessun programma,servizio,checkpoint o frequenza cambia.


## R18b esito e piano R19 — separare IRQ, READY e orologio originale

R18b fisico60s:42040campioni,extra medio7,052783µs,massimo41µs,
528oltre10µs,CPU aggregata89,0566%,compute42949,64/s. Rifiutato:
media,massimo eCPU peggiorano rispettoR13. Nessun beneficio attestato;
ripristino esattoR13 SHA4b29fd9b49f07445c54bbfd2c90a7ba2e208fd7d73842bc86b1991bf4eaffd3f.
Sorgenti e tentativo R18 iniziale respinto per budgetstack rimangono archiviati.

R17 ha misurato selezioni effettive di task:nessuna selezione vicina agli8
massimi. Il task precedente nella fotografia era stato selezionato80–704ms
prima; non è una causa del picco. I marcatori dei servizi alterano il carico:
85µs diagnostici non sostituiscono i30µs massimi normaliR13.

R19 è una sonda temporanea,non una correzione:misura CCOUNT all'ingresso del
callback GPTimer,alla transizione temporizzata PT_READY e prima/dopo la chiamata
hal_time_us originale di svc_time_now. Il valore restituito alla VM resta quello
originale. Nessuna chiamata extra all'orologio,nessun marcatore nei servizi,
nessun wrapper del kernel. Collettore dopo il campione VM,report congelato dopo
Stop. Associare per scadenza e valore esatti; segnalare campioni mancanti o
snapshot incoerenti,mai rimuovere picchi dai risultati. CCOUNT240MHz;la relazione
con iµs ha incertezza della durata del bracket più quantizzazione dell'orologio.
Non attribuire una causa sotto tale incertezza.

Moduli:HAL privato,Interpreter,Scheduler e invio diagnostico esistente. Nessun
nuovo protocollo pubblico,task,coda,lock,allocazione permanente,frequenza o soglia.
FlagOFF di default. Dati temporanei<=4096B;IRAM selezionata completa inclusi
callback,literal e padding<=8192B;stack aggiuntivo Runtime<=256B,ISR<=64B,
allocazioni stack invariate. Controllare budget prima di caricare;se eccede,
ridurre la sonda senza reinterpretare il tetto. SDK e protezioni invariati.
Una prova fisica60s,stesso fixture senza filtrare avvio,poi diagnosi dei tratti.
Una eventuale correzione successiva richiede proprio piano e confronto senza
sonda;non adottare la sonda come ottimizzazione. Ripristino BIN R13 disponibile,
patch/sorgenti/hash/esiti archiviati. Delega timing esplicita già valida.

R19 preflash:primo layout8201B supera8192B,non caricato. Riduzione sonda:
registrare il bracket di ogni time_now,senza condizionale sul contesto;il fixture
ha time_now soltanto inPT0 e il collettore verifica comunque valore originale
esatto. Nessuna modifica al risultato o alle istruzioniVM. Ricompilare e
ricontare tutti i byte prima del caricamento.

R19b preflash8195B,ancora oltre tetto,non caricato. Anche READY viene
registrato per tutte le resume:fixture esattamente duePT,soltantoPT0 attende
un timer,PT1 compute/publish senza attese. Sonda valida solo per questo fixture;
nessuna attribuzione generalizzata a programmi diversi. Conservare codice
normale senza sonde come riferimento;nessun budget allargato.


## R19c risultato e piano R20 — checkpoint rispetto a conferma della scadenza

R19c fisico60s:39826campioni,media7,047130µs,max27,408oltre10,
nessun anticipo o riavvio. Tutti39826campioni associati aIRQ,READY e orologio
esatti,nessuno perso.43bracket dell'orologio oltre2µs segnalati,non filtrati.
Picco27:IRQ−63,54µs,READY+22,22µs,ingresso clock+26,48µs,
bracket1,04µs e incertezza±1,52µs. IRQ→READY85,75µs include64µs
intenzionali di anticipo;non chiamarli tutti ritardo aggiuntivo. READY→clock4,27µs.
Il callback arriva in anticipo sui massimi validi;la causa è primaREADY,
non ancora attribuita a una specifica funzione. Nessun beneficio normale
attestato da questa sonda.

R20 aggiunge due timestampCCOUNT inline:inizio del percorso attivo del
checkpoint dopo il fast-return e subito dopo deadlineAcknowledge. Nessuna
chiamata,lock,clock extra inµs,nessun cambio d'ordine o controlli rimossi.
Le fotografie successive al valoreVM sono marcate invalide;associazione
per scadenza e ordine temporale. Separare IRQ→checkpoint,checkpoint→ACK,
ACK→READY. Conservare orologio originale e tutti i risultatiVM.
Stessi limiti:RUNTIMEextra256B,ISR64B,dati4096B,IRAM8192B completa,
SDK/protezioni/frequenze invariati,stesso fixture e60s. Se supera il tetto,
non caricare. Ripristino esattoR13 già disponibile e verificato boot760.
Sonda temporanea autorizzata nella delega timing,nessun contratto pubblico.


## R20 risultato; piano R21 localizzazione istruzione locale

39605campioni60s,media7,121475µs,max38,527oltre10,nessun missed/early.
Tutte associazioniIRQ/READY/clock esatte. Picco38:IRQ−66,00µs,
checkpoint+29,63µs,ACK+31,64µs,READY+33,26µs;checkpoint→ACK2,01µs,
ACK→READY1,62µs. Il ritardo precede il checkpoint,non è la sua attesa.
Bytecode peerPC dei massimi nel ciclo597..628 di operazioni locali;publish
è638..641,non il percorso dei massimi osservati. Non attribuire a publish
questi nuovi dati. Il solo PC finale non dimostra quale funzione fosse attiva
al momentoIRQ;serve fotografia diretta.

R21 sonda temporanea conserva R20 e avvolge run_local originale invariato
in un wrapper privatoFlash:pubblica codice eCCOUNT ingresso,chiama una sola
volta il corpo originale,memorizzaCCOUNT uscita e ritorna lo stesso errore.
CallbackIRQ copia codice locale e ingresso in corso;collettore verifica che
l'uscita appartenga allo stesso ingresso prima di attribuire una durata.
NessunaVM inISR,nessun task/lock/allocazione/clockµs aggiuntivo. WrapperFlash
introduce costo di osservazione esplicito,non una prestazione normale.
Budget invariati:IRAM8192B completa,dati4096B,Runtime256B,ISR64B;
stesso fixture,60s,SDK/config/protezioni/frequenze invariati.
Se budget superato non caricare. Prima di correggere deve risultare
l'istruzione al momentoIRQ e corrispondenza ingresso/uscita,altrimenti causa
ancora aperta. Rollback BINR13 verificato;nessun cambioarchitetturale permanente.


## R21 negativo per attribuzione locale; piano R22 fase al momentoIRQ

37594campioni60s,media7,082753µs,max33,361oltre10. Associazioni complete,
nessun missed/early. I massimi maggiori hanno irqLocalCode0:IRQ fuori dal
corpo locale. Le fotografie dell'ultima istruzione completata sono successive
al valoreVM e NON corrispondono all'ingressoIRQ;non attribuire ad esse durata
causale. Nessuna riscrittura run_local giustificata da questa traccia.

R22 rimuove il wrapper locale e i due timestamp checkpoint/ACK. Conserva
R19 IRQ/READY/bracketclock,aggiunge solo fase esterna corrente di Entry e sua
fotografia nelcallback. I marcatori già presenti inEntry diventano semplici
storeinline,senza chiamateFlash né ring;in altri moduli rimangonoNOOP.
L'indicatore dichiara il servizio esterno,non il PC esatto né il costo CPU
esclusivo. Fonte timestamp restaCCOUNT,nessuna chiamataextraµs. Temp<=4096B,
IRAM<=8192B inclusi literal/pad,Runtime<=256B/ISR<=64B,stacksallocati invariati.
SDK/contratti/soglie/capacità invariati,60s stesso fixture;non confrontare
prestazioni della sonda con un candidato normale. RipristinoR13 disponibile.


## R22 risultato; piano R23 fase precisa senza ringFlash

39415campioni60s,media7,034479µs,max36,346oltre10,nessun missed/early.
32massimi:faseIRQ4VM7casi,13checkpoint18casi,7Meter7casi.
Max36 è diverso:READY+2,50µs ma READY→clock33,05µs. Non chiamare
«sempre primaREADY» una conclusione universale:nei precedenti massimi lo era,
qui esiste un'altra coda. Fase13 esterna non identifica univocamente quale
tratto interno fosse attivo;non chiamarla automaticamente settle.

R23 conserva R22,abilita storeinline dei marcatori già esistenti solo nel
fileScheduler(401..408 del giro ordinario),e aggiunge3store nel checkpoint:
132primaACK,133dopoACK/primaWake,134dopoWake. Nessunring,nessunclock
aggiuntivo,nessunchiamante o controllo modificato.132 indica intervalloACK,
133wake_waits;134 include resto checkpoint e può persistere fino al prossimo
marcatore:non significa costoCPUesclusivo.405 è r2_run ordinario,406contabilità,
407comandi,408refresh. Mantiene stessi budget e60s,nessuna adozione della
sonda comeottimizzazione. Non caricare oltre8192B;rollbackR13 pronto.

R23 iniziale non caricato:warning di ridefinizione macro,rilevato primaOTA. R23b include HAL prima della macro locale;richiesta build senza warning e verifica marcatori nel codice oggetto prima di caricare.


## R23b esito e piano R24 — preavviso96,scadenza originale invariata

39148campioni60s,media7,065802µs,max24,362oltre10,nessun missed/early.
Top32:fase13prima percorsoACK19,Meter7=11,VM405=1,prefisso404=1.
Nessun topIRQin132ACK/133wake. Insieme aR20(checkpoint iniziato tardi)
e codice fast-return,è coerente con la finestra fra testpending0 e successivo servizio.
Il codice permette al callback di arrivare dopo il test che decide il ritorno immediato. Il PC esatto del test non è stato fotografato:non attribuire questa sequenza a ogni singolo picco come causa esclusiva.
Non attribuire tutti i residui allo stesso punto:il casoR22dopoREADY restaaperto.

R24 confronto normale senza sonde sul codiceR13:solo override del preavviso
hardware64→96µs. Scelta96 deriva daIRQ→checkpoint osservato fino95,63µs,
non da una soglia di accettazione diversa. Il timer utente continua a essere
ammesso solo alla propria scadenza assoluta originale;nessun anticipoVM,
nessuna funzione rimossa,nessun servizio saltato o rallentato deliberatamente.
La modifica riduce la probabilità di sovrapporre un servizio non interrompibile
alla scadenza;non elimina concettualmente la finestra e non promette hardRT.

Rischio esplicito:può aumentare di32µs il settle attivo per attesa,quindi
peggiorare costoCPU/lavoro utile;questa è una misura da confrontare,non un
beneficio presunto. Nessuna adozione se peggiora media/CPU/funzioni,nessuna
soglia allargata. RiferimentoR13:media6,995925,max30,CPUaggregata88,57%,
compute~42466/s nelle due finestre. Se candidato utile,ripetizione60s e prove
pertinenti primaadozione;altrimenti ritorno esattoR13 conguard.

FileCMake eHALdeadline soli,flagOFF default,richiedeprofilo64 eearlyhandoff,
incompatibileoverride192. NessunSDK/clock/IRQpriority/bootloader/coda/task/heap
modificato. RAMstatica attesa0,stackallocazioni invariati,IRAM8192B completa.
Stessa fixturefd32c056 e due radioREADY,nessun filtroavvio. Delega timingvalida.


## R24 non adottata; piano R25 contatore hardware ICache-miss stall

R24 senza sonde:40995campioni60s,media6,986998µs,max39,310oltre10,
CPUaggregata88,4717%,zeroearly/crash. Anticipo96 non elimina la coda e il
massimo non migliora;non adottato. MantenereR13 come riferimento.

R25 torna alla baseR22(lead64),aggiunge solo lettura del contatore hardware
Core1 PM0 al callbackIRQ e subito dopo il timestamp originaleVM. Configura
XTPERF_CNT_I_STALL con solo XTPERF_MASK_I_STALL_CACHE_MISS,non ALL:
misura cicli di stallo ICache,non li chiama tempo CPU utile né include
indistintamente moltiplicazioni o altre attese. TRACELEVEL0/KRNLCNT0:
conta esecuzione task,non tempoISR. CCOUNT resta riferimento wall240MHz.
Salva e ripristina PMCTRL0,PM0 ePGM nella Load/Unload RuntimeCore1;report
registra configurazione riletta ecore effettivo. Non cambia codiceSDK,
cache invalidation,IRQ/clock/priorità/task/stack/protezioni o scadenze.
Due lettureERIinline,nessuna chiamataFlash aggiuntiva nel percorsocritico;
se IRAM completa supera8192B non caricare. Dati<=4096B,Runtimeextra<=256B,
ISRextra<=64B,stacksallocati invariati. Stesso fixture60s,nessunfiltro.
La quota cache va correlata al medesimo campioneIRQ/clock e confrontata con
CCOUNT;non attribuire per differenza tutti i cicli rimanenti agli interrupt.
SeICache non spiega il tratto,misurare separatamente dati,senza assumere causa.
Nessun nuovo protocollo pubblico;sonda temporanea giàdelegata,rollbackR13 pronto.


## R25 limite del contatore; piano R26 calibrazione positiva

39431campioni60s,media7,069742µs,max1512,344oltre10,un evento>1000,
nessunearly/crash. Max a5003741µs dall'inizio:IRQ−60,36,READY+1507,31,
READY→clock4,18µs. Non filtrare né chiamare automaticamente causaFlash
senza correlazione col log. Tutti i deltaICacheMissPM0 sono0.
ControlloSDK core-isa.h ESP32-S3:XCHAL_ICACHE_SIZE=0,DCACHE_SIZE=0:
cache delSoC esterna al core. Quindi maskICacheMiss non è validata suquesto
hardware e gli zero NON escludono atteseFlash/cache. R25 non attribuiscecause.
La scelta iniziale avrebbe richiesto calibrazione positiva prima del minuto.

R26 mantiene stessa sonda e usa I_STALL_ALL(event4,mask0x1ff),dichiarandolo
stallo globale legato aistruzioni,NONsolo cache. ConfiguraPM1CYCLEScome
controllo positivo nel solo preflightLoad. Salva/ripristina anchePMCTRL1/PM1.
PrimaStart misura due esecuzioni dello stesso bloccoFlash256NOP:
CCOUNT,PM0 ePM1 prima/dopo,senza invalidare cache o mascherare interrupt.
Reportheader17..22 contiene wall/stall/normalcycles per prima e ripetuta,
15PMCTRL0,16core,25PGMiniziale. SePM1nonincrementa o la calibrazione
nonconferma contatori attivi,non attribuire ai picchi nessuna causa.
SePM0incrementa,misurare i delta per singolo evento con gli stessi limiti
IRAM8192B/dati4096B/Runtime256B/ISR64B e60s. Anche stalli di moltiplicazione
sono inclusi:non chiamare automaticamente ogni cicloICacheMiss. Nessuna
cacheinvalidate,nuovi task,IRQ oSDKmodificato;preflight separato daStart,
nessun filtro dei campioni nel minuto. RollbackR13 disponibile.

R26b primaOTA:calibrazione resa leggibile dopoLoad/Delete senzaStart e senza
campioniVM;eseguirla evalidare prima del minuto. TRACELEVEL6 come test di
sanità SDKperfmon(anziché0),KRNLCNT0:include ancheISR≤6,quindi non separa
esecuzione task daISR. È contatore stalli istruzione aggregatoCore1,non solo
cache nétempoesclusivoVM. Tutti i registri salvati/ripristinati;la campagna60s
ha una nuovaLoad dopo la calibrazione e include tutti i propri campioni.

CalibrazioneR26b cmd33 nonvalida:Load prepara il pacchetto ma InterpreterLoad
avviene solo aStart;reportversion0 rilevato e rifiutato,nessun dato attribuito.
Correzione solo fixture:Start/Stop breve100ms,Delete,reportversion16,
poi nuovaLoad/Start per il60s indipendente. Ignorare reportepoca0 precedente
nel lettore,non campioni temporali. Questa fase è calibrazione,non screening.

R26b cmd36 lettore respinto per parole conflittuali:il flussoLog può
ritrasmettere interi reportprecedenti,anche calibrazione/version0. Correzione
solo lettore:LogRecord.time_ms(Diagnostics.c:99),convertire inµs eaccettare
report congelato emesso dopo il markerfinecampagna MCU,prima del confronto
paroleduplicate. Non filtrare alcuna misuraVM. Cmd37 nuova lettura degli
stessi60s giàcompleti,non ripetizione del test. I vecchi confronti logµs
senza conversione non provano assenza eventi vicino a un picco.


## R26b contatori positivi; piano R27 soli stalli fetchRAM/ROM/PIF

Calibrazione positiva:primaFlashwall11664/stall11651/normal11872cicli,
ripetutawall271/stall190/normal414. Letture esterne albracketCCOUNT
includono qualche istruzione aggiuntiva;non sottrarre come tempi esclusivi.
Campagna39275/media7,060344/max34,454oltre10,zeroearly/crash/missed.
Nelmax34 IRQ−63,82,READY+29,21,READY→clock4,28;I_STALL_ALL20116cicli
=83,82µs suIRQ→clock~98µs. Include64µs di preavviso intenzionale e
altre categorie globalstall:NON83,82µs di erroreextra eNONcachemissesclusivi.

R27 restringePM0 a I_STALL_BUSY|IN_PIF|UNCACHED_FETCH|FAST_L32R(mask0x66),
escludendoICacheinternanonpresente,ExternalRunStall,mul/div eTIE.
Conta attese sul percorso istruzioni RAM/ROM/PIF,non esclusivamenteFlash.
Stessa calibrazione positiva prima del60s,reportv17/506word,PMCTRL0
0x00660460,Core1,stessiIRQ/READY/clock/phase e budget8178/8192B da ricontare.
Solo sorgenteobserverHAL cambierà,SDK/config eprotezione invariate;
nessuna cacheinvalidate ointerruzione soppressa. Se calibrazione0,fermare
l'attribuzione alcontatore;non reinterpretare gli zero. NuovaLoad per60s
indipendente,con tuttii campioni. Seilfetch nonspiega iltempo,analizzare
altre categorie separatamente senza sommaredelta sovrapposti. RollbackR13 pronto.


## R27 fetch validato; piano R28 raccordoEntry invariato inIRAM

39174campioni60s,media7,056568µs,max34,434oltre10,zeroearly/crash/missed.
Calibrazione fetch0x66 positiva. Nelmax34:IRQ−63,41,READY+29,31,
fetchstall79,37µs suIRQ→clock~98µs;anche attribuendo tuttii63,41µs
prescadenza agli stalli,intorno16µs restano oltre quella finestra,prima
dell'incertezza~1,5µs e costo delleletture. Èattesa sul percorsoistruzioni
RAM/ROM/PIF,NONuna misura esclusiva di missFlash oCPUesclusiva funzione.
La faseIRQ13 resta frequente e il raccordoEntry deadline_checkpoint è54B
ancoraFlash. Tuttoil corpo di questo raccordo è immutato nelriferimento.

R28 è placement-only:aggiungere frammentolinker per contexts:deadline_checkpoint
(libentry.a) e flagOFFdefault CHECKPOINT_PREFIX_IRAM. Spostare l'intero
corpo,literal e padding entro il tetto8192B esistente,senza modificareC,
API,ordine,controlli,ritentativi,soglie,scadenze,servizi,IRQ o clock.
Nessun marcatore,contatore odiagnostica nella candidata normale. Attesi
~64BIRAM aggiuntivi,zeroDRAMstatica,stackidentico;IRAMusa comunqueRAM
interna e la sua delta va indicata,non chiamarla memoria gratis.

Motivazione:A/B mirato alla zona osservata,senza attribuire comeprovata la
causa esclusiva. SDK/config/flagcompilazione invariati:solo collocazione,
nessun rebuildSDKnecessario per unanuova macro. Un60s stesso fixture,
confrontaremedia/max/frequenze,CPUaggregata e compute. Tenere solo beneficio
ripetuto conregressioni pertinenti;sepeggiora ritornoesattoR13 conguard.
Seutile proseguire su residuo Meter/VMsenza chiudere target finché nonprovato.
Delega timing valida;nessunmain/tag/release o modifica bootloader.

R28 preflashpassato:grupposelezionato8103/8192B(+76),DRAMstatica0,
IRAMtotaleimmagine+256B perallineamenti. Nonconfonderecostoheap con+76:
considerare256B di riserva interna aggiuntiva. Frame32B identico,macrodelta0,
SDKconfigdelta0. Vecchia captionR16 nelmanifestbuilder èerroredididascalia,
nonprioritàmodificata:provenance-correction.json registraesattamente ilperimetro,
senza riscrivere ilreceipt originale. OTA SDKconfermata e60s avviato.

R28 screening40732/media7,021335/max43,454oltre10,CPU89,4444%,
compute40907,03/s. Non adottato:nessun beneficio attestato. Patch/LFconservati,
CMakeoperativo ripristinato. NuovoR13esatto+guard e60s controllo per distinguere
variazioni radio/ambiente dalcandidato,stesso fixture,senza filtriavvio.
Non attribuire senza controllo tutta la differenzaCPUalplacement.


## Piano R29 — lookup diretto verificato dei servizi,senza nuovaRAM

Il percorso READY→time_now richiede normalmente4,2–4,4µs e ha almeno un
picco33µs osservato. Una parte certa del lavoro è findService:ricerca binaria
nella tabella canonica per ogniSYSCALL,anchegli ID temporali0..3 che
occupano le prime4posizioni. Non èdimostrato che spieghi tuttii picchi:
questa è riduzione mirata del lavoro/accessi ripetuti suun percorso misurato.

R29 aggiunge prima dellaricerca binaria:se id<service_count e la voce
service_table[id].id coincide conid,restituire quella stessa voce;altrimenti
eseguire laricerca originale immutata. Nessuna tabella/cache duplicata oRAM
nuova,nessun metadato codificato a mano. Ancheeventuali future tabelle sparse
usano ilfallback;restano i controlli di stack,argomenti,risultati,retry/errori,
permessi e dispatch esistenti. ISA/definition/generati invariati,IDs unici
ordinati come richiesto già dalgeneratore e dalla ricercabinaria.

FlagOFFdefault SERVICE_DIRECT_INDEX,DEFINES privato al moduloInterpreter:
nessun flag o codiceSDK modificato. CMakeesistente sbb_module supportaDEFINES.
RiferimentoR13esatto da ripristinare e misurare nuovamente dopoR28;poi un60s
candidato senza sonde,stesso fixture. PrimaOTA budgetIRAM8192B completo,
RAMstatica0 attesa,frame/stackallocazioni invariati oentro64B extra dimostrati.
Seutile ripetere60s,regressioni VMservizi/unknownID/retry/stack/debug e8PT
pertinenti primaadozione. Sepeggiora ritornoR13,archiviandoesito epatch.
Non chiamare la ricercametadata causaesclusiva né ilminutoqualificauniversale.
Delega timing valida;nessuna soglia/frequenza/capacità o funzionalità ridotta.

R29 primaOTA:ilcompilatore ha estratto findService inFlash(~110B),mentre
R13 l'aveva inline nelpercorsoIRAM. Nuova dipendenzaFlash nelpercorso caldo
non desiderata:prima build conservata ma noncaricata. R29b imponealways_inline
solo conflagON,stessalogicadirettaecontrolli;OFF resta static originale.
RicontareIRAM/frame e verificareassenza chiamata findServiceFlash primaOTA.
IlcontrolloR13fisico in corso deve finire prima delbuildR29b.

R29b primoscreen41458/media6,589295/max47,360oltre10,CPU88,8679%,
compute42257,23/s. R13controllo41580/media6,998605/max34,330oltre10,
CPU88,6296%,compute42475,45/s. Media migliora~0,409µs,ma massimo
nonmigliora eCPU/compute differisconoleggermente. NONpromossa. Ripetizione60s
necessaria per qualificare beneficio medio e distinguere piccolevariazioni;
conservareanche il47(occorsoneiprimi6,283ms),nessunfiltroavvio.
R29bIRAM8087/8192,DRAMstatica0,IRAMtotaleimmagine0delta,
frameService32B/retry48B identici,definenuovosoloInterpreter,SDKimmutato,
nessuncallee findServiceFlash. FormatoC verificato senza modifichepostbuild.


## R29b non selezionata; piano R30 separazione debug freddo

Secondo60s41580/media6,583959/max41,307oltre10,CPU88,9074%,compute42378,37/s.
Media migliore confermata,maCPU media delle2finestre~88,89% contro88,63%
controllo e massimo47 complessivo contro34R13. Nonadottata nelriferimento;
patchconservata pernonperdere risultato medio ma prioritàresta codeepicchi
senza regressioniCPU. SorgentiR13 ripristinati,nessunhiddenflagR29.

R30:ilcompilatore incorpora run_debug_fragment nelcorpoIRAM
interpreter_run_fragment anche quando debuginattivo. Separare SOLO quelcorpo
tramite dichiarazione statica noinline sottoflagDEBUG_FRAGMENT_COLD_SPLIT,
privata almoduloInterpreter eOFFdefault. Ilcorpo canonicaleturn_loop.inc,
le istruzioni,watchpoint,breakpoint,errori,ledgerD10,ordine econtesti non
cambiano. Se debugattivo viene chiamatolostessocorpo inFlash,nonrimosso.
Non toccare istanze fast/legacy né allocazioni stack,coda,APIo protocolli.

Motivazione:recuperare IRAM usata dalramo inattivo,conservando ilpercorso
fast,per avere margine sulcodicecaldo edeliminare attesefetch successive.
È A/B layout,nonpresumere beneficio dal sololinguaggio o dimensione.
Budget:staticDRAM0 attesa,IRAMselezionata<=8192B,codice/literal/pad,
stack debugdiretto parent+child nonoltrevecchio+64B,stackallocati invariati.
Rischioesplicito:debugattivo ora attraversa unconfinefunzione eFlash;
richiede regressioni debug/step/watch e Stopprimaadozione,non chiamarlo
cache-off-safe. SDK/clock/IRQ/frequenze/soglie/capacità invariati.

Un60s normale senza sonde sullo stessofixture. Tenere solo risultato
compatibile conmedia/CPU/lavoroutile epiùRAM o minori picchi,poi conferma
eregessionipertinenti. Non pubblicare release/main/tag. Se negativo,
ripristinosorgentiR13 e BINR13 primafermarsi;tra prove si può passaredirettamente
alnuovocandidato basatoR13 dopocleanupverificato perevitareflashintermedio.
L'ultimaselezionata restaR13,nonconfonderla con immagine sperimentaleattiva.
Delega timing/architettura giàvalida,nessunanuovaapprovazionenecessaria.

R30 iniziale noncaricata:IRAMtotale−768B,DRAMstatica0. Ilbuilder ereditato
rifiutava riduzioni oltre512B (vecchio limite generico di audit,non sogliaSDK
né requisito temporale). R30b usa l'intervallo specifico previsto−1024..0B,
quindi nonammette alcuncostoIRAMpositivo e conserva limite8192B completo.
Controllare comunque tuttiisimboli/driver/stack. Prototipo formattato prima
nuovobuild;nessunBIN incompleto caricato e nessuna sogliaSafety modificata.


R30b noncaricata:frame pubblico96B+debugchild112B contro112BinlineR13,
extra96B eccedelimite previsto64B. Nonallargare quelbudget. RevisioneR30c:
separare anche ilcorpo fastcanonico inunafunzione noinline esplicitamente
collocataIRAM e contata perintero;wrapperpubblico conserva solo validazione
ediscernimento debug. Nessun corpoVMriscritto. Misurare primaOTA frame
wrapper+child perentrambi rami<=vecchio+64B,totaleIRAM<=8192B,codice
fastassolutamenteinRAM. Rischioextra confinefunzione nelpercorsofast:60s
puòrespingerloperCPU/media,nessunbeneficio presunto. Stacksallocati invariati.
Questo èpiano primadelcodice R30c,non una modifica disoglie o capacità.


## R30c non selezionata; piano R31 guardia coda Capture già vuota

R30c41462/media7,085428/max28,401oltre10,CPU88,9815%,compute42242,19/s.
Recupera768B,maCPU/media peggiorano leggermente:nonselezionata,patchconservata.
R31 tornaR13,senza separazione debug olookupdiretto.

Causa inutile accertata nelcodice:meter_capture_round chiama
hal_queue_receive(commands,...,0) adognigiro quandojob.state==IDLE,anche
conclaimed0. La tracciaR23/R27 misura ritardi nella faseMeter7 ecodefetch;
non affermareche questa singolacoda spieghi ogni picco,ma ilpoll ècertamente
inutile quando i seguenti invarianti valgono.

Tuttii produttori passano submit:CASclaimed0→1 PRIMA dihal_queue_send;
fallimento invio resetta claimed0 senzaelementoaccodato;finish resetta
claimed0 solo dopo release/IDLE quando lacoda ègiàconsumata. La coda èprivata,
unico sendline115,nessun altro produttore. meter_capture_runtime_idle già
usa job.IDLE,!reserved,!claimed. R31 nelramoIDLE ritorna se!reserved e
atomic_load(claimed)==0;altrimenti percorso originale INTEGRALE.

Nessun nuovo stato/cache/lock/task,zeroRAM statica,nessun cambiamento a
campionamento attivo,DMA,trigger,buffer512KiB,quote pre/post,frequenze,blocchi
512B,cancellazioni/reply. Seilproduttore arriva dopo iltestclaimed0,
ilwake originale dopoenqueue assicura il giroseguente:nessunarichiesta o
trigger eliminato;ilcontratto èasincrono,non promette consumo nellostessogiro.
claimed1 primaenqueue conserva ilpoll originale,eventualewake dopoSend.
Risorsejob.reserved1 conservano percorsooriginale anche in statoanomaloinIDLE.

Riferimenti riletti:MEAS-03 backlog_e7_misura_generatore,misura_2_cattura,
flow/registrazione/cancellazione/header e test/capture_flow;invarianti
Runtimeproprietario eMain/ISR/Core0submit restanoidentici. FlagOFFdefault
CAPTURE_IDLE_GUARD,DEFINES privatoMeter,SDKimmutato. StaticDRAM0,IRAM
selezionata<=8192,stackallocazioni invariati eframeCaptureda confrontare.
Un60s stessofixture,prima misura;seutile seconda e regressioni capture
trigger/busy/cancel/riconnessione/watch più acquisizione fisicaUSB primaadozione.
Altrimenti ritornoR13,nessunsogliaallargata e nessunacapacitàridotta.
Delega timing valida;nessunrilascio/main/tag oobiettivo aggiuntivo.


## R31 screening e piano R32 prefisso Capture breve inIRAM

R31:41689/media7,001031/max27,360oltre10,CPU88,6481%,compute42387,17/s,
zeroearly/crash. Media/CPU vicine alcontrollo,nonancora beneficio netto
qualificato. Nonpromossa daunsolominuto. Ilframe CaptureRound resta1120B
anchequando ilnuovoguard torna senza lavoro;ilcontrollo èancorainFlash.

R32 conserva quelguard e separa ilcorpoattivo canonico in helperprivato
noinline runCaptureJob. Prefissopubblico meter_capture_round:seIDLE,!reserved,
!claimed ritorna;altrimenti chiama ilmedesimocorpooriginale,senza ildoppio
nuovoguard interno. Identici ricezionecomandi,convalide,trigger,DMA,conversione,
reply,finish/cancel efrequenze. Nessunarichiesta o slot o bufferaggiunto.
Stessaprova diownershipclaimed dellapianoR31;nessunanewcache/nodataordering.

Collocare l'intero prefissopubblico (codice/literal/pad) inIRAM viaLF;
corpoattivo rimaneFlash comesempre. Contare ilnuovosimbolo nelcap8192B.
FlagCAPTURE_IDLE_PREFIX_IRAM OFFdefault richiedeCAPTURE_IDLE_GUARD/R2;
define privatoMeter,SDKimmutato. StaticDRAM0attesa,frameprefisso atteso32B,
catenaattiva wrapper+body<=1120+64B,stackallocazioni invariati.
RAMimmaginetotale eheapda distinguere dalgrupposelezionato,nonchiamaregratis
l'allineamento. È codice task,non dichiara sicurezza concache disabilitata.

Un60s normale stessofixture,confrontoR13 eR31;prima solo beneficiofisico.
Seutile ripetere epoi testcapture trigger/busy/cancel/riconnessione/watch e
acquisizione reale alla frequenzaoriginale primaadozione. Sepeggiora,
archiviare e tornareR13;nessunmain/tag. Questopiano èregistrato primadelcodice
ed ècoperto dalla delega temporale;nonimplementa ilnuovo delayMicroseconds.


## Esito R32: beneficio CPU ripetibile, picchi non risolti

Due prove fisiche da 60 secondi, radio Wi-Fi/BLE READY e fixture invariata:

| Prova | Attese | Extra medio | Massimo | Oltre 10 µs | CPU aggregata | Calcolo/giri s |
|---|---:|---:|---:|---:|---:|---:|
| R32 prima | 42.788 | 6,9894 µs | 26 µs | 361 | 88,1698% | 43.908,05 |
| R32 seconda | 42.820 | 6,9848 µs | 39 µs | 313 | 88,1321% | 44.070,01 |
| Controllo R13 dopo R28 | 41.580 | 6,9986 µs | 34 µs | 330 | 88,6296% | 42.475,45 |

Nessun anticipo o riavvio, pulizia completata in entrambe le prove. Il risparmio
CPU è ripetibile ma non dimostra l'eliminazione dei picchi: il secondo massimo
supera quello del controllo. R32 non selezionata; R31 e R30c restano anch'esse
non selezionate. Non attribuire il picco di 39 µs alla coda Capture: questa prova
non registra il punto esatto dell'interruzione.

R32: 8.087 B selezionati su 8.192, inclusi codice, letterali e riempimenti;
nessuna differenza di DRAM statica o IRAM complessiva rispetto a R13 per questa
immagine. Il corpo attivo mantiene frame di 1.120 B e il wrapper aggiunge 32 B
alla catena attiva; stack allocati invariati. Evidenze conservate in
`tools/evidence/2026-12-27-capture-prefix-unselected-r32/`.

Ripristinare l'immagine R13 esatta e verificarne l'avvio prima di ogni nuova
diagnosi. Il target resta media e massimo osservato strettamente sotto 10 µs;
non è raggiunto. `FW-TIM-US-01` è solo un ticket futuro e non cambia questo
contratto. Prossimo intervento: una sonda mirata al percorso tra ultimo
checkpoint e READY, con indirizzo interrotto o durata del tratto realmente
correlata alla scadenza; non dedurre la causa dal nome dell'ultimo servizio.
