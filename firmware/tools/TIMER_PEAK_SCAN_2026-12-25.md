# Timer1ms — attribuzione del picco e visita delle iscrizioni attive

Richiesta: prima eliminare la causa del picco299us, preservando tutte le funzioni;
prove60s normali,poi lavorare sulla media<10us. Il singolo299us storico non ha
una traccia interna: non viene attribuito retroattivamente con certezza.

## Diagnosi fisica progressiva

Stessa schedaUSB/rete,fixture1ms+peer aritmetico, due radioREADY,CPU240MHz.
Sonde LIGHT defaultOFF,SDK/protezioni invariati. Ogni misura60s MCU,Stop/Delete
e radioOFF prima delle sole lettureJTAGnominate/hashELF;halt<50ms. NormaleOTA
e confermaSDK dopoJTAG prima dei confronti normali. Nessun eFuse/chiave/erase.

| Sonda | Attese | Oltre100us | Extra massimo | Attribuzione |
|---|---:|---:|---:|---|
| Fasi e8peggiori |31226|975|259us|Tre maggiori inScheduler|
| DettaglioScheduler/SYSCALL |30713|734|300us|Cinque degli8peggiori inpublish0x0400|
| Dettagliopublish/milestone |30632|480|402us|244us trascorsi nella scansione256iscrizioni|

Conteggi sonde/bytecode esattamente corrispondenti; nessun anticipo,overflow,
saturazione o campione noncoerente in tutte le catture. Questi massimi sono
STRUMENTATI,non la prestazione del normale; i marker cambiano carico e layout.
Il402us non sostituisce il299us del normale.

Per il massimo della terza sonda:IRQ35us prima della scadenza,READY427us dopo
IRQ,resume6us dopoREADY,valore4us doporesume:427-35+6+4=402us extra.
Milestone rispettoIRQ: inizio scansioneiscrizioni+14us,fine+258us (244us),
unlock+267us,iniziorisvegli+288us,ritornopublish+316us,fineframmento+400us.
Quindi il tratto lungo riprodotto è localizzato nella scansione dei256posti
PSRAM; dopoSVC resta anche attesa del confineframmento(84us nella terza traccia,
non costo puro di16istruzioni). Sono intervalli di parete e possono includere
interrupt/preemption/cachemiss: non sono conteggiCPU esclusivi del loop.

## Correzione in prova

Bitmap32B DRAM delle256posizioni usate, sotto lo stesso mutexBus. Publish visita
solo le posizioni presenti inordine crescente; esegue identico corpo con
verificaused/topic,filtri,eventi,qualità,callback e notifiche. Stesso commit e
consegna sincrona. Nessun task/coda/heap/PSRAM/IRAM aggiunto,capacità invariata:
256iscrizioni e48destinatari reali(la maschera64bit non implica64destinatari).
Creazione,unsubscribe,init e ritiroprogramma aggiornano la bitmap nello stesso
lock. Nessun successo anticipato o funzione saltata. Non è il precedente
indice pertopic1024B né la bitmap di presenza pertopic scartata.

Immagine sperimentale normale5be34b3b:32Bstatici/0BIRAM aggiunti,SDKconfig
identico,unico delta funzionaleBUS_ACTIVE_SUBSCRIPTIONS=1, tutte le sondeOFF.
Esito60s in corso: non adottare dal solo ragionamento o dalla build.
Testbus28casi PASS,inclusi slot1/31/32/63/255 riusati e limite256; corretti
errori iniziali nel NUOVO banco di test:assumeva64destinatari invece48 e confondeva
ordine dellecallback perposizione con ordine wakehook perdestinatario. Nessun
limite firmware cambiato; fallimenti conservati. I testhost non provano iltimer.

Piani prima del codice:LATENCY_PEAK_SPANS eBUS_ACTIVE_SUBSCRIPTIONS2026-12-25.
Target tutte≤100us e media<10us invariati,nessun PASS implicito per ora/cluster
o accuratezza elettrica. CAN resta inpausa.

## Primi confronti normali60s

| Variante | Attese | Extra medioµs | Maxµs | Oltre100µs |
|---|---:|---:|---:|---:|
| Riferimento28669 |35107|27,565|299|753|
| Solabitmap32B |34497|31,788|275|786|
| Solopoll dopoSVC |35094|27,795|197|661|
| Poll dopoSVC+TCPIPcore0 |35084|27,768|187|731|

Tutte0anticipi/oltre500µs/crash/variazioni archivio. Bitmapisolata nonadottata
per beneficio complessivo nonconvincente; poll utile sulla coda ma media
invariata, provvisorio in attesa di ripetizione/regressioni. AffinitàTCPIP
non dà vantaggio convincente e viene ripristinata alloSDKoriginale.
Poll aggiunge256B IRAM/0Bdati; non costoRAMtotalezero. La combinazione
bitmap+poll è in prova isolata,nessuna somma teorica dei risultati.

## Confronti successivi e prova causale

| Variante | Campioni | Media extraµs | Maxµs | Oltre100µs |
|---|---:|---:|---:|---:|
|timer-active-subscriptions|34497|31.787750|275|786|
|timer-post-service-poll|35094|27.795264|197|661|
|timer-tcpip-system-core|35084|27.767643|187|731|
|timer-scan-service-poll|34299|31.570891|232|657|
|timer-safety-recheck|34232|30.122546|308|456|
|timer-runtime-priority-two|35059|27.812630|220|705|
|timer-topic-keys-dram|35019|27.341072|233|840|
|timer-publish-causal-control (solo diagnosi)|35257|28,628953|200|865|
|timer-empty-work-guards|35820|26.991234|249|726|

Ogni riga60s, stessiasset/protezioni; controlloNOP è una prova causale
con treNOP al posto della sola pubblicazione delpeer, NON un candidato
funzionale né un risultato da adottare. Anche senza pubblicazione gli extra
frequenti restano: publish contribuisce a singoli tratti lunghi, ma non è
l'unica causa delle code. Non attribuire tutti i picchi alla CAN o adaltrocore.

Safetyatomic e Runtimeprio2 non adottati; indici32B/512B non convincenti.
Guardie lavoro vuoto: media26,991µs ma max249 e726oltre100, non adottate.
Poll postSVC rimane provvisorio: nessuna nuova configurazione produzione.

## Cambi task misurati (sonda, non prestazione normale)

30622attese/60s,media29,155µs,max249,665oltre100,0anticipi.
Traccia coerente del massimo: IRQ−33µs, IRQ→READY274µs,READY→resume5µs,
resume→lettura3µs. **Nessun cambio task né ingresso vTaskSwitchContext
fra IRQ e lettura**; storico32eventi copre completamente il tratto.
I due passaggi più recenti precedonoIRQ di181ms: l'hook è effettivamente
collegato e registra kernel,anche quando seleziona lo stesso task.
Non prova assenza di altriinterrupt/cachemiss, né attribuisce esclusivamenteCPU.
Milestone:mutexacquisito+33,topic+85,scansione+109→159,unlock+179,
publishritorna+229,frammentofine+250,READY+274µs.

Memoria temporanea sonde:2536B dati e1024B IRAM oltre0778;
budgetR2combinato conservativo7867≤8192B;normali sondeOFF.
Dopo letturaJTAG necessario OTA normale/SDK prima dei nuovi confronti.

Prossima prova circoscritta: controlloIRQ ad ogniistruzione completa e
riarmo successore prima del lavoro ordinario, sul riferimentoclockcorretto.
Riuso esplicito varianteesistente, non scambio di priorità o codice nelISR.
Target100µs e media10µs ancora APERTI.

## Confini istruzione,barriere e hint

| Variante60s normale | Campioni | Mediaextraµs | Maxµs | Oltre100µs |
|---|---:|---:|---:|---:|
|132b:poll adogniistruzione + postSVC|33897|24,334513|364|295|
|2196:132b +snapshotpuntatoreBus|33331|22,830278|214|331|
|7568:132b +hintRegistryprimadellascan|34326|22,820544|300|296|

Zeroanticipi/oltre500µs/crash/variazionearchivio;stessa fixture originale,
dueradioREADY. Non ancora qualificate/adottate,nessun 100us PASS.
132b migliorafrequenzaextra ma maxpeggiore,2196 miglioramedia/max
rispetto132b ma nondiminuiscefrequenza. Non sommarevalori ditabelle.

Disassembly2196 prova sei istruzioniMEMW tutte primadelcicloBus;
nel132b treMEMW sononelcorpo256iterazioni,altretre periscrizionematching.
Acquisizione atomica iniziale seq_cst conservata; datirecordprotetti
dallostessomutex,nessun indice o limite tagliato.0Bstatica/IRAMextra.
Prima build respinta per collisione dei nomi campo con macro,correttaprimaflash.
Registryhint costa8B ELF:4Batomico+4Ballineamento,non4Btotali.
Guardia iniziale4B respinse prima del flash,conteggiocorrettoverificandosimbolo.

## Telemetria su revisioneRuntime e combinazione

|60s normale|Attese|Mediaextraµs|Maxµs|Oltre100µs|Iterazionipeer|
|---|---:|---:|---:|---:|---:|
|b066:VM_STATUS_REVISION su132b|34112|19,954415|248|108|2336936|
|f40c:b066+snapshotBus+hintRegistry|34287|23,744655|200|166|2356536|

Zeroanticipi/oltre500µs/crash/variazionearchivio. b066152Bstatici/0BIRAM
vs132b;f40c8Bstatici ulteriori. **Combinazionenonadottata:** maxinferiore
ma media/frequenza peggiori,nonsommarevantagesingoli. La progressione
delpeer è un contatorefunzionale,non misuraCPUlibera e non garanzia
dithroughput. Anche132b riduceprogressione rispetto0778,quindinon
pretenderegratis tuttiipoll; valutare ilbilancio dopo ripetizione.

Su b066 quattrogruppihost Interpreter/Scheduler/ProgramManager/Services
PASS, incluso nuovo testrevisione suyield/HALT/reset/trap/loadfallito/unload.
Native runtime_services_threadsPASS:2000job/epoch/backpressure e
notificationdeadline; corretto testheaderRegistry/Bus condizionale al
relativoworker,nessun codiceproduzione richiesto perrisolvere vecchioblocco.
Nessuna qualificaaggiuntivafisica/CI/tag oPASS100us implicito.

Segue provaWakeBits0B e controlloNOP sullo stessofirmware,non ancora
esiti al momento di questa nota.

## WakeBits,debug e controllo causale dopoVMcache

|60s|Attese|Mediaextraµs|Maxµs|Oltre100µs|
|---|---:|---:|---:|---:|
|e5e2:b066+WakeBits|33371|18,996434|235|134|
|Stessoe5e2,peercon3NOP invecepublish (diagnosi)|33390|18,960946|156|6|
|8118:b066+debugemptyguardisolato|35126|18,936884|274|95|

Zeroanticipi/oltre500µs/crash/variazionearchivio. NOPNONè un prodotto
qualificabile e non elimina funzionifirmware;duefinestre indipendenti,
non128eventi identificati unoaduno. La frequenzacalaoltre95%,media
invariata:pubblicazione importante perpicchi,altro percorso perlamedia.

Debugguardusa soltanto i ramiArelativi a watchpoint/sessione,nonIO/remote.
Nessun testfisicoattivo DBGnuovo giàattestato;ancora screening,nonadozione.
WakeBits mantienestackpublish848B,0Bnuovistatici/IRAM.
SliceIRAM40aed:helper707B e 23simboli/code+literal+padding7599≤8192;
caller848+helper96=944B,incrementodi catena96B,nessuna nuova heapallocation.
Prima build respinta perché GCCcloneconstprop nonmappato;corretto
noinline+noclone suGCC,con noinlineClangSIM,prima del flash.
Helper piccoli025d compilati maNONcaricati:27simboli,upper8157≤8192,
nessun aumento delcap. Attendereprima esitoslice60s.


## Worker e nuova attribuzione, nessuna adozione

Prove normali60s:

|Variante|Campioni|Media extra µs|Max extra µs|Oltre100|
|---|---:|---:|---:|---:|
|FreeRTOS-only Performance,562de|34452|19,312435|328|106|
|Full publish Worker Core0,40030ecc|33165|22,599789|231|234|

Entrambe non adottate: non risolvono coda e il worker peggiora media/frequenza rispetto b066. Capacità invariata per costruzione non equivale a prestazioni/funzionalità tutte qualificate; nessuna promozione.

Traccia separata8b466:31314campioni,25,378201medio,296max,758oltre100; diagnostica perturbante. Nel massimo IRQ+19, poi277us fino lettura:87us IPC1 identificato da handle SDK,18us cambi contesto,172us Runtime o interrupt non distinti. Cronologia coerente; decoder iniziale assumeva erroneamente Runtime al primo evento anche con flag IRQ-altro-task, marcando non valida l’attribuzione. Corretto decoder, dati grezzi immutati. Non attribuire questa diagnosi al299us storico non tracciato.

Nessuno degli otto massimi nel nuovo submit/publish/completion. Gruppi frequenti Debug382 e Registry119, quindi prossimo esperimento: checkpoint esistenti fra primo Registry, Debug e Scheduler su b066 senza worker, piano dedicato prima del codice. Configurazioni SDK/soglie/capacità invariati. Pausa IPC circa5s compatibile con commit trial ma causalità flash non dimostrata; nessun autosuspend/rollback/durabilità modificato.

Dopo probe JTAG, comando52 ritorno ordinario28669 e conferma SDK osservata; watchdog ripristinati. Esperimento confini4059b0 comandi53/54, esito ancora da leggere.


4059b0 normale completato:35242campioni,media18,741388,max239,47oltre100(0,133%),peer2418562,0anticipi/oltre500/crash. Due checkpoint senza rimuovere chiamate migliorano media/frequenza rispetto b066, ma100us NON raggiunto. Non qualificato funzionalmente né adottato. Traccia cf96f7c5 comandi55/56, solo sonde aggiunte; budget combinato conservativo7841/8192, code+literal+padding. Prima stima somma deltaIRAM intero e cluster già cresciuto dava8267 per doppio conteggio: NON usata per autorizzare flash; revisione esatta funzioni diagnostiche452B+60B literal+150B padding aggiunti al cluster7179=7841. Ritorno normale4059b0 comando57 dopo letturaJTAG necessario prima altre misure ordinarie.


Aggiornamento: OTA58 della combinazione3fcc2e0 terminato, ma Hello postboot e ripresa sola lettura falliti. NESSUNA confermaSDK né prova60s;59 mai eseguito. Non contarla come confronto superato o firmware installato verificato. Portaowner141 chiusa. Inventario Mac vedeUSBtarget, avviata una sola nuova connessione142 senza comandi. Necessario recupero prima di continuare; nessun esito inventato. Ultimo avvio confermato4059b0/57 precede OTA58, non identifica immagine effettiva successiva.


## Ripresa dopo scollegamento USB — esito normale3fcc

Impronta ELF32B f55ac9d3...dae533 letta sul dispositivo uguale esattoELF3fcc congelato: correzione effettivamente avviata, nessun rollback4059. Lettura sola identità dopo16FREE/Standby/radioOFF,halt5,9ms,core ripresi. PoiOTAordinaria della stessa3fcc e confermaSDK PRIMA della finestra60s; nessun debugger dopo. Fallimento58 conservato separatamente, nessun risultato inventato suquello.

|Normale60s|Campioni|Media extraµs|Max extraµs|Oltre100|Progresso peer|
|---|---:|---:|---:|---:|---:|
|4059b0 confini senzaWorker|35242|18,741388|239|47|2418562|
|3fcc Worker+confini|33581|21,371996|180|137|2074437|

Zero anticipi/oltre500/crash/erroriVM nella prova3fcc,cleanupStop/Delete/radioOFF completato. Massimo inferiore in questa finestra NON compensa media+14%, frequenzaoltre100triplicata(0,408% vs0,133%) epeer−14,2%. NONadottato; ripristino normale4059b0,nessuna soglia/frequenza/capacità/protezione modificata. Nessuna qualifica esaustiva delle altre funzioni o garanzia worstcase da60s. Target100us/media10us rimangonoAPERTI.

Evidenza work/timer-worker-service-boundaries-recovery-2026-12-25; ritorno work/timer-worker-service-boundaries-rollback-2026-12-25. Owner143comando4restore5guard10s6stop: leggere conferma eguardprima dichiarareripristino effettuato.


## IndiceDRAM pertopic, prova mirata dopo ripristino4059
Unica differenzae1d88869=BUS_SUBSCRIPTION_INDEX ON; indice esistente1024Bstatici,0IRAMdelta,SDKconfigidentica,sondeOFF. NessunWorker/PSRAMindex/bitmap/chiavi aggiunti.60s fisici:33934attese,17,517829µsmedia,191max,56oltre100(0,1650%),peer2335655. Zero anticipi/oltre500/crash/erroriVM,cleanupcompletato. Rispetto4059media18,741/max239/47oltre100su35242(0,1334%)/peer2418562, abbassa media/max osservati ma aumenta leggermente frequenzaoltre100 epeer−3,4%. Non beneficio complessivo convincente per1024B RAM interna, quindi NONadottato; tornare4059 eguard10s. Non si può attribuire tutto191us alla scansione né garantire worstcase. Target100us/media10usAPERTI. Piano PROPOSED_BUS_INDEX_DRAM_TARGETED_2026-12-25.md,evidenza bus-index-dram-targeted.json. Nessuna suiteestensivaaggiunta senza beneficio.

Ripristino4059b0 effettivamente completato eSDKconfermato;guard10sPASS(programmaassente,Standby16FREE,radioOFF,logINFO,crash0,nessunriavvio),owner144 chiuso. NessunJTAGnella ripresa. Nessuna nuova qualifica completa o ripetizione del riferimento60s dopo ripristino identico.


## Guardia pre-publish su richiesta IRQ già presente — beneficio provvisorio
La richiesta hardware è anticipata32us: "IRQpending" non significa necessariamente scadenzaassolutagiàsuperata. Nel massimo cf96 IRQalmarker502 e503+14us precedeiniziodellavorolungo. Nuovo flagdefaultOFFPUBLISH_PENDING_DEADLINE: dopo validazioneSVC eprimadiBus, seIRQpending usa retryHAL_BUSYgiàesistente,PC−3/argsretained/nessuneffetto,poiR2servetimer. Non interrompecommitnéometteconsegne;restanoi controlliautoritativiBus. Noindice/Worker.

|Normale60s|Campioni|Media extraµs|Max extraµs|Oltre100|Peer|
|---|---:|---:|---:|---:|---:|
|4059b0|35242|18,741388|239|47|2418562|
|acccb379guardia|35658|17,060043|196|35|2444840|

Zero anticipi/oltre500/crash/erroriVM,SDKidentico,statico0/IRAM0delta. Miglioranomedia,maxosservato,frequenzaoltre100 epeer;noncertezza statistica/worstcase da60s. Minimo8testlogicalretryPASS;8debugfisici(conwatchcapture)+8sessionefisiciPASSsenza riavvii/variazionearchivio. Mantenuto sulbancoPROVVISORIO,nonpresetrelease;100us e10usAPERti. Rootwork/timer-publish-pending-deadline-2026-12-25,pianodedicato,evidenze publish-pending-deadline*.json. NessunJTAGnémodificasoglie/frequenze/capacità/protezioni;guardfinale/chiusuraownerattendere.

Guardfinale10s verificatoPASS,boot612 stabile,Standby16FREE,programmaassente,radioOFF,INFO,crash0. Owner145/146chiusi. Errore solo nel salvataggio145/5(directoryguardinesistente) preservato; corretto percorsofinal-guard/rerun10sowner146 senza modificarefirmware o dati60s. Candidatoacccb379 resta installatoprovvisorio,obiettiviaperti,presetreleaseinvariato.

## Prepared R2 e hint Scheduler — continuazione autonoma

| Variante | Campioni | Extra medioµs | Maxµs | Oltre100µs | Progresso peer |
|---|---:|---:|---:|---:|---:|
| Prepared16 e658 |34984|19,696004|167|25|2390109|
| Prepared32 843f |35042|18,502369|138|29|2394903|
| Coda vuota Scheduler E8 |35350|17,138557|162|25|2418997|

Tutte zero anticipi/oltre500µs/crash nella finestra normale. E8 elimina i tentativi ripetuti di lettura della coda comandi vuota riusando l’atomico già presente; FIFO, capacità16 e comandi accettati preservati. Migliora Prepared32 per media/frequenza picchi/progresso, non per massimo. Non è garanzia100µs e non raggiunge10µs medi. Prepared16 non adottato da solo perché peggiora la media del riferimento accc17,060µs. Valutare medie e code insieme, non scegliere soltanto il massimo più basso. Campioni sono finestre diverse, nessuna somma dei benefici indipendenti.

Diagnostica separata a310:29121attese,28,115690µs medio,265oltre100 e un picco21703µs. L’interrupt stesso è arrivato21612µs tardi, a circa5s durante persistenza trial, taskIPC1. Questo fallimento resta conservato: non è un’operazione publish da21703µs. Altri picchi207/161/155µs restano da attribuire; le sonde alterano il carico e non sono confronto normale.

Verifiche preliminari flash: ID0x464016, drivergeneric; SDK5.5.4 riconosceSUSPEND. BootloaderAPI ufficiale ha restituito v5.5.4, nessuna scrittura bootloader/eFuse. Esperimento standardAUTO_SUSPEND isolato, nessuna force-enable; protezioni e IRAM LED mantenute anche quando SDK ne nasconde le opzioni. Risultato da aggiungere dopo screening fisico.

Erratum strumenti: un comando GNUobjcopy di ispezione senza secondoELFoutput ha normalizzato metadati dei fileELF congelati accc/e658/843f. BIN e hash immagini restano invariati verificati; originali ELF non ricostruiti né riattestati. Conservati hash prima/dopo e sidecar locali PROVENANCE. Le future letture usano elf_section_bytes.py senza scrittura o copie separate. E8ELF originale intatto. Il fallimento della prima sonda flash dovuto a questo confronto è conservato; ripetuta suE8 valida.

## Flash: confronto riprodotto e variante esclusa

| Firmware/carico | N | Media extraµs | Maxµs | >100µs | >1ms |
|---|---:|---:|---:|---:|---:|
| E8 normale |35350|17,138557|162|25|0|
| Auto-suspend normale4dd |34349|18,483245|143|33|0|
| E8 stress3uploadinattivi |35222|19,181989|1833|85|43|
| Auto-suspend stress3uploadinattivi |34085|20,796245|4197|108|32|

Zeroanticipi/crash,stato/slot/digestattivo preservato in tutti3cicli pervariante. Auto-suspendNONadottato: pur riducendo conteggi>1ms, peggiora media/massimo/progresso,nessunbeneficio complessivo qualificato. Non èchiusoilcaso21msNVSosservatoinprecedenza.

Diagnostica2847 sottoidenticostress:29327attese/31,015µs medio/3442max; IRQ−33µs e3466µsIRQ→ready nelPMround,nessuncambiotask lungo3475µs (altreISRnondistinte). Marker103→1041339µs,105→1061741µs: serviziesistentirallentati, nonritardoIRQ. Itriggerhost15/30/45s sonodopoStartACK,cheattende trial5s; corrispondonoacirca20/35/50sMCU,quindipicco50,193s coincidecon3ºupload,nonconevento5sdopo. Sondeperturbanti nonusarecomequalifica.

Prossima variantea627:solo placementPMruntimeintero inIRAM,SDKoriginaleE8senzaauto-suspend,nessuncambiosorgenteoperativo. +1536BIRAM,0statici; conteggioesatto23simboli,codice7075+letterali672+padding36=7783≤8192B. Boundconservativo8377FAILconservato,esameesattomapsezioni/simboli ha risolto stimasenzaalzarecap. AncoraNONmisurato al momento diquesta nota.

## PMroundIRAMa627: beneficio normale misurato

36894attese,13,777877µs medio,144max,8oltre100(0,0217%),0anticipi/oltre500/crash,peer2534094. RispettoE8 17,138557/162/25/peer2418997 migliora media,freqpicchi e progresso. +1536BIRAM,static0,stessocodice funzionale. Prova provvisoria,nonpreset néqualificacompleta,target10µs/100µsrestanoAPERTI. Ulteriorevariantee37b sposta4helperidentici(letturarevisione,execution_enabled,generation,status_take),+256BIRAMrispettoa627;esatto8051B/8192,BINe37bb563f3bdec743ea832476a49ae3a6842698ba9f028a79ceacd57473a6381. Misuradaeseguire,nonaggiungerebeneficiteorici.

## Margine di risveglio: primo risultato medio sotto10µs

Notifica condizionale62cc esclusa:36197campioni/13,441805µs medio/131max/22oltre100/peer2478585 rispettoa62713,777877/144/8/2534094. Un miglioramento medio di0,336µs non è beneficio netto con peggiori code/progresso.

Lead48b00 (solo anticipo allarme interno48 invece32µs,vera scadenza invariata):36683campioni,9,357441µs medio,125max,4oltre100,0anticipi/oltre500/crash. Peer2516681,0,687%meno del riferimentoa627:possibile costo/variabilità da separare,non dichiarare CPU gratis. Nessuna RAMaggiuntiva;capesatto7783/8192B. Targetmedio sotto10superato in una finestra,non ancoraqualificato;targettutti≤100ancoraaperto. Successivoconfrontolead64inpreparazione,stessesoglie/servizi echiaro costoattivomassimo3,2%corea1kHz rispetto32µs. Nessuna adozionepreset perora.

## Esito consolidato del confronto, non release

Due finestre sul medesimo3ca:72769attese,7,660061µs extra medi,96µs massimo,0oltre100µs/anticipi/crash. Progressopeer2489749 e2491075. Controlli fisici attese/debug8/sessione8/ADC3/digitale3 tuttiPASS, guardia finale10s Standby16FREE/radioOFF. Fonte:precision-candidate-summary.json e copie delle singole prove. Esportata preset separata timer-precision-candidate; configure nuova risolveSDK e macro identici alBIN misurato,nessuna nuovaqualificaBINimplicita. Profilo/risorse/limiteflash documentati in docs/architecture/TIMER_PRECISION_CANDIDATE_2026-12-25.md.
