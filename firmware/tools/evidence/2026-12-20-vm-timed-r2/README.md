# R2 adattiva — breve positiva, minuto non conforme, ripristino

Approvazione utente20dicembre «ok procedi», dopo spiegazione R2 e tolleranze.
Limite±1000µs mantenuto. BancoB solaUSB,240MHz,SDK protettoDebugOg,Performance,
sei sondeOFF. Immaginecef2f3da, codice sperimentale in experiment.patch;
fixture nuove timed_round.sbs e timed_clock.sbs separate dal diff untracked.
I controller sono archivio: riesaminare UID/porta/hash/config prima di usarli.

11gruppi normali+11sanitizzati passati, inclusi confini256/257µs,8istruzioni,
passaggio al controllo fitto,wrap64,debug/zero-op,32contesti,wait0,epoch/guardie,
Stop/Pause/risultati. SDK/config/IRAM/immagine passati. Statica0B,text+1516B;
scheduler_round+48B,ingresso temporizzato96B contro80B legacy (+16B),altri
frame invariati. Non sono state eseguite suite complete/native/quattroSDK/CI
per una variante che non supera lo screening fisico.

Primi100eventi/10s: tutti ordinati ed entro±1ms,max954µs. Senza riavviare il
programma, successivi600eventi/60s: tutti ordinati,9oltre,max1308µs.
Mediane178/183µs,p95841/824µs; il primo esito non cancella il secondo.
Programma originale e fase indipendente identici alle prove precedenti.

Calcolo reale con osservazione100ms:56192,18iter/s contro69703,20del riferimento
25d53 frescoOFF,−19,38%. Stessa scheda/clock/pacchetto/config,finestre brevi
su boot diversi; non CPU per-core o worst-case. R1 perdeva45,71% nello stesso
metodo. R2 recupera parte del lavoro ma non è promossa.

## Localizzazione senza ulteriori cambi al firmware

Bytecode timed_entry.sbs suR2: prima istruzione dopo il risveglio registra
time_now, poi pubblica contatore e timestamp su due topic.600coppie:
ritardo precedente87–1124µs,media254,06; fra time_now e timestamp pubblicazione
88–184µs,media141,95.11eventi totali oltre1ms,max1283; per esempio1124prima+
159dopo. Questo comprende preemption/IRQ e non prova CPU esclusiva né quale
lock/manutenzione sia responsabile. Più istruzioni/topic rispetto aVM07:
è diagnosi, non accettazione originale.

Poi25d53 ripristinato viaOTA e confermato,60s/31campioni CPUaggregata30,00%
(min29,max31),programma10s/cleanup passati,boot185 invariato. Bytecode timer_only
stesso modello ma busy non autostart,soloPT0attivo:100coppie,7oltre1ms,max1787;
precedente337–1685µs,media642,74; successivo93–178µs,media102,28.
Anche senza calcolo concorrente resta ritardo, ma non attribuirlo tutto al
rounding della coda: la prova differisce dal programma busy e dal firmwareR2.

Codice ordinario ripristinato. Nessuna tolleranza, release,main o criterio
originale modificato; leggere la ripresa per chiusuraUSB. Dump privati ed ELF
restano locali. Prima di ulteriori cambi: [diagnostica mirata proposta, non
approvata](../../../docs/architecture/PROPOSED_VM_WAKE_LATENCY_DIAGNOSTIC_2026-12-20.md).
