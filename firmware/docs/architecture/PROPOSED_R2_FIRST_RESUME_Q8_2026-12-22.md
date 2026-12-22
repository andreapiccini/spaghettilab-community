# DEC-R2-FIRST-RESUME-Q8-20261222 — piano prima del codice

Nel perimetro timing delegato il21dicembre e richiesta esplicita22dicembre:
media prima,picchi separati. A eA+B misurati rispettivamente200,78/197,13µs
extra controe10 173,22:non selezionati. Qui ripartire da e10,non sommare varianti.

## Modifica e contratto

Il parametro R2 già ammette16/8,ma le politiche first-resume/reentry/post-wake
sono state qualificate soltantoQ16 e CMake le vincola a16. Consentire esplicitamente
Q8 anche per queste tre politiche,lasciando i default a16 e le altre combinazioni
vietate come prima. Nessuna ISA,PC,stack,task/core/priorità,SDK o timer modificati.
La prima istruzione dopo la scadenza conserva precedenza; resto urgente1+7 invece
che1+15. La VM ordinaria osserva l’allarme ogni8istruzioni invece16. Il limite
D10 di1000istruzioni per turno logico e la contabilità delle continuazioni restano
invariati;non trasformare un frammento in un nuovo turno e non perdere istruzioni.
Il limite2*count di prime riprese/continuazioni resta invariato,quindi meno lavoro
prima del ritorno ai servizi,non una riduzione dei servizi. I servizi attivi non
vengono disabilitati/rallentati tramite un nuovo periodo.

Rischi:più passaggi del dispatcher e overhead,meno throughput nel compute;
nessuna garanzia che la media migliori. Provare il compromesso realmente.
Nessun nuovo stato/heap/IRAM,statico invariato,frame+32B massimo,testo+1KiB,
budgetR2 globali invariati. Nuovo profilo sperimentale,nessuna adozione implicita.

## File e verifica

CMakeLists per estendere i tre controlli senza rimuovere i vincoli reciproci;
test Scheduler parametrizzati SOLO nelle aspettative sulla dimensione del
frammento,non negli esiti Stop/nuovaattesa/primaistruzione/fairness. Le chiamate
a interpreter_run_fragment con limite16 esplicito mantengono16 nei test.
Rieseguire19gruppi ASan/UBSan,6nativi,controlliQ16 e default; controlli privati che
ripristinano l’ordine precedente devono continuare a fallire i casi first-resume.
SDKconfig identicae10,flag unicamente Q8 inveceQ16;A/B/recovery/operandOFF.

Un caricamento e stessa raccolta sostenuta60s. Confrontare la MEDIA con173,2196µs,
riportare tutti i picchi/anticipi senza ritoccare criteriooriginale±1ms. Se utile:
replica,1/10/100ms+compute,VM07originale,32contesti,risorse/reset e USB. Misurare
anche throughput compute sullo stessoasset; non chiamarloCPUlibera. Se non utile
ripristino esattoe10SDKconfermato e salute. Nessunmain/tag/release/CI/criteriochiuso.

## Esito

Q8:26743attese,media+173,733µs,max1315,2oltre+1ms,zeroanticipi.
Nessun beneficio medio rilevato contro173,2196µs di e10:non selezionato.
19gruppi ASan/UBSan,6nativi,2Q16 e3default superati;negativo ordine first-resume
fallisce comeatteso. FirmwareQ8identificato dopo recuperoUSB e normalereset,
prova originaleOTAHello fallita conservata. NessunVM07/32 su variante esclusa.
[Prove e ripristino](../../tools/evidence/2026-12-22-r2-first-resume-q8/README.md).
