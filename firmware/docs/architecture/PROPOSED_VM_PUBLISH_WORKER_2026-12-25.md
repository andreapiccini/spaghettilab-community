# DEC-VM-PUBLISH-WORKER-20261225

Piano prima delcodice. Delega timing21dicembre e richiesta corrente:
prima ridurrepicchi100us,poi media10us; nessun servizio/capacità/soglia
ridotti. Le varianti compilazione/IRAM non sono sufficienti; controllo
NOP sullo stessofirmware riduce134sforamenti a6 mantenendo media19us.

## Proprietà e continuazione

Nuova variante defaultOFF VM_PUBLISH_WORKER, usa workerServiceCore0
esistente,stessa coda32descrittori,nuovokind3. Un jobglobale (comeuna
sola pubblicazione atomicaVM alla volta), argomenticopiati≤8B e metadati
(pt,epochVM,PCsuccessivo,arità). Nessun puntatoreVM/Core0,nessunpool
/task/coda nuovi. Worker esegue internal_bus_try_publish completo:
validazioni,commit,filtri,eventi,callback,forward,wake tutti identici.

ERR_OKdella submit significa solo ammesso:VM restaPT_WAITING connuovo
WaitReasonprivato WAIT_PUBLICATION5,PCgiàistruzionesuccessiva e args
conservati. Solo completamentoRuntime poppaargs e rendeREADY;errore
trappasull'indirizzoSVCoriginale. HAL_BUSYworker senzaeffetti riavvolge
SVC perretryordinario. SingleStep si completa solodopo consegne,non
all'ammissione. AppScheduler raccoglie risultato; middleware non toccaVM.
WakeWaits/wait_us/deadline_refresh escludono questo wait senza timerfalso.
NessunaISA/protocollo/persistenza cambiata;Flow continua a vedereWAITING.

## Atomicità, debug e ciclo vita

Controlatomico EMPTY→QUEUED→RUNNING→DONE;args immutabili fino aDONE/take.
CASpreserva flagCLOSED/RETIRED. Risultatosempre trattenuto seRuntime
nonharicevutowake(queuefull implicaRuntimegiàsveglio). Slot nonriusato
finché descrittore/operazionefull/callback sonoretirati.
Prima di comandiVM/debug/PM: raccogliererisultato,normalizzarePC/stack/
trap/SingleStep;seWorkerattivo posticiparecomando,non ACKanticipato.
Stop/reset/unload ritirano job;closelease impedisceriuso/nuove ammissioni
finchéworker ritirato;prepare/reconfig riaprono nei medesimi confini
delleleaseRegistry. SafetyCore0 conserva isolamento indipendente;
non aspettare mai sottoun lockapp. RegistryRoundRuntime non entra mentre
workerpubattivo(perresetdriver);conDONE puòprogredire prima diriuso.

Dopo take,ammissione trattenuta per completareil giro e ilsuccessivo giro
completodi manutenzione(2finegiro),senza timeout o limiterHz: impedisce
starvation perpublishcontinuo. Tuttiiservizi attivi mantengono configurazioni
ecapacità;nessun dato ammesso perso. Questo modifica il tempo di risposta
dellaSVC: misurareavanzamentoconcorrente/latency e NONadottarese peggiora
requisitifunzionali. Non promettere100us perazioniI/O dopo il risveglio.

## Risorse, verifiche e ripristino

≤64Bstatici,0heap/task/queue,stackesistentiservizio8192/Runtimeinvariati;
verificareWatermark e frameprimaadozione. Nuove chiamate aumentano
IRAMprogettosolodi pocheistruzioni;cap8192inclliteralipaddingimmutato.
DipendenzeInterpreter→RuntimeServices→Bus,maiMiddleware→VM. SDKoriginario
Debug-Og ripristinato,Kernelperf/IRAMextra/indici/debugguard OFF.

Minimo prima del flash: build/gardieOTA/SDK/LED/IRAM eprova nativa
exactlyonce,retire/lease/pause/continuazione(noncaricare una mezzaAPI).
Primo confronto60s stessasset/radioREADY;nessunaqualificaallargata prima
delbeneficio. Dopo beneficio lifecycle/debug/sessioni,code/backpressure,
ADC/digitale/radio e risorsemargini;nessunadatoequiparato aCPUlibera.
Fallback standalone!ready usaAPIbusoriginale;moduloinizializzato ma
worker nonpartito restituisceBUSY,mai fallbackcheaggirastartupguard.
RipristinoflagOFF ebinariofrozen b066/28669;nessunmain/tag/eFuse/erase.

Primo build respinto primaOTA:nuovoguard rendeGCCdrain_commands$part$0
non mappato dal selector esatto. Usare noipa soltanto sulla funzione
con varianteON/GCC,nessunwildcard o tettoallargato. Rieseguireaudit
IRAMprima caricamento;modificanon presente quando esperimentoOFF.


## Revisione guidata da traccia sui confini servizio
Worker isolato40030ecc peggiora media/frequenza picchi: non adottato. Confini4059b0 senza worker migliorano(18,741us/239max/47oltre100), ma traccia cf96f7c5 identifica TUTTI top8 nel publish, max286 diagnostic: nessun cambio task nei319us fraIRQ e lettura; dal503call al504return266us di parete, scan56us, lockacquire40us e controlli/commit/non-scan restanti. Non dire tutto CPU esclusiva: altri interrupt/cache non separati.

Esperimento successivo ISOLATO: sui confini4059b0 attivare solo lo stesso VM_PUBLISH_WORKER già testato nativamente, senza nuove funzioni/code/capacità/stato oltre48B già previsti. Serve verificare se i confini risolvono il costo manutenzione visto nella prima traccia worker e se worker rimuove i picchi publish visti adesso. Mantiene tutto il servizio completo prima completion, stessi ritiri/lease/debug/Stop, nessuna distribuzione persa o successo anticipato. Stesso fixture60s, radiosREADY, sondeOFF. SDK originale, capIRAM8192, static≤64B. Nessuna adozione senza beneficio netto e regressioni pertinenti. Se non migliora ripristinare4059b0 normale; nessuna soglia allargata.
