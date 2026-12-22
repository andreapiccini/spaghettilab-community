# DEC-BUS-SUBSCRIPTION-INDEX-20261222 — esperimento autorizzato

Piano registrato prima del codice,delega timing esplicita21dicembre ancora valida.
TIM-01/TIM-02 eBUS-01..03. Ridurre lavoro delle chiamate sincrone senza cambiarne
il significato,prima di una migrazione asincrona dei servizi che richiederebbe
nuovi contratti di completamento/errori/lifecycle.

## Evidenza e ipotesi

Cattura MCU row-owner8310:609µs in altro frammentoVM,462di syscall annidate nel
worstPT0;tempi di parete,non CPUesclusiva. Safepoints412213 provati/scartati:
8/1000concorrenti oltre+1ms contro1/1000,throughput−4,86%,quindi non aggiungere
ulteriori polling. Il codice publish_at scorre sempre256Subscription;la tabella
BusCold è inPSRAM. Molte letture sono posizioni vuote o di topic diversi.
Non attribuire tutto il ritardo a queste letture senza il confronto sulla scheda.

## Modifica e contratto

Flag sperimentale/defaultOFF SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX.
Due array uint16[256] inRAMinterna:headper-topic e nextper-subscription,1024Bstatici.
SentinellaUINT16_MAX;capacità256topic/256subscription/48subscriber invariate.
Cache interna al modulo,protetta dallo stesso mutex,nessun dato condiviso senza
lock. Nessun nuovo task,heap,coda,lock,ISR,priorità o nuovo messaggio.

Inserimento ordinato perindice fisico della Subscription:la pubblicazione visita
solo il topic interessato ma nello stesso ordine del vecchio ciclo0..255.
Aggiornare un filtro esistente non duplica il nodo. Unsubscribe ricostruisce
l'indice sotto lock;remove_user_topics ricostruisce dopo le rimozioni;init azzera
l'indice. Nessun riuso di nodi o topic ritirati può consegnare notifiche obsolete.
Rebuildbounded256 solo sulle rimozioni,publish non ricostruisce e non alloca.

Il corpo della consegna resta lo stesso:validazioni owner/formato/epoch,memoria
valori,filtri/deadband/threshold/rate,evento/changed,drop-oldest e lost,azioni e
observer,forwardCAN,wake e ordine rimangono invariati. Nessun fast-path che
salti permessi,qualità,errori,cancellazioni o timestamp. APIpubbliche/ISA/Flow/
persistenza/topologia immutati;nessuna migrazione di dati persistenti.

## File,risorse e rischi

CMake,internal_bus.c e testinternal_bus;doc e strumenti di banco esistenti.
1024Bstatici aggiuntivi,zeroheap,frame esistenti≤+32B,testo≤4KiB,zeroIRAM nuova.
Nel profiloR2+row-owner si passa da1904a2928B oltre25d53,entro4KiB approvati;
heapworker≤12KiB,app1536KiB e protezioni SDK immutate. Verificare memoria disponibile
reale e margini conservativi prima del consolidamento. Tabelle ancoraPSRAM,
solo l'indice piccolo inDRAM. Non spostare interi buffer o ridurne le capacità.

Rischi:lista obsoleta dopo riuso,ordine callback diverso,doppie notifiche,corruzione
al limite255,memoria interna inmeno. Sotto lock niente pubblicazione vede un
rebuildparziale;testcapienza e riuso obbligatori. Nel caso con tutti i48subscriber distinti
associati allo stesso topic si visitano tutti i48,senza un limite temporale promesso. Non trasformare il
flag indefault né adottarlo sulla sola build.

## Verifiche e ripristino

HostASan/UBSan:bus completo (filtri,capienza256,limiti,errori,qualità,epoche),
caso sparse-list con buco riusato nell'ordine originario,aggiornamento senza
duplicati,rimozionehead,remove/redeclaretopic e listener di sistema superstite.
Regressioni scheduler/interpreter/rowmanager e canbridge/Flow pertinenti;
contesa nativa esistente,profiloOFF. Host non sono misure di prestazioni.
SDKON/OFF e auditbudget/configurazione/IRAM,poi un caricamento conconfermaSDK.
Confronto60s (30singolo+30concorrente),stessa scheda/pacchetti/flag del riferimento
8310 giàmisurato e riusabile. Safepoints sempreOFF. Se migliora,VM07originale600
pubblicazioni/60s e32contesti,watermarkconservativi conpausa breve,Stop/Pause/Swap
pertinenti. Se peggiora o nessun beneficio,ripristinare25d53 e lasciareflagOFF.
Nessun criterio originale/tag/main chiuso automaticamente,nessuna soglia allargata.

USB:banco targetsoloUID30962499065124/seriale1C:29:04:C2:15:24;camera diClaude
esclusa. NuovaHello solo per riconciliazione di lettura,nessun replay automatico
di End/upload oStart. Prima del test assicurare che il precedente ripristino
abbia esito noto. Nessun resetbuslibusb ripetuto e nessuna modifica aD47.

## Esito60s

Beneficio temporale non conclusivo: concorrente1ms conserva1/1000oltre+1ms,max1059→1045µs; singolo max648→733 ecompute−0,32%. Nessuna adozione,flagOFF nei candidati successivi. [Prove](../../tools/evidence/2026-12-22-bus-index/README.md).
