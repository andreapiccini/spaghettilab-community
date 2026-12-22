# DEC-R2-DEADLINE-SAFEPOINTS-20261222 — esperimento autorizzato

Approvazione: delega esplicita sul timing21dicembre,confermata dal seguito
«prosegui con la risoluzione del problema». Piano scritto prima del codice.
TIM-01/TIM-02 aperti; nessuna soglia allargata né adozione automatica.

## Dati e problema

Sonda row-lock8310afaa,MCUboot302,1250campioni18s:2/1000 e2/200 oltre+1ms,
nessun anticipo o perdita. Finestra PT0id335:994µs extra,197finoReady/797dopo,
609in altro frammentoVM e462di syscall annidate. Il testimone row-lock èid344,
27µs,non correlabile a335. Il precedente blocco1001µs non riprodotto:resta aperto.
Nessun dato prova che rm.lock sia sempre trascurabile o che publish costiCPUesclusiva.

Il codice R2 controlla pending ogni16istruzioni;un frammento ordinario di16
termina prima di ricontrollare. Inoltre il frammento ordinario fra gruppi urgenti
è non preemptible e il timer successivo viene riarmato solo dopo di esso.
Una scadenza che arrivi durante tale frammento deve attendere la fine del gruppo.

## Cambiamento

Flag sperimentale/defaultOFF SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS,richiedeR2.
Solo quando preempt=1,verificare pending fra ogni istruzione VM,mai dentro syscall.
Ogni frammento avanza almeno una istruzione prima di sospendersi,anche con turno
logico già aperto:nessuna starvation da pending persistente. PC/stack/D10 contati
una volta;1000istruzioni per turno invariati. Fast/debug stessi confini sicuri.
Prima dell'ordinario fra gruppi,riarmare la prossima scadenza e rendere quel solo
frammento interrompibile ai confini;stessa selezione/cursore/limite16 e uno spazio
ordinario garantito. Frammenti urgenti restano16;nessuna continuazione prioritaria
nuova,task,coda,lock,ISR,priorità,frequenza o migrazione servizi.

Moduli:CMake,Interpreter INIT/POLL,Scheduler checkpoint,testregressione e documenti.
Nessun contratto Flow/ISA/persistenza/pinout cambia. Stop/Pause/Swap/debug,Safety,
readbackrighe,worker gate eprotezione budget conservati. È una nuova politica
sperimentale di sospensione,ammessa dalla delega,non una promessa di10/100µs.
Una singola syscall può ancora ritardare la VM:nessuna preemption insicura dei servizi.

## Budget e rischi

0B persistenti,nessun heap;massimo32B frame aggiuntivo nelle funzioni interessate,
testo≤4KiB,IRAMimmutata e tettiR2 invariati. Più letture atomiche pending possono
costare CPU;doppio riarmo può costare più del beneficio. Misurare,non promuovere
sulla sola build. Confronto con stessa immaginebase8310/flag/carico sulla stessa
scheda,60s (30singolo+30concorrente),piùVM07originale600eventi/60s se migliorativo.
Conservarecampioni/early/perdite eStopDelete/pause/resume;32contesti ewatermark
prima di qualsiasi consolidamento. Prima cattura18s è attribuzione,nonbaselineOFF.

Test host soltanto regressioni:pending al primo frammento e alla continuazione,
PC/stack/budget,nessun replay,progress ordinario,cancel edebug. SDKON/OFF e audit
risorse/configurazione. Poi un upload candidato conconfermaSDK,60s fisici e
ripristino riferimento25d53 se non migliora o se emerge regressione.

USB:riavvio ordinario conserialeaperta verificato boot300→301;upload8310confermato
SDK. Dopo lettura debugger completa USBnonrispondente;singolonormalreset recupera
boot305. Nessun resetbuslibusb ripetuto. Durante catture niente debugger;ridurre
sonda a soli aggregati finali eidentità,non ripetere blocchi inutili. Il recupero
normale riuscito non qualifica qualunque failureUSB;stop al primo errore.
