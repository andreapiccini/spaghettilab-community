# DEC-R2-CAUSAL-TIMING-20261222 — piano prima del codice

Richiesta esplicita22dicembre:misurare la causa e ammettere esclusioni temporanee
di funzioni nel solo banco per verificarla. Delega timing21dicembre ancora valida.
Prima misurare,poi escludere un gruppo individuato dai dati:nessuna ottimizzazione
speculativa o promozione di funzioni disabilitate. VM-03/05/07,SCH-03,CTX-01,D10/85/86.

## Osservatore separato,defaultOFF

SBB_DIAG_R2_CAUSAL_TIMING richiedeR2/deadline/first-resume;il riferimento resta
e10/Q16 senza vecchi osservatori e senzaA/B/operand/recovery. Nessuna modifica
ISA/protocollo/persistenza/task/priorità/core/capacità/rate o permesso. Collegare
lo stesso PT0/asset noto:prima istruzione dopo wait è time_now. Campioni diversi
non sono automaticamente validi per questo protocollo di banco.

Punti:deadlineD,ingressoIRQI,uscita dalla notifica bloccanteW se pertinente,
contesto marcato READYR,ingressoVM E,tempo effettivamente letto dal servizio U.
Somme/count/min/max su tutte le attese,inoltre tempi per fase wallclock e conteggi
di campioni cancellati/incompleti/noncorrelati. Conservare separatamente il gruppo
con IRQ correlato e quello con risveglio bloccante valido. Mai attribuire l’intero
I→R al cambio di contesto senza avere W. Tempi fase includono preemption e lock,
non sono CPUesclusiva. Nessuna mediana/p99 ricostruita da soli aggregati.

L’IRQ deve corrispondere al reale alarm_value64bit e al target di quell’armamento:
pubblicazione seqlock di parole atomiche32bit,lettura coerente prima/dopo,
seriale fresco rispetto all’inizio della wait,target uguale,ordine temporale
verificato. Campioni ambigui contati,non inventare una correlazione. Nessunlock,
allocazione,log o codiceutente nell’ISR. I dati delle fasi sono di proprietàRuntime;
ISR pubblica solo parole atomiche. Init/reset prima o tramiteRuntime,non azzerare
registri IRQ mentre possono essere pubblicati. Il tickwrap usa differenze32bit.

GatingOFF→ON sullo slot diagnostico7(generatore),già usato dai precedenti osservatori;OFF congela e produce
un riepilogo Runtime fuori dalla finestra di misura tramite logwarning sullo slot7,non ISR.
Confrontare prima stessoasset60s osservatoreOFF eON;misurare l’effetto dell’osservatore,
non chiamare il tempo strumentato equivalente alla baseline nonstrumentata.
Nessun nuovo rawdump di memoria o endpoint di controllo. Budget aggiuntivo:
1KiBstatico,0heap/task/queue,8KiBtesto,512BIRAM,frame+128B e stackRuntime invariato.
Metadati/log acquisiti tramiteFlow,non servono halt per ogni raccolta.

File:HALplatform_services header,privateplatforminc,backenddeadlineESP/SIM,
ricezioneRuntimeESP,entrycontexts,interpreterwait/ready/entry/time,diagnostics,
CMake e testfunzionali del contatore. Conservare il percorso senza flag.
Testhost solo integrità delle correlazioni/somme/reset/overflow,mai precisioneMCU;
regressioni pertinenti e SDK/IRAM/risorse prima dell’OTA.60s fisici con asset
immutato,boot/archivio/righe/cleanup verificati. Non confrontare media e mediana.

## Esclusioni successive,condizionate ai risultati

Una sola attività/gruppo per confronto,solo nel profilo di banco e con programma
noto math/timer,solaUSB/righeisolate;controlli diStop,watchdog,heartbeat,Safety,
permessi,rollback,isolamento e ciclo di vita restano sempre attivi. Registrare un
piano concreto del gruppo scelto prima del relativo codice. Ogni risultato di
esclusione è diagnosi con funzionalità ridotta,non firmware accettabile. Ripristino
finale dell’esattoe10SDKconfermato,nessunmain/tag/release/criterio originale chiuso.

## Correzione del precedente profilo dei test

Rileggendo gli argomenti effettivi:lo script hostQ8 copiato conservava il
DizionarioQ16/A+B ON;le19regressioni e6native attribuiteQ8 erano in quel profilo.
La buildSDK/fisicaQ8 ha invece flag8 verificati:il dato fisico173,733µs resta valido,
nessuna adozione era avvenuta. Conservare le ricevute originali,correggere la
narrazione e rieseguireQ8 realmente con assert sugli argomenti risolti. Non
modificare le vecchie ricevute per farle sembrareQ8.

Nota implementazione:W è l’uscita dall’API receive che attraversaIRQ,non un hook
kernel sul cambio di contesto. Non dichiara che il task fosse realmente bloccato.
