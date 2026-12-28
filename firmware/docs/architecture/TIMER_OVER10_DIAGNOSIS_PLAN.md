# Piano di diagnosi degli sforamenti oltre 10 µs

Stato: piano approvato da Andrea; diagnosi autorizzata, correzione subordinata alle evidenze.
Nessun nuovo esperimento è autorizzato dalla sola presenza di questo documento.

## Punto di partenza

Riferimento R13, immagine
`4b29fd9b49f07445c54bbfd2c90a7ba2e208fd7d73842bc86b1991bf4eaffd3f`:
124.764 attese in tre minuti fisici, extra medio 6,996818 µs, massimo 34 µs,
1.021 attese oltre 10 µs, nessun anticipo. La statistica non è una garanzia
universale. Banco, fixture e limiti sono nella guida
[di ripresa](../../tools/TIMER_DIAGNOSIS_RESUME_2026-12-27.md).

## Fatti e limiti dell'attribuzione

- R19/R20 mostrano eventi con ingresso tardivo nel checkpoint, prima di READY.
  Il lavoro interno misurato del checkpoint non spiega tutta quell'attesa.
- R22 mostra anche un evento lungo dopo READY: non esiste ancora una causa
  unica dimostrata per tutti gli sforamenti.
- R17 non vede cambi di task vicini ai suoi massimi; altre tracce escludono
  il tick per alcuni massimi. Non generalizzare questa esclusione a ogni evento.
- R27 misura attese del percorso istruzioni, non esclusivamente miss della
  cache flash. L'intervallo include il preavviso: non coincide con l'extra.
- Nell'ultimo controllo R13, 247 dei 330 sforamenti sono nella fascia 6 di
  dieci fasce da 100 µs, usando `(deadline - inizio campagna) modulo 1000`.
  In R32 prima prova sono 317 su 361 nella fascia 7. È una concentrazione
  di fase da correlare a eventi reali, non la prova della responsabilità del tick.
- Spostamenti isolati in IRAM e aumento del preavviso non hanno eliminato
  i picchi. Il nome dell'ultimo servizio e un PC letto successivamente non
  identificano l'istruzione che ha trattenuto l'esecuzione.

## Ordine del lavoro, dopo la ripresa

1. **Rianalisi delle evidenze esistenti.** Separare sforamenti 10–20 µs da
   quelli maggiori; ricostruire distribuzione di fase, IRQ→checkpoint→READY
   e READY→prima lettura. Non mescolare binari normali e strumentati.
   Segnalare i campi non disponibili: non ricostruire dati mai registrati.
2. **Una sonda correlata, non una correzione.** Verificare prima nel codice
   SDK quali punti di ingresso/uscita IRQ e quali contatori siano osservabili
   con costo limitato. Registrare un identificatore di scadenza, i passaggi
   del timer, i tratti di servizio attraversati e gli intervalli effettivi
   di interruzione/cambio task. Se acquisibile correttamente, registrare il
   PC interrotto dal contesto salvato, distinguendolo dal PC del logger.
   Dati in buffer interno limitato, nessuna stampa o allocazione per campione;
   conteggi per tutti gli sforamenti e campioni dettagliati limitati con
   politica esplicita, contatore di perdite e nessuna selezione nascosta.
3. **Prova fisica di 60 s.** Stessa fixture e radio READY. Misurare il costo
   della sonda e l'incertezza dell'orologio; non attribuire le sue latenze
   al riferimento. Conservare tutti i campioni iniziali. Correlare la fase
   agli IRQ reali, non soltanto a un periodo supposto di 1 ms. Classificare
   separatamente attesa prima del checkpoint, interruzione durante il percorso,
   memoria, lock e tratto dopo READY. Le categorie possono sovrapporsi:
   non sommarle senza separarne gli intervalli.
4. **Esperimento causale limitato alla categoria dominante.** Dopo avere
   identificato il tratto e l'evento, cambiare un solo meccanismo mantenendo
   tutti i servizi. Esempi condizionati all'evidenza: ricontrollo della
   scadenza prima del tratto realmente lungo; completamento differibile dopo
   la ripresa della VM; accorciamento del lock effettivamente conteso;
   collocazione del solo percorso di memoria dimostrato critico. Non scegliere
   ora una di queste soluzioni come se la causa fosse già nota.
5. **Verifica causale e scelta.** Confrontare 60 s A/B, ripetere il beneficio
   promettente e, se necessario, ritorno A. Cercare riduzione della specifica
   classe di eventi, non soltanto un massimo casualmente più basso. Misurare
   media, conteggi oltre 10/20 µs, massimo, CPU e lavoro utile. Solo dopo un
   beneficio ripetibile svolgere le regressioni funzionali pertinenti.

## Criteri e vincoli

Obiettivo invariato: extra medio e massimo osservato strettamente sotto 10 µs.
Nessuna ripresa anticipata, soglia ampliata, servizio saltato, riduzione di
frequenze/capacità o soppressione di IRQ/protezioni. Conservare il cap di
8.192 B per codice IRAM selezionato, letterali e riempimenti, e documentare
separatamente i dati temporanei della sonda e il suo costo di stack.

Una prova breve favorevole non certifica il worst case universale. Ogni
passaggio deve produrre una conclusione circoscritta, oppure restare indicato
come non determinato. Prima di nuovi cambiamenti registrare impatto, risorse,
rischi e ripristino; il ticket futuro `FW-TIM-US-01` resta separato.

## R33 — misurare il gestore completo del tick Core 1

Prima del codice: usare il raccordo diagnostico R19 per clock originale e
conteggio dei campioni, rimuovendo soltanto le sue sonde IRQ/READY. Il percorso
funzionale R13 resta invariato. Collegamento `--wrap=esp_intr_alloc` sostituisce
il solo puntatore SysTickIsrHandler per la sorgente SYSTIMER Core1 con un
wrapper in IRAM che chiama l'originale una volta, con lo stesso argomento.
Tutte le altre allocazioni e gli stessi flag/priorità restano intatti.
Nessun file SDK modificato. Verificare nel disassemblato la chiamata reale e
la registrazione unica. Il wrapper registra CCOUNT prima e dopo l'intero
gestore; non pretende di misurare il prologo/epilogo del vettore. Non leggere
EPC come PC certo senza aver validato il livello e il contesto salvato.

Ring di otto intervalli, contatori per tutte le attese e tutti gli sforamenti;
conservare i primi 16 sforamenti e i 16 massimi, dichiarando la selezione.
Associare solo intervalli completati prima del clock originale; segnalare
una copia interrotta o un bracket del clock oltre 2 µs, senza eliminare il
campione dal risultato VM. Nessuna stampa/allocazione nel percorso osservato.
Dati statici temporanei <=4096 B, stack ISR extra <=64 B, IRAM selezionata
completa <=8192 B. Se il cap non basta, fermare il caricamento e rivedere la
sonda, non ridurre funzioni o cambiare il limite. Nessun dato CPU della sonda
è una misura di occupazione normale.

Un minuto fisico, fixture invariata e radio READY; nessun build concorrente.
Il report deve concordare con il numero di campioni della fixture e avere
registrazione del wrapper esattamente una volta. Calcolare separatamente
sovrapposizione tick/scadenza e vicinanza del tick, per 0–10, 10–20 e >20 µs.
La sola vicinanza non dimostra causalità: se emerge una classe dominante,
misurarne la durata e la copertura temporale prima di formulare la correzione.
Ripristino: immagine R13 esatta, conferma SDK e guardia finale.

## Esito R33 e piano R34: punto realmente interrotto e READY

R33: 38.746 attese, media 7,014995 µs, massimo 32 µs, 373 oltre 10 µs,
15 oltre 20 µs, nessun anticipo o riavvio. Tutti i clock corrispondono alla
fixture, zero campioni mancanti e registrazione wrapper unica. Metadati
invalidi in 580 casi (546 copie attraversate da tick, 34 bracket >2 µs):
non eliminarli dalle statistiche VM. Su metadati validi, 257 sforamenti
si sovrappongono al gestore e 262 sono vicini entro 40 µs. Non si può ancora
dare la frazione di invalidi tra i soli sforamenti: aggiungere quel conteggio.

I primi campioni 11–13 µs mostrano gestore di circa 3 µs durante il ritardo.
I massimi 31/29/26/25/24 µs hanno gestore terminato rispettivamente circa
646/120/754/342/368 µs prima della scadenza: non sono spiegati dal tick
immediatamente sovrapposto. Il massimo 32 µs ha tick terminato 4,16 µs prima
della scadenza; il solo gestore di 3,075 µs non ne spiega il resto.
Non cambiare il firmware funzionale da questa diagnosi incompleta.

R34 conserva R33 e aggiunge il PC dal frame realmente salvato dal port Xtensa,
non il PC del logger: SDK _frxt_int_enter salva SP nel primo campo TCB prima
di passare allo stack ISR; il vettore salva PC in XT_STK_PC. Usare tipi SDK,
memcpy per il primo campo opaco e controllare nesting==1; static assert su
offset PC del tipo XtExcFrame. Nessuna lettura se il contesto non è valido.
Il tick è LEVEL1 nel config verificato. Memorizzare anche READY e il relativo
due prima che wake_us venga azzerato, senza chiamate extra all'orologio µs.

Report versionato, contatori invalidi distinti per >10 e >20, primi16 più
16massimi, dati <=4096 B, ISR extra <=64 B, IRAM completa <=8192 B. Nessuna
priorità, IRQ o SDK modificato. Se il cap non basta, non caricare. Un minuto
fisico identico; mappare i PC all'ELF esatto e distinguere prima/dopo READY.
Lo scopo è scegliere una correzione motivata, non migliorare la sonda per
far passare il target. Ripristino sempre R13 esatta.

## Esito R34 e piano R35: ripetizioni della lettura hardware dell'orologio

R34: 39.275 attese, media 7,033660 µs, max29,339oltre10,8oltre20,zero
missed/early/crash. 534 metadati invalidi sul totale;15fra gli sforamenti
oltre10 e1fra gli oltre20. Su metadati validi253sforamenti si sovrappongono
al tick. Due massimi28 hanno READY a+23,31/+23,21 eclock a+27,49:ritardo
principale prima diREADY;intervallo successivo circa4,2µs. Tutti i sette
massimioltre20con bracketvalido hannoREADYtardivo. Max29ha bracketdel
clock27,708µs:ancoraggio non valido,ma durata del blocco clock misurata.
Il vecchio tick precede clockBefore;non esclude un tick dentro ilbracket.

PC vero daframeSDKverificato:IRQtipici arrivano anche in systimer_hal_get_counter_value
e nelcheckpoint. Non attribuire massimi nontick alPC di un tick lontano.
Atomiche: CONFIG_STDATOMIC_S32C1I_SPIRAM_WORKAROUND attivo;il lockglobale
è perindirizziPSRAM,quelliDRAMusano stubS32C1I. Nessuna modifica alleatomiche
giustificata dall'indirizzo della sola routine di smistamento.

R35 rimuove le sonde tick/READY e verifica la routine SDK comune adACK e
time_now. --wrap=systimer_hal_get_counter_value,nessun editSDK. Solo il
RuntimeCore1attivo fuoriISR usa una copia strumentata dell'identico algoritmo
SDK snapshot/attesa validità/LO-HI-LO:stessi loop,stessi valori restituiti.
Tutti gli altri contesti chiamano l'originale. Contare separatamente spin
di validità e ripetizioni perLOcambiato,CCOUNTinizio/fine,valore64bitrestituito.
Ring8 a singolo proprietario Runtime;nessuna stampa/allocazione/lock extra.
Scope1intorno al clockVM,scope2nel tratto di attesa deadlineAcknowledge.
Il collector si esegue dopo il valore utente e conserva primi16+16massimi,
correlando la lettura VM al valore reale e le lettureACK alla stessa scadenza.
Non usare solo la vicinanza come prova. La conversione tick→µs deve coincidere
con SDK16MHz;verificareconfig e codice prima del flash. Se una lettura è stata
sovrascritta nel ring,segnalarla,non ricostruirla.

CapIRAM8192B,dati temporanei4096B,stackallocazioni invariati;nessunIRQ mascherato,
nessunsoglia cambiata. Se la copia strumentata non entra,non caricare. Un minuto
fisico;soltanto se ripetizioni/durate spiegano i ritardi formulare un diverso
protocollo di lettura coerente64bit,con compatibilità/rollover/monotonia e
concorrenza da verificare. Non applicarlo preventivamente.

### R35b: spazio temporaneo per la sola sonda

La prima build R35 non è caricata:8225B di soli codice+letterali,prima del
riempimento,superano8192. Non allargare il cap. Per questa diagnosi soltanto
riutilizzare la separazione R30c dei due corpi canonici debug/fast:stesse
istruzioni,debug disponibile inFlash,fastinteramenteIRAMecontato. Già misurata
ma non selezionata perprestazioni normali;non diventa prerequisito o variante
selezionata. Stackextra diretto16/32B comeR30c,allocazioni invariate.

R35b è un binario diagnostico con layout differente:non confrontarne media/CPU
come se fosse R13 normale. Serve a verificare se i loop della letturaSDK sono
responsabili delle durate osservate. La correzione eventuale sarà provata sul
riferimento normale senza questa separazione. Nel cap contare anche il corpo
fastseparato e tutta la sonda. TettoIRAM e dati immutati.

### R35b parziale e correzione della sola sonda R35c

R35b39.005attese/media7,897475/max55,641oltre10,63oltre20,zeroearly/crash.
È diagnostica,non peggioramento della versione normale adottata. 260 lettureVM
non ritrovate nel ring8:non ricostruite. Nei massimi registrati la letturaVM
misura0,64–0,65µs,polls2,retries0:non spiegano quei picchi. Solo2sforamenti
hanno retrydi coerenza nella letturaVM. Nessunacausa nuova esclusiva accertata.

Errore nella sonda:scope2era impostato dopo la prima hal_deadline_ack,che
normalmente completa tutta l'attesa;quindi mancava il tratto principale.
R35c imposta scope2prima di quella chiamata e loazzera anche sull'uscita
anticipata. Nessun ordine o controllo funzionale cambia. Ring32 perridurre
sovrascritture:768Btemporanei inpiù,totaleatteso3736<=4096. Stesso capIRAM,
stackallocazioni invariati,reportversion21. Ripetere solo il minuto diagnostico
e non interpretare i contatoriACKvuoti diR35b come assenza di ritardi.

## R35c: retry non dimostrati responsabili; piano R36 chiamante/corpo

38.732attese,media7,901812/max40,656oltre10,84oltre20,zeroearly/crash/missed.
Tutte38.732lettureVMritrovate nel ring32;2.997.336lettureRuntimeosservate.
1sforamentoha retryVM,21hanno retryACK. Nei16massimi lelettureVM sono
0,64–0,65µs e quelleACKregistrate circa0,64–0,69µs,normalmente polls2/retries0.
Max40:letturaACK0,675µs restituiscegià scadenza+32µs. Max38:ACK0,642µs
restituisce+30µs. Queste letture non spiegano da sole il ritardo precedente.
La selezioneACKera per durata del corpoSDK,non del chiamante:non dedurre
che ogni chiamata circostante fosse breve. Nessun diverso protocolloSDKapplicato.

R36 aggiunge dueCCOUNT intorno alla chiamata esp_timer_get_time nel backend
hal_time_us,solo sulRuntimeCore1fuoriISR. Correla quelmedesimo recordSDK
all'inizio/fine del chiamante;ring a unicoTaskproprietario,nessunlock e nessuna
letturaIRQ. Privato headerplatform condiviso soltanto fra i duebackend TU.
SelezionareACKperdurataINTERAchiamata,econservareancheladuratainterna/retry.
Ridurre report dettagliato aprimi8+8massimi (conteggi restanotutti)per restare
nelcapdati4096 nonostantei4CCOUNT perpicco. Reportversion22/412word.
IRAMcodecompleta<=8192,diagR30ctemporanea resta,stackallocazioni invariati.

Un60sidentico. Se chiamante lungo/corpoSDKbreve,iltrattononèsicuramente
il loopLO-HI-LO:localizzare chiamate/prologo/ritorno/IRQ prima di correggere.
Seentrambi brevi,ildelayprecedehal_time_us e va misurato fra checkpoint/ACK.
Nessunrifacimento speculativo della letturaSDK,nessunafunzione o frequenza
ridotta. Conservare il riferimento normale e ripristinarlo alla fine.

## R36 esclude la chiamata clock nei massimi; piano R37 pausa flash IPC

38.245attese,media8,518891/max39,745oltre10,61oltre20,zeroearly/crash/missed
e tutte lettureVMritrovate. Nei8massimi31–39µs,ilcorpohardwareSDKè0,642–0,650µs,
chiamatacompletaVM1,175µs eACK1,033–1,113µs,catene temporali valide.
L'ACKleggegiàlatenza22–30µs:il ritardoprecedequesteletture. Nonriscrivere
protocolloSDK,nondichiarare register-window o lockcome causa da questi dati.

R37 verifica ilmeccanismoSDKconcreto che sospendeCore1perflash:cache_utils.c
usaesp_ipc_call_nonblocking(core1,spi_flash_op_block_func,arg). Sostituire
SOLOquelcallback conunraccordoIRAMchechiamal'originale UNAvolta conlo stesso
argomento e registra esp_timer_get_time prima/dopo sulCore1. Identici handshake,
sospensione scheduler,cache,interrupt,priorità,wait/nonblocking,ritornoSDK.
Nessunacontestostrumentato su stackdel chiamante:callbackconosciutostatico,
argomento invariato,nessunproblema di durata sul nonblocking. Noneseguire
altrettesteIPC stallISR solo perché esistonol'API:nonèlo stessopercorsoflash.

Ring8diintervalli,produttoreIPCtaskCore1/consumatoreRuntimeCore1,sequenza
pubblicatarelease e copiaverificata,flagmetadatoincoerenteseinterrotta.
Confrontare intervallo comuneµs condeadline e valoreVMperogni campione.
La durata comprende scheduler/cache e overhead delraccordo,nonun tempo
CPUesclusivo. Unmiss non esclude altriinterrupt/IPI opause non coperte.
Reportv23/460word,primi8+8massimi,tuttiicontatori,IRAM<=8192B,dati<=4096B,
stackallocazioni invariati e nuove corniciISR/task<=64B. Nessun servizio
soppresso o protezione allentata;correzione solo dopocorrelazione valida.
Un60sidentico,diagnosticR30cancoratemporanea,ripristinoR13alla fine.

### R37b: osservare direttamente il guard flash su entrambi i core

Prima di caricareR37,verificati i chiamantiSDK:ilcallback può bloccareCore0
quando laflashègestita daCore1,eviceversa. R37noncaricata. Per coprireentrambi
senzaambiguità di durata del callback,monitorare invece leAPI guard default
`spi_flash_disable_interrupts_caches_and_other_cpu` e `spi_flash_enable...`.
Il puntatoreguard in flash_ops.c proviene daTU distinta e viene verificato
nel link. Chiamare leAPIoriginali sempre una volta. TimestampINIZIOsoloDOPO
ildisable originale (peerinblocco/cacheoff),FINEprima dell'enableoriginale;
questoèun sottointervallo confermato della sospensione,non un tempoCPUesclusivo.
Non cambiare ilguard,IRQ,cache,scheduler,handshake,priorità o timeout.

Chiamareesp_timer_get_timesoloquandoNativeenabled (mai prima diinitclock),
anche in cacheoff:camminoIRAM/DRAMgiàverificato;SDKoriginalerealclockcore0
ecloneidenticoRuntimeCore1. Intervallo pubblicato PRIMA di riabilitarecache
epeer,cosìRuntime non legge mezzi record. Ring8percore con cursori release/
acquire;reportincluderaw ring finaleper analisi postfinestra. Dati<=4096B,
IRAM<=8192B. Reportv24/540word,primi8+8massimi. Un60s,invariatoassetto.
Gliintervalli osservati sono guard cacheoff;zero non esclude altriIPCoIRQ.
Questoèancora diagnosi,non correzione funzionale né versione selezionata.

## Blocco rete e R38: motivo radio, nessuna correzione timer

DopoR37b installata,WiFiERRORprima delLoadVM. RipristinataR13esatta,SDK
eguardia10sPASSboot784/crash0:stessoERRORdopo30s. Occupazionememoria
monitoratacirca92,55%,nonprovaesaurimento. UtenteconfermanuovareteStarlink;
scansioneMacconfermaSSID2,4GHzsulcanale11,segnale-46dBm. Credenzialiprivate
aggiornate,maanchequestaassociazionefallisce. NessunVMo1minutocomparativo
eseguito sulnuovoassetto;nonattribuirel'erroreal codice dellasonda.

R38 abilita la giàesistente SBB_DIAG_RADIO_START_REASON (80B massimi) e
aggiunge soltanto lognumerici del risultatoSDK/allocazioni e dei motivi
didisconnessione,connected/GOT_IP. NessunSSID,password,chiave o contenuto
credenziali nei log. Autenticazione,crittografia,eFuse,memorizzazione,radio
frequenze,SDKconfig,protezioni etimeout invariati. NessunVM attivo.
RiferimentoR13con esclusivadiagnosticaprivataPlatform;callbackheapIRAM
contatoconcorpo/letterali/riempimenti nelcap8192,datitemporanei<=4096.
Prima sologli stati di avvio radio,poi ripristino normale e ritorno al
profilotimerfissosolocon radioREADY. È diagnosidelblocco,nonnuovoobiettivo.

R38 pre-load memory review: existing RADIO_START_REASON also enables BLE (40 B) and digital workspace metadata (76 B + 8 B timestamp), in addition to Wi-Fi (76 B): exactly 200 B static delta. Diagnostic bound corrected to 256 B; no stack, capacity or normal profile change. Build failures (missing log source include) and initial 128 B assertion are pre-load only.

### R38 physical radio result — 28 December

SSID confirmed by Mac scan on 2.4 GHz channel 11, RSSI -46 dBm. Using the user-provided private credentials, SDK initialization succeeded (SDK 0, HAL 0), allocation failures 0, minimum DMA free 58,355 bytes. Wi-Fi did not become READY: reasons 2 (AUTH_EXPIRE), 205 (CONNECTION_FAIL), 204 (HANDSHAKE_TIMEOUT); no CONNECTED/GOT_IP marker. This identifies the connection/authentication phase, not a proven bad password or SDK defect. No VM/timer run occurred. Boot 785 unchanged; cleanup passed. R38 is diagnostic only and its production source changes were removed after preserving the patch/overlay. Exact R13 restore queued as owner158 command11. Timer target remains open; no timing correction adopted.

Exact R13 restoration completed and SDK-confirmed, owner158 command11. Command12 physical10s integrity guard PASS: Standby, no VM, radioOFF,16rows free/isolated, crash counter0, archive unchanged. Boot 786.

### R39 — isolate Wi-Fi task priority, before code/build

The user explicitly authorizes diagnosing and fixing Wi-Fi before returning to timer60s, preserving all functions. R38 proves SDK initialization success and authentication/handshake failure, not its root cause. Current selected profile wraps SDK Wi-Fi priority23 to3. Hypothesis: delayed Wi-Fi processing affects association with this AP. Compare the same R38 metadata/profile/credentials with only SBB_EXPERIMENT_WIFI_TASK_PRIORITY=OFF (SDK default23). SDK code/config, authentication, connection timeout, radio buffers, stack, core affinity, watchdog and safety thresholds unchanged. No VM or captures during initial admission. Higher priority can interfere with Safety; observe faults/rows and do not adopt without subsequent tests. Keep normalR13 and R38 images as rollback. This is diagnostic, not yet a production policy change. If it does not connect, restore priority3; if it connects, verify repeatability before a targeted lifecycle solution. All R38 numeric metadata remains temporary200B, selected IRAM8192B cap.

R39 physical: Wi-Fi priority23 still fails with AUTH_EXPIRE/CONNECTION_FAIL, SDK/HAL0 and no failed allocations. Priority change did not solve admission; not selected. Mac scan confirms WPA2-Personal plus WPA3 transition. One comparison with the earlier password explicitly supplied by the user for this exactSSID is queued, privately stored; no guessing or password-generation. No VM/timer run.

R39 credential isolation: same priority23 firmware and exact2.4SSID, changing only to the earlier user-provided credential succeeded: CONNECTED at59019ms and GOT_IP60038ms, Wi-Fi/BLE READY; cleanup passed. Latest credential had repeatedly failed. Current private credential file updated to the successful user-provided credential; no secrets in repository/logs. Priority23 not selected; restore exactR13/priority3 queued16, then repeat radio admission and normal60s on new network before timer attribution. No firmware authentication or safety changes.

R39 closure: exact normalR13/priority3 SDK-confirmed owner158/16, radio admission17 PASS7.35s with bothREADY and cleanup. No firmware correction required. Normal60s fresh new-network reference running18; no host build during measurement.

Fresh normal R13 new-network reference owner158/18: 60,000,278µs MCU window,41,657samples, mean6.996831µs/max32µs,376over10µs(0.9026%),zeroearly/over80/over100/over1000, compute42,607.95loops/s. Cleanup and immutable boot/crash/archive checks passed. CPU aggregate mean 88.30188679245283%, not per-core or idle load. Target max<10 not reached. R37c reuses the already audited R37b image, no new source/build, to measure real cache-off guard overlap; no timing correction before attribution.

### R37c result and R40 plan — clock-read history, before code

R37c: physical60s,38,351 samples,mean8.491382µs,max33µs,610over10,42over20,zeroearly/missed/VMread-missing. Frozen540-word report valid. No legacy flash guard interval occurred while observing the fixture: these guard pauses do not explain this window's peaks. This does not exclude instruction/data cache misses or other IPC/interrupt paths. Temporary instrumentation changes execution cost; do not treat its mean as normalR13 performance.

R40 records the12 clock reads immediately preceding the VM time_now read for each of the4 largest samples. Reuse R36 unchanged SDK clock algorithm/Runtime-only caller probes; replace first8+top8 report with top4+12 histories, removing R37 guard observer. This is diagnostic only: all VM samples/counts retained, only diagnostic detail selection changes. Static metadata must fit4096B; selected IRAM including full code/literals/fills<=8192B; collector frame<=256B, ISR added frame<=64B and allocated stacks unchanged. Use the same previously documented temporary R30c debug/fast code layout solely for probe budget, not as a selected correction. SDK, time returned, protection and services unchanged.

History identifies whether large delay appears inside a clock invocation or between successive invocations. It alone cannot name the interrupt or prove a cache miss. Check sequence continuity and matching time values, preserve invalid/missing records, then use measured gap location to choose the next causal probe/correction. Keep exact normalR13 as rollback. Physical60s, same package and both radiosREADY; no build during measurement. No functional policy change is justified by R37c alone.

### R40 evidence and R41 plan — identify clock callers before correction

R40 complete60s:38672samples,mean8.520014µs,max42µs,737over10/64over20,zeroearly/missed/VMmissing. All4 retained maxima have complete12-read sequence history. In42/36/37µs maxima, reads at−150/−145/−196µs are followed by reads at+21/+16/0µs respectively; ACK then returns+34/+28/+28. These establish long intervals crossing the deadline before ACK, not the name/cause of those intervals. In41µs maximum, an ACK clock invocation spans33.329µs while its SDK counter body is0.658µs; raw counter value+7 is followed by a later call at+35. Thus this sample includes delay outside the instrumented counter body but inside the outer clock bracket. Do not equate this evidence to a proven interrupt/cache cause.

R41 adds one32bit return-site field to each existing clock record. The Runtime-only hal_time_us wrapper stores __builtin_return_address(0), after its original SDK call; direct counter calls without this outer wrapper keep0. Existing report top4+12 histories unchanged in scope,604->660words. Planned total metadata4072B<=4096, selected IRAM<=8192 including added instructions/literals/fills; collector<=256B and ISR32B limit64 unchanged. SDK, clock values, services, priorities, thresholds and stack allocations unchanged. Normalize/decode Xtensa return addresses against this exact ELF; a caller identifies an interval endpoint, not automatically the code active throughout the gap. This is diagnostic only. Physical60s, same fixture; no adoption/correction before attribution. Rollback exactnormalR13.

R41 pre-load audit PASS: actual static delta4088B (alignment included), selected IRAM7671/8192B; collector frame176B, SDK wrapper32B, hal_time_us32B; SDKconfig unchanged. The actual byte count supersedes the4072B estimate, still inside4096B diagnostic cap.

### R41 result and R42 plan — subdivide the measured service/publish intervals

R41:38859samples,mean8.593170µs,max50µs,672over10,74over20,zeroearly/missed/VMmissing. All4 histories complete. ExactELF caller resolution identifies two long intervals from scheduler_round end to meter_round line188 (after capture/recorder/frequency):−142->+27 and−137->+23µs. This interval also contains Registry handoff, I/O and checks: not proof meter alone is responsible. Another retained maximum spans internal_bus_try_publish_prepared timestamp−184 to fragment end+1µs. Fourth maximum is after ACK, including a direct SDK clock read; not explained by the first interval. Retain all these distinct observations.

R42 adds temporary timestamp markers immediately before/after Registry handoff, I/O, Meter, its capture/recorder/frequency substeps, and prepared-publish lock/scan/commit. Runtime-only helper checks the existing probe owner, labels only its own clock record and restores prior scope. No added persistent state/queues/heap, no reordered or omitted service and no lock moved. A timestamp inside the publish mutex adds diagnostic overhead only; no such marker will be adopted as a production change. Full helper text/literals/fills counted in8192B; metadata remains<=4096B; frames checked. Same60s fixture, normal source/image checkpoint retained. This distinguishes which interval contains a peak; an interval can still include IRQ/cache interference, so do not equate elapsed time to pure function CPU cost. No functional correction until this evidence is read.

### R42 result and R43 targeted correction plan — Meter boundaries

R42 physical60s:38029samples,mean8.613690,max45,817over10,97over20,zeroearly/missed/VMmissing; all4 histories complete. Three retained maxima enter Meter at−56/−67/−63µs. Its capture,recorder,frequency steps run consecutively, with no scheduler checkpoint between them; their measured intervals are roughly13–17,28–36 and14–17µs in these histories (elapsed time, includes interference/observer cost). ACK occurs only at+37/+25/+26 and VM at+45/+34/+34. This establishes that batching these steps permits a pending alarm to wait through subsequent steps. It does not prove each function's pure CPU duration. Fourth maximum39 occurs after ACK and remains separate.

R43 changes only the Runtime scheduling boundaries of Meter. Reuse its existing capture/recorder/frequency round functions, expose their Runtime-only declarations, extract the existing streams tail as meter_round_streams(), and keep meter_round() as the same ordered aggregate for compatibility. Entry under defaultOFF SBB_EXPERIMENT_METER_DEADLINE_STEPS calls capture,recorder,frequency,streams in original order exactly once, with the existing Runtime checkpoint between steps only when hal_deadline_pending(). No service is omitted, no sample frequency/capacity/order within a step is changed, and all current safety/command/stop/admission checks run inside that existing checkpoint. No cross-core access, callback retention, new queue/task/lock or static allocation. Planned staticRAM0B, additional stack<=64B checked against the exact ELF, selectedIRAM<=8192B.

Ownership contract: Entry is sole Runtime owner. Each Meter step returns with no module lock retained; no pointer/local state is carried between steps. A resumed VM may start/stop/cancel Meter operations between steps, as at existing Runtime service boundaries; following steps inspect current state. VM services never call these round functions recursively. Wire/ISA/persistence unchanged. Keep both aggregate entry and current defaultOFF profile compatible. Boundaries during streams themselves are not changed in this first correction.

First remove all R42 probes and restore normalR13 source; preserve overlays/patches. Build a normal candidate with only the newflagON, SDK/debug/protections unchanged, then physical60s on identical package and two radiosREADY, compare mean/max/count>10/CPU/compute/early/crash. Keep only a verified benefit without regressions. If useful, test active capture/recorder/continuous measurement/cancellation before any adoption. If it does not help or degrades resources, restore exactR13 source/image. The separate postACK delay is not claimed solved by this change.

R43 pre-load audit PASS: staticRAMdelta0B, selectedIRAM8027/8192B identical to normalR13. contextRuntime48B frame unchanged; capture1120B/recorder256B/frequency48B frames unchanged; streams split max64B plus32B trampoline (at most32B extra on that route, within64B budget), capture no longer nested under the old64B aggregate. No task stack allocation changed. Candidate b023659c… queued31.

### R43 result and R44 smaller boundary correction — before code

R43 normal60s:41321samples,mean6.987948µs,max41µs,308over10,6over20,1over40,zeroearly/crash/cleanupfailure; aggregateCPU88.7778% vs88.3019% freshreference, compute41916.36/s vs42607.95/s (-1.62%). Fewer>10 but worse maximum and resource/useful-work observations: do not adopt. No guarantee that the one41µs event is caused by the new boundaries; reject on the observed combined result, not an invented attribution.

R44 reduces added checks from3 to1 after the complete capture step. Restore normal source first. Extract the remainder of the original meter_round (recorder,frequency,streams) as meter_round_after_capture(), keeping original aggregate meter_round as capture then remainder. Entry under defaultOFF SBB_EXPERIMENT_METER_CAPTURE_BOUNDARY executes capture, one existing checkpoint only if pending, then the whole remainder; the original checkpoint after Meter remains. Only capture and remainder exposed as Runtime-only phases; other private step APIs remain private. All steps exactly once and original order; no samples/frequencies/thresholds/locks/task ownership altered. No references or locks carried across boundary, following phase reads current state after any VM start/stop/cancel, as documented for R43. No callback or concurrency. StaticRAM0B, selectedIRAM<=8192B; allocated stacks unchanged, added chain<=64B checked.

This targets the measured batched wait with less scheduling overhead than R43; it does not claim the separate postACK peak solved. Physical normal60s same fixture/radios, compare mean/max/count/CPU/compute and integrity; no adoption without net benefit and pertinent active-Meter checks. Revert to exact normalR13 on negative result. Useful-work admission remains only a future alternative, not implemented in R44.

Causal limit for R42–R44: marker clocks prove that the absolute deadline is crossed within the Meter batch. They do not record when the IRQ pending flag became set. Thus batching is a measured interval and a scheduling opportunity, not yet proof that the hardware interrupt had already signaled at each substep. R43/R44 are controlled interventions on that opportunity, not claims that all peaks have one cause. If the boundary does not improve the combined result, inspect actual pending/IRQ timing before further changes.

R44 pre-load audit PASS: staticRAM0B, selectedIRAM8027/8192B; contextRuntime48B frame unchanged, capture1120B/recorder256B/frequency48B unchanged; remainder64B plus32B trampoline, within64B added-chain budget. SDKconfig unchanged. Image477b72fd… SDK-confirmed, physical60s command34 in progress. No source/candidate adoption yet.

### R44 result and R45 required causal measurement — before code

R44 normal60s:41178samples,mean6.991403,max33,341over10,zeroearly/crash/cleanupfailure; aggregateCPU88.9259% vs88.3019%, compute41692.19/s vs42607.95/s (-2.15%). Not adopted. Both Meter boundary variants leave the strict goal open and worsen observed resources/useful work, so restore all normal source before continuing. No active-Meter functional qualification is claimed for rejected variants.

R45 returns to diagnosticR42 source only and adds GPTimer callback CCOUNT at its entry, plus per-clock-record latestIRQ CCOUNT and a pending snapshot after the counter read. These distinguish a deadline crossing while an IRQ is already pending from a hardware/ISR arrival which itself is late. No scheduling or IRQ priority/mask changes. Existing timer callback still signals/yields once, no extra callbacks, queues, task, heap, protocol or safety changes. Added ISR instructions/frame counted fully in existingIRAM8192B; metadata<=4096B by retaining10preceding reads instead of12, allVM histogram samples unchanged. Snapshot races get explicit invalid bits, never filtered from VM timing. SDK counter algorithm/return64bit unchanged. Temporary R30c layout only for diagnosis as before.

New records have12words: existing11 plus irqCycles. scope bit31 means pending sampled after counter body,bit30 means IRQ snapshot changed across the pending read; low30bits retain original phase. Collector compares masked scope. Actual IRQ-to-deadline bounds use the counter body CCOUNT bracket and integer clock quantization (not an exact cross-clock timestamp); reject inconsistent/raced metadata for attribution while preserving it. report4max+10history=620words, version28. Physical60s identical fixture/radios; no functional correction until entry timing is established. ExactnormalR13 remains rollback. Stack allocations, frequencies, thresholds and all services unchanged.

R45 pre-load audit PASS: static4056/4096B, selectedIRAM7794/8192B; callback32B frame unchanged, counterwrapper48B<=64, collector192B<=256, hal_time_us/helper32B; SDKconfig unchanged. Only pending/entry diagnostics, IRQpriority remains1. Image d362f47a… queued35.

### R45 result and R46 placement intervention — before code

R45 diagnostic60s:37931samples,mean8.978883,max44,870over10,115over20,zeroearly/missed/VMmissing. All4 retained maxima44/43/42/41 have complete10-read histories and no IRQ snapshot race. Last GPTimer entry bounds cluster approximately−66..−61µs relative due; pending is already true in all retained Meter substep records and remains true through Meter return at+26..+33. Thus these specific events have timely prealert and delayed service of pending alarm within the batch; not late GPTimer entry. No evidence here justifies raising interrupt priority. Separate postACK events observed earlier remain distinct, not excluded by this selection.

R46 restores all normalR13 source and moves only the complete existing meter_frequency_round function plus literals/padding from Flash to IRAM, under defaultOFF SBB_EXPERIMENT_FREQUENCY_ROUND_IRAM. Same function body, active/inactive checks, calls, state and order; no new API, branch/poll, task, queue or allocation. The fixed VM fixture does not start a frequency measurement; this function's inactive path is a state check and return, yet R42/R45 enclosing markers span roughly14–19µs. Hypothesis (not proved): fetching this small cold path/caller contributes to elapsed delay. A placement-only A/B tests that hypothesis; elapsed markers alone are not pure CPU cost and do not prove cache misses. Existing Meter-round guard tests R18b covered runtime-idle predicates, not meter_frequency_round itself.

Count full new body/literals/fills inside8192B. Planned additionalIRAM roughly100B within remaining165B; no ordinary staticDRAM/buffer/stack allocation change, exact placement/frame audited. SDK config, priorities, clock, protections, function capacities/frequencies unchanged. Physical normal60s same package/two radiosREADY and freshR13 reference. Reject regressions or no verified net benefit; keep old normal image. This is not a hard guarantee for all loads nor a claim all peaks are one source. If negative, revert; no repeated wider IRAM moves without attribution.

R46 normal60s:41518samples,mean6.999326µs,max28µs,376over10,zeroearly/crash/cleanupfailure; aggregateCPU89.1887%,compute41783.92/s. Max improves vs freshR13(32),resources/work look worse vs its earlier88.3019%/42607.95. Do not select or claim causal CPU regression yet: run exactR13 A2 control after this sequence to check repeatability/drift. Same image4b29,package/network/radios/startup/no-filter; one60s control is justified by resource uncertainty. Current R46 source changes preserved, removed from production pending decision. IRQ/pending cause records remain historical diagnostics, not normal performance.

R13 A2 control:41631samples,mean7.000456µs,max40µs,366over10,zeroearly/crash/cleanupfailure; maximum at24,335µs from MCU start, retained (no startup filtering). AggregateCPU88.6604%,compute42559.52/s vsA1 88.3019%/42607.95/s. Some CPU sampling variability exists, while useful-work controls agree within0.12%. R46 compute41783.92/s is ~1.82% belowA2 and CPU89.1887% above it; smaller observed max28 alone is insufficient. **R46 not adopted**. ExactnormalR13 currently restored/verified and source clean (user .dsdl inputs preserved). No new temporal correction selected. Next diagnostic should identify the exact direct-SDK-clock caller in postACK events before kernel/priority changes; map/source reference alone is not proof.

### R47 causal plan — identify direct SDK clock origin, before code

R41/R42 show a retained postACK maximum containing a direct SDK clock read (no hal_time_us caller) between r2_run entry and VM time_now. ELF cross-reference includes FreeRTOS tasks.c as a direct esp_timer_get_time caller; source vTaskSwitchContext uses it for runtime statistics. This is a hypothesis of origin, not attribution yet. Other direct SDK callers exist, so no change to kernel guards/priorities/statistics based only on the map.

R47 reuses R41 diagnostic layout/history and wraps esp_timer_get_time only to fill the existing caller bracket/return-site fields, preserving its original int64 return and one call. The existing HAL wrapper then overwrites those fields for HAL calls, while formerly direct calls retain their actual return site. No new data fields; static<=4096B. Owner predicate remains the same Runtime TCB/core1/non-ISR-nesting condition; a kernel call can satisfy that predicate during task selection, so report exact call sites rather than call all records user VM work. Prefix and existing counter wrapper must each<=32B frame, total added nested frames<=64B including ISR false-owner path; do not load if that bound fails. Full new wrapper text/literals/fills in8192B. No new observer task/heap, no SDK source/config/priority/guard/timevalue change, no altered interrupts. NormalR13 retained; same60s fixture, no host build during measurement. This is attribution only, not a normal candidate.

### R47b pre-load refinement — unique completion and direct-call coverage

R47 preliminary built but never loaded. Inspection identifies a diagnostic pairing risk: a nested kernel clock read can advance the shared ring between an SDK return and the outer HAL metadata write. Merely assigning metadata to cursor−1 is not sufficient proof of caller association under nested reads. Prior SDK-body timestamps/counter values and normal uninstrumented timing remain valid; outer-caller attribution needs this refinement. R45 pending/IRQ fields are recorded at each counter body independently, and its retained phase histories show no duplicate-marker ambiguity, but do not extrapolate whole HAL call attribution from those fields.

R47b uses one observer for actual SDK direct calls and a separate native HAL clock entry which calls the original SDK provider without reentering the direct observer. Both keep the int64 value unchanged. After the SDK returns, a common completion helper finds its unclaimed ring record by returned microseconds modulo32 and zero caller metadata, rather than cursor−1. Nested completed calls are already claimed and skipped. A per-record sequence check flags overwrites/races; missing/invalid counts remain explicit. The bounded60s window/ring is far shorter than2^32µs, with watchdogs unchanged. No IRQ disabling or locks added.

Existing report data reused:4 direct SDK return sites in header13..16, counts18/19/21/22, overflow24, HAL count25, completion26, metadata-race27, missing17. Scope bit31 marks genuine direct SDK calls,bit30 invalid metadata; low30bits retain original phases. Capture slots0/1 retain global top2; slots2/3 retain top2 with a direct SDK read after due (class flag4), so that the known postACK class is not hidden by larger Meter peaks. All VM histogram samples remain; no startup filtering. SDK/HAL timevalues unchanged; no source/priority/guard change in the kernel.

Data remains<=4096B, full IRAM<=8192B. Direct/HAL observer entries, completion helper and site helper must each<=32B frame; during SDK call the only new nested frame is the existing32B counter wrapper, and after return only one leaf metadata helper is active. Thus extra nested frames<=64B including any kernel/ISR-context clock call; reject load if audit fails. All helpers and literals counted inIRAM, no heap/task/queue. R47b replaces R47 before any hardware test; physical60s same fixture and actual addresses decoded on exactELF.

### R47c final pre-load integrity refinement — reentrant reservation

R47/R47b have not been loaded. Further source inspection shows the old ring writer's non-reentrancy assumption must also be guarded if a kernel runtime-stat clock call runs with the Runtime TCB and nesting0: its entry can interrupt another observer before cursor increment. Old SDK data/ring caller exclusions are not sufficient under that possible nested case. Normal uninstrumented VM histogram results remain independent and valid. Prior diagnostic records remain preserved with this limit; do not treat them as universal proof excluding clock/interrupt paths. R45 retained phase/pending observations have no visible duplicate-marker ambiguity, but a reentrancy-safe observer is required before stronger kernel/priority conclusions.

R47c reserves each record index atomically BEFORE the SDK counter snapshot, completes sequence last, and uses a fixed cursor snapshot for bounded collection. SDK xt_utils_compare_and_set S32C1I primitive is inlined on audited aligned internalDRAM only; XCHAL_HAVE_S32C1I must be true. No IRQ mask, software lock, SDK fallback, heap or task. Atomic metadata/header counters and site registration also use that primitive to preserve nested observations. Sequence represents reservation order; nested counter bodies can overlap, so decoders must not assume chronological order or convert a negative gap to a large unsigned delay.

This supersedes unflashed R47b only, same32record ring/660word report/static<=4096. Complete helper still matches the returned modulo32 microsecond value against an unclaimed record; sequence changes flag metadata invalid. Direct-class slots explicitly carry the selected direct clock record in the second clock block (called ack in the generic decoder), while overall slots retain the actual ACK block. Direct record may have a later reservation sequence than the outer VM read during nested execution; it remains retained separately. Full helper/frame/IRAM audit before load, added simultaneous ISR frames<=64; no resource-cap redefinition. Clock provider, return value, SDK validity/consistency loops, callbacks, scheduling, services and protections unchanged. This is diagnostic integrity work, not a firmware timing correction.

R47c pre-load audit PASS: IRAM8117/8192B; metadata4088/4096B; all four observer/metadata entry helpers32B and counter wrapper32B, so simultaneous added frames<=64; collector208B<=256. CAS addresses audited aligned internalDRAM: cursor3fca90f0, ring3fca90f4, report3fca9674. SDKconfig unchanged. Image254c061b… queued42, R47/R47b never loaded.

### R47c result and R48 task-selection observation — before code

R47c physical60s:38108samples,mean9.907080µs,max37µs (observer cost, not normal performance),4660over10,61over20,zeroearly/missed/VMmissing. Exactly2,390,794counter reads/completions:2,390,509HAL calls plus285directSDK calls, all direct return sites resolve to vTaskSwitchContext tasks.c:3674. Missing/races/site-overflow0. Two direct-class maxima36µs show ACK at0/+1, a kernel statistics clock at+9/+10, nextHAL clock+33,VM+36. That establishes passage through kernel task selection, not pure cost of the kernel or whether another task ran. A separate global37µs maximum still traverses maintenance beforeACK. All phases retained; no normal correction adopted.

R48 observes the SDK stack-watchpoint setter called after task selection in vTaskSwitchContext (port.c:575..587). Preserve the original esp_cpu_set_watchpoint call exactly once, same number/address/size/trigger and return error, never clear/skip/relax the guard. Observe only Core1, native-enabled, reserved last watchpoint,32B,STORE. At that point pxCurrentTCBs[1] identifies the selected task. Record CCOUNT before/after,TCB,error,sequence in an atomic-reserved8entry internal ring. This distinguishes selection of another task from reselection of Runtime without wrapping the entire kernel function and nesting more observer frames.

Reuse R47c reentrant clock observer, remove its already-established unique-site registry to fund IRAM. Full direct caller remains in captured records; direct call count is derived from completed−HAL with coverage checked against all counter reads. Reduce preceding clock history12->10 and add first/last task-selection snapshots in the200µs before VM counter-end to each peak; encode count in flags. Histograms unchanged, slots0/1 overall and2/3 direct-after-due remain. report612words,version32. Runtime/tcpip("tiT")/TmrSvc/ipc1 handles read only after observation disables for offline identity. Unknown handles remain unknown; no dereference of stale task pointers.

Static<=4096B, fullIRAM<=8192B; added observer frames<=64 simultaneous. New setter wrapper<=32B, original setter has no timer/log calls; SDK-clock+counter observers32+32 elsewhere. No new task/queue/heap, no SDK source/config/priority/affinity change, no altered watchpoint/guard or interrupt masks. Same60s fixture; reject unqualified metadata. R13 exact image remains rollback. Only after actual selected-task identity is known propose a scheduling/affinity change; unbound TCPIP18 and timer-daemon1 are possibilities from config, not yet measured culprits.


### R48b — observe the actual task switch (2026-12-28)

R48 compiled but was NOT loaded: the selected stack-watchpoint setter is absent because CONFIG_FREERTOS_WATCHPOINT_END_OF_STACK is disabled in the unchanged baseline SDK configuration. No protection was disabled by this experiment. R48 does not produce physical evidence.

R48b instead wraps vTaskSwitchContext, calls the original exactly once, and records the selected Core 1 TCB and elapsed cycle bracket after the original returns. All scheduler decisions, locks, SDK checks and task priorities remain unchanged. The direct esp_timer_get_time wrapper is removed for this diagnostic to avoid three nested observer frames. HAL clock observation remains, and raw SDK counter reads remain recorded without a completion claim. The five-word selection record stores begin/end, selected TCB, previous TCB and sequence. A task change or reselection is determined from those pointer identities, never inferred from duration alone. The ring/report remain bounded; full selected code/literals/fills must remain <=8192 bytes and gross temporary metadata <=4096 bytes. No flash until compiled frames and linkage are audited. This is diagnostic only and will not be adopted as the normal firmware.


### R48b physical result and R48c targeted capture

R48b: 37,631 samples in60s, diagnostic mean9.922989 us/max47 us, zero early/missed/VM-missing. All2,368,191 HAL calls have matching completions; no completion race/missing. The ring records579 task-switch calls. Neither global top-two sample (47,36 us) includes a completed task switch in the preceding200 us. This does not invalidate R47c's separate36-us task-selection samples; the global maxima and the task-selection class are distinct.

R48c changes ONLY which diagnostic samples are retained: slots0/1 still global top-two, slots2/3 highest samples with a completed task switch between the due time and VM clock read. The existing bounded8-entry task ring is used; ACK evidence remains unmodified rather than replaced by the old direct-clock class. Report version33 separates these semantics. Code/data/SDK/frames remain subject to the same caps. No firmware correction is selected from R48b.


### R48c measured cause and R49 targeted experiment

R48c report33: 37,566samples, diagnostic mean9.948118us, max52us; zero early/missed/VM-missing. All2,319,862 HAL calls have matching completions, no race/missing. The516 task-switch records distinguish the retained classes. Global maxima52/40us have no completed task switch in their preceding200us. Separate21/19us samples switch Runtime -> Tmr Svc before due, then Tmr Svc -> Runtime after due; selected pointers match the post-window SDK task handle lookup. Original scheduler-call brackets are about4.6–5.1us each, with timer-daemon execution and IRQ return between them. This establishes timer-daemon competition for this observed class; it does not explain the global maxima.

R49 plan: move only the existing FreeRTOS timer daemon from unbound affinity to Core0 using standard SDK configuration. Keep priority1, queue length, stack, timer callbacks, clock/tick, all guards, buffers and application services unchanged. No task is removed or throttled. Restore normal R13 application source with all temporary observers OFF. SDK delta must be limited to FREERTOS_TIMER_TASK_NO_AFFINITY, FREERTOS_TIMER_TASK_AFFINITY_CPU0 and derived FREERTOS_TIMER_SERVICE_TASK_CORE_AFFINITY. No wire/API/persistent-format change. Under the user's explicit standing timing/architecture authorization, compare one60s physical screen with both radios READY, same package/startup inclusion and aggregate CPU/useful-work accounting. No final adoption solely from a smaller maximum: reject CPU/useful-work regressions, faults, cleanup failure or timer daemon liveness issues; further radio data/ADC checks required before consolidation if retained. Risks: Core0 competition may delay low-priority daemon callbacks; affinity changes shift rather than remove work. Rollback: exact R13 SHA4b29fd9b49f07445c54bbfd2c90a7ba2e208fd7d73842bc86b1991bf4eaffd3f plus original SDK config. Remaining pre-ACK service class remains separate.


### R49 physical screen and R50 bounded capture idle-prefix

R49 normal60s:41,628samples, mean6.991856us, max27us,324>10us, zeroearly/crash/cleanupfault. Usefulwork42,565.488loops/s and aggregateCPU88.648148%, essentially unchanged fromA2(42,559.520/s,88.660377%). Encouraging smaller observed tail, not a proven worst-case bound or full callback qualification. Timer daemon Core0 remains an experiment pending consolidation.

R50 plan: retain R49 SDK affinity for a single-factor incremental comparison. Reuse the previously audited R32 capture idle-prefix experiment: the Runtime-only state remains canonical; return early only when job.state==IDLE, no reservation and atomic claimed==0. Submit claims before enqueue, so queued/new work retains the original state-machine path and wake delivery. Move ONLY this46-byte prefix(+12literal/+2fill,60B total) to IRAM; unchanged active body remains in Flash. No buffer/rate/stack/capacity changes or additional staticRAM. Expected selected IRAM8087<=8192. Root options defaultOFF, module definitions scoped to Meter. Current R42/R45 evidence places some late ACKs across the capture/recorder/frequency composite; this test targets capture idle admission, not a claim that capture alone caused every maximum. Previous R32 useful-work benefit merits a fresh test on the current network and after identified timer-daemon interference. Preserve all startup/trial samples. One60s comparison, exact SDKdelta same asR49, macrodelta only the two capture flags. Require no CPU/mean/useful-work regression; preserve rollbackR49 and exactR13. User standing timing/architecture authorization applies; no new API/wire changes.

R50 active-stack audit: canonical capture body frame1120B retained byte-for-byte in its entry instruction; new prefix32B adds32B on active calls, no allocated stack changed. Idle path uses only32B. Report preserves ELF entry bytes and objdump mapping caveat; no larger memory allowance claimed.


### R50 physical benefit and R51 recorder idle-prefix plan

R50 normal60s:42,855samples, mean6.984506us, max23us,320>10us, zeroearly/crash/cleanupfault. Usefulwork44,040.790loops/s (+3.47%vsR49) and aggregateCPU88.037037% (R49:88.648148%). Both radios READY, same package/startup inclusion; no claim of all-function qualification or maximum bound.

R51 single-factor incremental plan: apply the same placement principle to the recorder's existing idle predicate. Keep its exact six-part predicate in one always-inline internal helper, also used by the existing public idle query. In the experimental build a small IRAM prefix returns only when that canonical predicate is true, otherwise invokes the original recorder body in Flash. The body retains !lock handling and every active/download/reply/stop/command path; the duplicate old guard is disabled only when the prefix already evaluates that exact guard. commandClaimed is atomic and published before enqueue, so new requests retain wake/pending ownership and cannot be dropped. No task/queue/buffer/rate/format changes, no addedstaticRAM, atmost32B activecall frame overhead to audit. New option defaultOFF, requires existing RecorderIdleGuard andRuntimeR2, no public API changes. Full IRAM code+literals+fills<=8192 remains hard limit; if it does not fit, do NOT load. R42 observed recorder elapsed spans28–36us inside composite late-ACK windows, including observer/IRQs; this is a targeted idle-path hypothesis, not proof of exclusive recorder CPU cost. Keep R49 affinity and R50capture unchanged. One physical60s, compare mean/max/count/aggregateCPU/usefulwork; retain no regression. Rollback R50 and exactR13 available. User's explicit standing timing/architecture authorization applies.


### R51 physical result and R52 bounded service boundary

R51 normal60s:43,427samples, mean6.991687us, max34us,388>10us, zeroearly/crash/cleanupfault. Usefulwork44,882.861loops/s (+1.91%vsR50), aggregateCPU87.943396%; resources improve but the timing tail does NOT improve overR50max23. Do not select R51 alone as a tail correction. Complete selectedIRAM8187B; recorder idle prefix adds100B/code+literals/fill, staticRAM0; active256B body frame retained plus32B prefix.

R52 plan: retain R51 source only as the current experimental base, add the previously reviewed R44 Runtime-only service boundary after capture. R45 proved alarm pending while Meter still executing; R48c identified timer-daemon interference as separate, now isolated byR49. With R50/R51 prefixes hot, test whether serving an alarm immediately after capture prevents entering the remaining maintenance after an intervening early IRQ. Entry runs capture once, checks the existing atomic pending flag, serves the existing bounded VM checkpoint only when pending, then runs the full Recorder/Frequency/streams remainder once. The existing final checkpoint remains. No service is skipped, postponed across rounds or run under a retained lock; remainder reads current state after any intervening VM start/stop/cancel. The original aggregate API remains available and equivalent when this option isOFF. No extra queue/state/staticRAM, no frequency/capacity/timeouts/SDK changes; optiondefaultOFF. New internal public Meter split is documented in its header; no wire/persistence changes. User explicit standing timing/architecture authorization applies. One physical60s, compare with normalR50/R51 and selectedR13; no final adoption from timing alone, reject material CPU/mean/usefulwork regressions. FullIRAM<=8192, audit beforeload. RollbackR50/exactR13.


### R52 result and exact R50 return

R52 normal60s:43,021samples, mean6.996490us, max25us,358>10us, zeroearly/crash/cleanupfault. Usefulwork44,304.431loops/s, aggregateCPU87.943396%. Better observed maximum thanR51, but neither lower mean nor maximum thanR50; no demonstrated timing reason to retain the added service split. R51/R52 source archived, not selected. ExactR50image8e424fba229b526e4d153e9888ba1777cbd89115f29f4c5ce41367df3726104d is reinstalled without rebuilding; repeat the same60s to assess repeatability. Source restored toR50captureprefix only; recorder and Meterboundary code removed from active tree, preserving evidence. R49timer-daemon affinity remains part of this experimental artifact, not production-default admission. No qualification/tag closure claimed; strict<10us goal remainsopen.

ExactR50return physical60s:42,832samples, mean6.984474us, max17us,295>10, zeroearly/crash/cleanupfault. Work43,990.369/s,aggregateCPU88.169811%. CombinedR50two windows:85687samples,mean6.984490us,max23us,615>10. HardwareR50clean/stopped. Strictgoal remainsopen; no production promotion. Current guide: tools/TIMER_RESUME_2026-12-28.md.


### R53 — focused Core1 full-tick observer on actual R50

User reprioritizes timer peaks strictly<10us first, then mean toward<5us. FLOW-REC-01 remains a separate unimplemented plan awaiting confirmation. Read-only owner158command62 confirms UID30962499065124, sameboot805, noVM, radiosOFF, all16rows isolated. Prior exactR50image/receipt remains the baseline.

Plan before code: reuse the already reviewed R33 full Core1 SysTick C-handler observation on the actual R50 source and timer-daemonCore0 SDKconfig, keeping capture idle IRAM prefix. The observer calls the original SysTickIsrHandler exactly once with unchanged args/interrupt allocation flags/core/source; no tick suppression, priority/affinity change, IRQ masking, SDK edits or service removal. It records only cycle brackets and an8-entry single-writer ISR ring. To fund the extra60B R50prefix within8192B full selectedIRAM, always record the tiny tick ring in this temporary diagnostic (no enable branch). Do NOT clear its cursor/ring while IRQ runs: static startup init only; resetting the MCU scoring/report state does not touch the live ring. A memory barrier precedes publishing its cursor. This removes a reset race without adding an IRQ mask. Ring8 covers8ms; all missing/racy samples remain counted, flags explicit.

Original VM hal_time_us is called exactly once and bracketed by CCOUNT; no provider substitution. Collector observes the unchanged fixed package AFTER the measured time_now endpoint. Native report version34 distinguishes the semantics from oldR33v18. Use clock bracket and1us quantization bounds: due lies in[clockBefore-(extra+1)*240, clockAfter-extra*240]. Tick overlap classification is NONE/POSSIBLE/GUARANTEED, not an unjustified midpoint assertion. Report aggregate guaranteed overlap separately; first16>10 plus top16 preserve actual raw spans/flags. Tick C-body brackets exclude assembly entry/return/context-switch tails; near-tick evidence is not proof of exclusive tick CPU cost. No-cache conclusions from absent overlap. All startup/trial samples retained.

Bounds unchanged: selected code+literals+preceding fills<=8192B, temporary data gross<=4096B, collector frame<=256B, observer addedframe<=64B. SDKdelta only R50daemon affinity; macrodelta only NativeTimerPhase beyond exactR50. No hardware upload until layout/frame and original-handler callsite audits. One60s physical screen with both radiosREADY and identical package; do not compare diagnostic throughput/mean as a normal optimization. If most residuals overlap tick, next attribute the tick span/SDKlock region before a targeted correction; if not, instrument the specific checkpoint/ACK/VM subinterval. Do not retain diagnostic as production. ExactR50rollback preserved.


### R53 result and R54 handoff/ACK/wake attribution

R53physical60s:38,310samples, mean7.014304us,max32us,371>10, zeroearly/missedclockmatches38,310. UniqueCore1tickregistration source58. 251valid late samples have GUARANTEED full-tick C-body overlap,257nearTick;290metadataflags include258cursorchanges and32wideclockbrackets, timingsallretained. MaxTickCspan1674cycles=6.975us. All10samples>20us have no guaranteed/near tick; retained maxima32/27/27/25 have last tick hundreds ofus earlier. Tick contributes one observed class, cannot explain the largest class. Assembly/otherIRQs/cache remain unmeasured; absence of C-body overlap does not exclude them universally.

R54plan: remove fullTickIRQ observer and replace with three minimal CCOUNT marks in the existing IRAM handoff entry, HAL ack after pending clear and wake_waits return. Each carries the Runtime-only wait sequence, advanced in PT0sleep_until (Flash code). Capture live marks in a Flash helper AFTER the original VM time_now read, so later maintenance cannot overwrite the evidence; VMclock is calledonce unchanged, original bracket/1usquantization retained. Record Entry-only currentservice phase, excluding checkpointmarker13; add four Flash Meter phases201..204 before unchanged capture/recorder/frequency/stream bodies. Scheduler phase macros remainno-op, avoiding unintended hot-path instrumentation. No IRQhooks/masks, priority, capacity/frequency/SDK change. NativeReportversion35,538words, first16late+highest16rawrecords, allsamplecounts retained. Stage IDs and ordering mustmatch or beexplicitinvalid. Clockspan>2us is uncertainty, not discarded timing. Full selectedIRAM<=8192, grossdata<=4096, collector<=256B; no load beforeaudit. SameR50SDKaffinity/fixed60s/two radiosREADY, diagnostic only. Locate largest tail beforehandoff/insideack/wake/dispatch before a targeted correction; then return to normal candidate for comparison. Mean target<5 issecondary to peak<10.

R54 gate note: objdump rendered a Flash function entry as data; the first scripted frame audit stopped. A shell command-list mistake nevertheless queued installation66. Exact ELF entry opcodes were then decoded with pyelftools before any VM test: collector80B, snapshot32B, handoff32B, ACK32B, wake80B, svc_time_now32B; data2240B and fullIRAM8192B. All limits passed, no limit raised. This ordering error is preserved; future queue blocks use set-e and explicit proof checks. No functional result is claimed from the failed display audit.


### R54 result and R55 admission localization / observer-cost guard

R54physical60s:38,156samples, mean7.079332/max27us,304>10,0early/missed/metadata-invalid. All38,156clocks AND wait/stageIDs match;0sequence/order errors. Three>20: max27phaseScheduler handoff entry+18.92..20.95us, ACK+19.96..21.99, ACK→wake1.95us, wake→VM4.06..5.09us; max25Registry handoff+16.90..18.93; max21Scheduler+12.93..14.97. Their large delay exists before handoff, not in postACKdispatch. Separate17us sample has handoff−40us, ACKnear0, wake→VM14.38..15.26: distinct postwakeclass. No exclusive Registry/Scheduler CPU/cache claim from servicephase alone.

R55plan: retain exactR50+diagnostic config, relocate four sequence-bound CCOUNT marks to Entry deadline_checkpoint start (Flash), scheduler_executor_checkpoint entry, after drain_commands and handoff entry after admission. Remove R54ACK/wake marks; no IRQobserver. Keep original VMclock and post-endpoint snapshot helper. Explicitly bracket each NativePoll CALL in its Flash caller, not only callee body: save last completed begin/end in the VM snapshot. This detects observer lookup/cache/call/collection delay instead of mistaking diagnostic overhead for production cost. Entry's own cold fetch before firstmark remains outside its bracket, and any intervals include IRQs; no false exclusivity. Phase IDs retained. Nativev36report666words (first16late+highest16), grossdata<=4096, fullselectedIRAM<=8192, collector<=256B; no unchanged helper excluded. Samephysical60s with startup/two radiosREADY. Require exactIDs/order, preserve alltimings with flags. If delay falls in the observer, fix measurement, not production; otherwise target proven admission subinterval. No threshold/clock/priorities/capacity changes. Standing user timing authorization applies.


### R55 failed before measurement — observer array bound defect, R55b fix

R55uploadSDKconfirmedboot808, Start timedout and boardrebooted809/crashcounter1. No60s window, no timing result. Read-only owner71 recovers Standby, noVM, radiosOFF, all16rows isolated; blackboxgeneration29/boot808/resetCRASH preserved. Exact source shows NativeReport.peaks[32] but the selection loop scans i<42: an overly broad preparation replacement of `i < 3` with `i < 4` also changed `i < 32`. This is a Codex diagnostic defect, not evidence against the normal R50 firmware.

R55b changes ONLY the observer array iteration: derive the upper bound from sizeof actualarray, retain32records and the same666word layout. Before reload, exercise >32samples of the actual observer C on host under memory sanitizers to reproduce the bad source and validate fixed source; generated timestamps are ONLY memory-safety inputs, never MCU timing/performance evidence. No buffer/capacity/stack/threshold expansion or failure deletion. Existing failedscreen/blackbox retained. Fresh same60s physical screen only after bounds/layout/frames pass. Preserve crashcounter/archive to detect any new failure; no counter reset/eFuse/erase.


### R55b results and R56 hardware alarm-lag attribution

R55b physical60s completed, boot810 unchanged, no new crash; 37,710samples, mean7.012251us,max39us,358>10,8>20,0early/missed. Archivegeneration29/boot808 from the failed observer retained. All37,710clocks match;5,037stage sequence mismatches remain explicit, no samples filtered. Both39us events occur at5.015067s and24.807836s after first sample: coincidence with trial commit cannot explain both, and is not proof of flash causality. For the matched largest records drain~0.392us and admission~0.700us; delay already exists before executor entry. Entry marks can describe an older invocation even when the waitID matches, because Scheduler also calls the executor directly: Entry-to-executor gaps are NOT proved wrapper CPU duration.

R56 plan before code: return all original time service and hot scheduler/handoff bodies to exact R50. Replace the stage observer with only two stores in the existing GPTimer callback: low32(event.count_value-event.alarm_value), then low32 target. Read these fields from Flash only AFTER the unchanged measured VM endpoint, using existing native poll. No SDK call, clock substitution, IRQ hook/mask, scheduler/priority/bootloader change. The callback remains IRAM and original signal is called exactly once; count its WHOLE body, literals and preceding padding against the same8192B selectedIRAM cap, not only added instructions. Static observer+report<=4096B, ISRframe<=64B, collector<=256B; no load unless audits pass. NativeReportv37/272words, 32records (first16>10 and highest16), sizeof-derived bounds. Target must match the sample due exactly, otherwise explicit invalid; preserve all timings. Never clear live ISR fields from task reset; startup zero only. The event lag is in the timer1MHz domain: nominal prealert64us, mapping/quantization uncertainty prevents claiming exactsubus alignment. Clearly large lag>68us can identify late hardware service; small lag with later VM endpoint identifies later service delay, not exclusive cache/task cost. Reused Flash phase records are observational context only. Samefixed60s package, both radiosREADY; diagnostics not normal throughput evidence. Rollback exactR50image preserved. User standing timing authorization applies; peak<10us first, mean<5secondary.


### R56 incomplete attribution and R57 Registry/caller bracket

R56 physicalwindow completed39,283samples,mean7.090268/max69us,585>10,0early/crash/cleanupfault. It is diagnostic, not normal performance. Online272wordread failed its coverage assertion: collector saw39,247 endpoints, missed36, and old counter!=seen+1 metadata then cascaded flags. Exact raw272words salvaged offline, no conflicts, failed receipt preserved. For39,176 exactdue matches IRQlag maximum6us; both unflagged31/28us and retained69us have matchingIRQtarget andlag1us. This supports a later service-delay class, does not certify complete attribution or production worstcase. Callback wholecount8175BselectedIRAM,1112Bdata. Initial wrong archive selector leftcallbackFlash; preflash gate stopped it, no hardwareload; correctedlibesp32s3 placement rebuilt/audited before78. Original rejected buildmanifest andfragment retained. CurrentSDK already has SPI_FLASH_AUTO_SUSPEND=y; do not propose enabling an already enabled option.

R57plan beforecode: keep minimalR56IRQlag observation and originalVMclock, restore Flash nativepoll AFTER EACH Scheduler executor call as in validatedR55b so multiple endpoints cannot be overwritten before collection. Missedcount accumulates actual positivecounterdifference relative lastCounter; late metadata does not cascade. Add Flash caller brackets using existing hal_time_us before/after device_registry_round, and around nativepoll; preserve the last completed poll interval before starting the next one. Copy their low32us values with each endpoint. Brackets include SDKclock uncertainty/IRQs and observer-induced cache effects, not exclusive RegistryCPU. A completedRegistryinterval crossing due and ending after it localizes delay; exclude previously completed observer interval crossing due before blaming production. Allticks/services/capacities/SDK/protections unchanged, noVMprovider substitution or IRQmask. Nativev38/400words,32records; exactdue/coverageandintervalorder required, flags preserved. Same8175BselectedIRAM expected, temporarydata<=4096,collector<=256B; audit no codechanged in selectedhotbodies, no load untilgate. Samefixed60s radiosREADY; evidence-only before targeted idleprefix correction. RollbackexactR50 remains available. Standingtimerpermission applies.


### R57 complete attribution and R58 prealert interrupted-PC

R57 complete60s:38,845samples/38,845exacttargetmatches,0missed/invalid/orderflags, mean6.995469us,max29us,310>10,4>20. Maximum hardware alarm lag5us, none>68us. All4largest show completed Registry interval ending at−1223/−279/−136/−149us before due; last observer poll ends before due too. Therefore Registry cannot be claimed cause of those4largest events. Source does show an expensive locked empty scan, but do not adopt an unrelated workhint as a proven tail fix. Prior emptyhintB was rejected25December for no overall benefit; do not silently repeat as new discovery. R57preparation initially stopped on two Registrycalls ratherthanone, then an accidentally continued build failed report-size staticassert; no partialimage uploaded. Correctedsource and caller-side NativePoll brackets rebuilt/audited before81.

R58plan beforecode: keep R57completepoll/Flashcallerbrackets, replace two-store hardwarelag observer with target-correlated interruptedPC captured at prealert. Reuse SDK5.5.4 R34-reviewed savedframe method: only Core1 interruptnesting1, firstTCB savedstack pointer copied with alignment assumption, XtExcFrame.pc offset staticassert4. Otherwise PC0explicitunknown. No TCBwrite, clock/SDKhandler change, newIRQ, priority, mask or SDKedit. Originalcallbacksignalcalledonce. Count whole modifiedcallback/literals/fills<=8192, data<=4096, ISRframe<=64,collector<=256, no uploadifover. Nativev39/400words distinguishes pc semantics; exactdue/coverage match required. PC is the instruction interrupted at nominal−64us, NOT a sample at deadline or proof of exclusive function cost. Symbolize using exactcandidateELF, distinguish Runtime/kernel/IPC/other context; otherIRQ/cache delays afterprealert remain possible. Same60s, radiosREADY, startupincluded. Diagnostic only; then targeted correction supported by actualPC/stages. RollbackexactR50available. Userstanding timingauthorization applies.

R58initial complete callbackbudget8195B exceeded8192 by3B; preflash gate stopped it, no upload. Retain failedmanifest/budget; apply GCC standard size optimization ONLY to this temporary observer callback, originalsignalonce unchanged, then rebuild/re-audit wholecallback. Capunchanged, no exclusions/SDKconfig changes.

R58sizeattribute alone unchanged8195B (already-size compiler); no upload. Group the two existing ISRwords into one two-field8Bstruct so compiler can share its address literal; same two volatile stores/order/data size, no removed observation or excludedcode. Rebuildgatebeforeload.


### R58 complete prealert-PC and R59 bounded caller recheck

R58complete60s39,135samples/39,135exacttargets,0missed/invalid,mean7.006567us,max32,352>10,9>20,0early/crash. FullselectedIRAM8191B after two adjacent observerwords shared one addressliteral (sizeattribute alone did not reduce8195B). ExactELF PC: largest32 interrupts systimer_ticks_to_us duringScheduler phase;29 and26 interruptexecutor fastpath;27/24 interrupt Entry at4200e9d7. Binary-extracted exact91B function disassembly (avoids Xtensa ELF rawdata display) proves4200e9d7 is the instruction immediately AFTER the executor CALL returned. Their Registry intervals then run−53..+18 and−44..+15us: pendingIRQ can arrive after an executor empty-return and before the following maintenance. Other23us event interrupts publishAt, so multipleclasses remain. PCat−64us is not exactCPUatdeadline. DiagnosticNativePoll afterreturn may amplify this window; no claim that it explains all normalR50tails.

R59targeted normal-screen plan beforecode: remove ALL temporary observers and restore exactR50source, keep R49daemonCore0 and R50captureprefix. NewdefaultOFF option DEADLINE_RETURN_RECHECK: after a successful executor call, the FLASH caller checks the existing pending flag once more and ifset invokes the same bounded executor ONCE more. Entry shutdown check retained. Apply in Entry deadline_checkpoint and the existing Scheduler_round callsites. No unbounded loop, newqueue/state/task/IRQ, atomicmeaningchange, functionremoval, new priorities or modifiedcapacities/thresholds. With burstcredits enabled reuse the same credits pointer; no reset/additionalcredits. Normal R50uses executor withoutburstbudget, so atmosttwo alreadyboundedpasses perexistingcallsite. Bothpasses retain admission, stop/epoch/commands and physicalchecks. Exactstate after eachpass still governs followingservices; every originalservice stillruns. Addedbounded VMwork can delaymaintenance, so screenaggregateCPU/usefulpeerwork and reject regressions; no universal sub10 guarantee. Additionalcheck cannot atomically close every futureIRQrace, but reduces the demonstrated caller-return window. Noextra staticRAM, selectedIRAMexpected unchanged8087B because onlyFlashcallerschange; completeaudit<=8192, no uploadifover. Samefixed60s no observers, bothradiosREADY, compare R50two windows, not R58diagnosticthroughput. Adopt only observed benefit; otherwise restoreexactR50. Ifuseful, pertinentStop/debug/commands fairness regressions beforepromotion. Standinguser timing/architecture authorization applies.


### R59 normal result — not selected

42,408samples,mean6.994223us,max29us,335>10,0early/crash/cleanupfault. Usefulwork43,607.941/s, aggregateCPU89.092593%. Previous exactR50 windows mean6.984506/6.984474,max23/17,work44,040.79/43,990.37,CPU88.0370/88.1698. No demonstrated tail/mean/resource benefit; R59notselected, sourceexperiment archived and removedfromactive workingtree. Do not equate window-to-window CPUdifference with proven exclusivecodecost. WholeIRAM8087/staticdata0, no thresholds/functions changed. Restore immutableR50image8e424fba… without rebuilding and repeat60s as fresh normalcontrol, with startupincluded. Newgoalpeak<10/mean<5 remainsopen; no productionpromotion.


### Fresh exact R50 control and R60 task identity

ExactR50 restored89/boot815 and screen90completed42,717samples,mean6.995201,max52us atstartup0.900293s INCLUDED,337>10,0early/crash/cleanupfault. Work43,981.841/s,aggregateCPU88.396226%. Previousmax23 was observed in2windows, not a bound; do not hide new52. R59 max29 alone therefore cannot establish a tailregression versus this newwindow, but no reproducible benefit/resourcecompromise demonstrated; remainsnotselected. SourceR50restored.

R60plan: normalR50 diagnostic only, reuse R58Flashpoll/Registrybrackets, replace PC capture with currentTCB pointer +target in existingIRQcallback. NoTCBdereference inISR, noIRQhook/mask/priority/configchange; currentTCB identifies the task assignedCore1, not exclusiveexecution if anISR is active. Capture five knownSDKtask handles by xTaskGetHandle before VMwindow and afterStop (tiT,ipc1,TmrSvc,esp_timer,IDLE1), compare maps, no savedtaskpointerdereference. Runtimeauthoritativehandle sampled once from the collector's owncurrentTask afterfirstendpoint. Unknown/missing/changedmap explicit; alltimingskept. SDKconfig confirms lwipTCPIPNO_AFFINITY, but do NOT move it until actualother-task evidence. Replaceobserver, do not addontoPCcost; wholecallback+literals+fills<=8192, grossdata<=4096, ISRframe<=64,collector<=256. Nativev40/416words,32records. Atmostonemeasurement-time SDKcurrentTask lookup afterfirstendpoint, tasklookups before/after timing only. Onefixed60s bothradiosREADY, no hostcompile. Diagnose RuntimevsTCPIP/IPC/scheduler context; no normalperformance claim. RollbackexactR50preserved, standinguserpermissionapplies.
