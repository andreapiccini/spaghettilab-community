# DEC-TIMER-PERF-ATTRIBUTION — piano prima del codice

Autorizzazione: Andrea richiede esplicitamente attribuzione cache/interruzioni,
correzione mirata,60s fisici,nessuna soglia allargata né funzione penalizzata;
resta la delega timing inAGENTS.md. RiferimentoR7caff0e79 giàSDKconfermato,
boot662/crash0,USBsingola,programma vuoto/radioOFF. PerimetroSB-20 soltanto.

## Prima misura: frequenza dei picchi

Nel dato precedente75910attese ci sono0oltre100µs;non era contato oltre50/80.
Nuova fixture identica come istruzioni/layout(390B,266Bbytecode),soltanto
immediati800→80 e500→50. Conserva max/media/anticipi/>100/>1000/alreadydue.
Nessun nuovo limite o soglia di accettazione:50/80 sono fasce informative.
Fare60s sullo stesso R7 prima di ogni nuova sonda,continuità UID/boot verificata.
Mai inferire retroattivamente un numero di86µs dal solo massimo precedente.

## Sonda temporanea, non firmware definitivo

ESP32-S3 ha2contatori di prestazione(XCHAL_NUM_PERF_COUNTERS=2 nelSDK5.5.4).
Misurare due finestre60s sulla STESSA immagine:

- modalitàI:counter0=I_STALL/cache-miss,tracelevel0;counter1=cycles,tracelevel0;
- modalitàD:counter0=D_STALL/cache-miss,tracelevel0;counter1=cycles,tracelevel0.

CCOUNT fornisce i cicli totali nell'intervallo. Totale meno counter1 stima il
tempo a livello interrupt>0,**incluse le sezioni critiche del task**,non soltanto
ISR. Counter0 è filtrato a livello0,quindi non sovrapposto a quel tempo.
Non sommare Icache di un picco con Dcache di un altro come se fossero lo stesso
campione. Il residuo include istruzioni,altra cache,spin/attese;non chiamarlo
CPU pura. SDKheaderxtensa-debug-module.h documenta il filtro conKRNLCNT=0.
Nessun nuovo interrupt,nessuna modifica SDK,nessun blocco/disabilitazioneIRQ.

FlagdefaultOFF SBB_DIAG_TIMER_PERF,incompatibile con le altre sonde timer.
Loglevel31 selezionaI(INFO2) oD(WARNING3) soltanto alLoad;livelli ripristinati.
ProgramLoad sulRuntime/Core1 configura i contatori hardware,senza interrupt di
overflow. Deltaunsigned conintervalli brevi validi anche se il contatore32bit
si avvolge durante60s. Stato solo diagnostico,proprietarioCore1;due banchi
conservano entrambe le catture fino alla lettura finale. Budget dati≤768B.

IRQ registra due,ciclo,tempo e due contatori;ready conserva solo due/flag;
subito DOPO il clock originale del bytecode si leggono i contatori e poi il
collettoreFlash. Nessuno spostamento del timestamp per migliorare il dato.
Conservare4massimi/mode,numero/max/fasce e delta dei contextswitch. Wrapper
minimo vTaskSwitchContext conta soltanto Core1,chiama l'originale una volta con
ABI verificata;nessun cambio priorità/yield/parametri. Campioni con contextswitch
sono distinti,non attribuiti esclusivamente a cache oISR. Clocks/cicli devono
corrispondere entro4µs;countercache≤counternormal≤CCOUNT con tolleranza lettura
128cicli,altrimentiinvalidi. Catture valide/nonvalide sempre riportate.

## Collocamento e costo della sonda

Conservare il profilo funzionaleR7. Tetto codiceR2+sonda8192B invariato e contare
callback,wrapper e snapshot completamente,conliteral/padding. Se non entra,
solo nella diagnosi riportare inFlash il percorso hal_queue_receive che la
fixture non usa per il Runtime(usa hal_runtime_receive);eventualmente il piccolo
loopcontext_task,registrando l'esatta differenza. Nessuna rimozione di controlli
per far entrare la sonda. Se non basta,non caricare e ridurre la sonda.
Il collettore èFlash DOPO il tempo originale e perturba le distribuzioni:
questa non è una qualifica normale né ricostruzione esatta del vecchio86µs.
Confrontare seen/max della sonda con la fixture e rendere esplicita la differenza
rispetto al controllo senza sonda. Nessun dato/strumento della camera diClaude.

## Decisione e ripristino

Dopo due60s,Stop/Delete/radioOFF,una letturaJTAG limitata di hash e soli banchi
(non stack/chiavi/payload),riprendere entrambi i core. JTAG altera iwatchdog:
nessun confronto valido fino a nuovaOTAordinaria+confermaSDK,preparata prima.
La correzione va scelta dalla categoria dominante misurata,documentata prima del
codice,e confrontata60s SENZA sonda sulla nuova fixture. Conservare solo benefici
verificati,8regressioni pertinenti dopo il beneficio;non rifare la qualifica
intera. Nessun deploy main/tag/eFuse/erase/nuova soglia o riduzione di capacità.
Fallback esattoR7caff0e79 conservato,con normaleinstaller eguard10s nuovi output.

Implementazione prima del nuovo build:accessor diagnostico read-only esistente disponibile anche conla sola flagPERF,senza attivare CPU_PROFILE. Legge31soloalLoad,nessunNVS. Registrare PMCTRL/PGM/coreID per verificarne configurazione;Unload fermaPGM senza cancellare i banchi,così i contatori non restanoattivi nel successivo firmware normale. Nessun getter inIRQ/turno. Budget dati resta768B.


## R3 — far entrare la sonda senza alterare il percorso a coda vuota

R2compilato ma NONcaricato:contatore completo8307B supera8192. Non alzare il
cap né togliere guardie temporali. Solo conflagPERF, separare il corpo non-vuoto
di drain_commands in helperprivatoFlash noinline;il token atomico/ritorno a vuoto
rimane nell'esatto simboloIRAM,stesso FIFO,16comandi,callback e riarmo token.
Un includeunico mantiene il corpo identico nel profilo normale,senza nuova
API/stato/risorsa. La fixture non posta comandi durante la finestra;Start,
Pause,Stop,Delete devono comunque funzionare. Non è adottato come ottimizzazione
produttiva e può cambiare i tempi della sonda quando arrivano comandi espliciti.
Nessun altro collocamento critico viene tolto;conteggiohelperFlash escluso solo
perché realmenteFlash,non nascondere simboliIRAM. NuovorootR3 conserva R2fallito.


## Correzione del modello di misura prima di interpretare i dati

core-isa.hESP32-S3 dichiara XCHAL_ICACHE_SIZE=DCACHE_SIZE=0:la cache ènel
controllerSoC,non laL1internaXtensa. Quindi i selectorI/D_STALL_CACHE_MISS non
possono attestare la cacheSoC. R3giàcaricato conserva solo la misura utile
CCOUNT−normalcycles econtextswitch;una sola60s,secondaDannullata prima diStart.
NONinterpretare cachecounter0 come assenzadicachemiss. Lettura limitata poi
ritorno normale giàpronto. Il fallimento del modello viene preservato.

La successiva misura deve usare stallfetch/uncachedload del busesterno e
validazione cold/warm con piccolo leafFlash di sola lettura,senza invalidare,
sospendere o bloccarecache/IRQ. Tali stall sono tempo memoria/bus,non prova
esclusiva di cachemiss;confrontare correzioni prima di attribuzione definitiva.
Non sommare duepicchi difinestrediverse. Nessun aggiornamentoSDK o forzatura.


## R4 — stall del bus esterno, verificati senza flush

SelectorI_STALL_UNCACHED_FETCH(mask0x20) eD_STALL_UNCACHED_LOAD(0x80),sempre
tracelevel0. Sono stall memoria/bus,non soli cachemiss. AlLoad,prima diStart,
confrontare primoaccesso e ripetizione di leafFlash768B(NOP) oarrayFlash4KiB
(lettura volatile1024word). Nessunflush/invalidazione/disabilitazioneIRQ/cache;
non affermare freddo assoluto perché il primoaccesso può essere giàparzialmente
incache. Memorizzare ciclo/stall/normalcycles/contextswitch per entrambi,poi
verificare che il selettore misuri davvero il costo atteso. Budget dati≤768B,
rodataFlash4KiB,nessunaallocazioneRAM. Codice della calibrazioneFlash eseguito
soloalLoad,mai nel clock utente. Versionebanchi2 per distinguerne significato.
Il confronto cache/interruzioni resta un'attribuzione misurata agli stallesterni
vs livelloIRQ,con limite esplicito hit/miss e sezionicritiche.


## R5 — validazione negativa preservata, selettori generali

R4calibrazioneI:primoaccesso13146cicli,ripetuto283;selectoruncachedfetch restituisce
0inentrambi. Non attesta il costo della cacheSoC. InoltreLOG_WARNING è1,non3:
il bancoD ha sovrascrittoI perchéla selezione confrontavaWARNING;entrambe le
finestre eranoI. Risultati conservati comefallimento diattribuzione,mai sommati.
Correggere selezioneDEBUG3;versione3 conI_STALL_ALL eD_STALL_ALL,nomi genericistall,
non cache. Calibrazione legge entrambi i contatori eCCOUNT inlocali prima di
scrivere risultati(perevitarediversifinidiintervallo). Validare il filtrolivello0
leggendo counter1 attorno al singolo signal originale dentroIRQ:massimodelta
atteso0,CCOUNTpositivo;nessunIRQnuovo. Contare l'intera callback nelcap8192.
Se i selectorrestano0,dichiarare nonmisurabileconquestiselettori;usare il
confronto causalefisico diunafunzione conalgoritmoidentico,non attribuire0alla
cache. Nessunaqualifica produttiva daquestosonda.

R5noncaricato:8194B,2Boltrecap. R6diagnosticosolo:context_task9B tornaFlash comegiàprevisto;restanoIRAMi duehelperR7receive/IRQ. Conteggiare26simboli senzaometterealtro. Nessun algoritmo/SDK cambiato.
