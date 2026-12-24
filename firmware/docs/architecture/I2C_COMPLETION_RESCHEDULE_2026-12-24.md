# Prova locale del riesame scheduler alla notifica I2C

Andrea richiede misura delle transazioni/attesaCPU e correzione autonoma, senza interventi utente o soglie allargate. Questo esperimento resta nel percorso privato Platform/FreeRTOS: nessun task/core/priorità, ownership applicativa, coda o contrattoHAL/Flow nuovo; nessun IRQ handler nuovo o modificaSDK. Profilo sperimentaledefaultOFF, non adottato prima delle prove.

## Dato che motiva la prova

568cf/priorità4 e radioOFF completa133catture/60,588s ma ha timeout recuperati. Profilo osservazionale1b4eaa26,stesso assetto:133catture/60,177s,13failure/13retry. Ultima coppia4006us, entrambiSDKERR_OK. Le due chiamate durano2019/1933us; notifica accettataISR→ritorno nelworker1090/1730us, totale2820us. Il campionequieto registra9us per ciascuna. L'inizioSDK→notifica comprende preparazione eIRQ, non è misura del solo filo. StatoFLAGS3 per entrambi: notifica associata e queueReceive riuscita. Ilrifiuto3000us rimane corretto rispetto al contratto attuale.

WorkerI2C eSampler sono entrambi4 sulcore0. Il driverSDK richiedeyieldISR solo se FreeRTOS segnala un task più prioritario risvegliato; un task di pari priorità può aspettare iltick. Ipotesi da provare: il rinvio della scelta tra pari è una parte principale dei2820us.

## Correzione sperimentale

Solo per la coda di completamento della coppiaI2C interna già identificata dalwrapperprivato: dopo un invioISR accettato, richiedere il normale riesame scheduler tramite lo stesso `higher_priority_task_woken` usato dall'ISRSDK. Lo scheduler mantiene la scelta per priorità: **non si forza un task meno prioritario sopraSafety5 o sopra i taskradioSDK**. Altri inviiISR invariati. Nessun puntatore dati della richiesta viene letto; non si cambia esito o ordine della coda.

OpzioneSBB_EXPERIMENT_I2C_EVENT_YIELDdefaultOFF, inizialmente richiedeSBB_DIAG_I2C_STAGES per misurare il risultato.0Bstatici/stacktask nuovi rispetto alprofilo di misura128B. Nessun busywait, nessun timer, normaleportYIELD_FROM_ISR del driver; circa20notifiche/s per10coppie/s. Non abbassare priorità degli altri servizi.

Conservare3000us,150ms,100msperiodo,20msretry,duefailure,10msrefresh,timeoutSDK50ms,clock,watchdog,code4slot e4096Bstackworker. Non cambiareSafety o falsare i timestamp.

## Decisione dalle prove

Confronto breve radioOFF e poi entrambeREADY, stessoVM/catture,60s,notifiche/errori/tempi e recordcompleti; testtimer e trasporti pertinenti dopo beneficio. Se non migliora o penalizza altri servizi: normale ripristino568cf/priorità4,conservare fallimento,nessunaqualificaora. Se migliora nettamente: consolidareprima, poi ora. I dati della diagnostica sonoosservazionali e hannooverhead; qualificare anche ilprofilofinale senza metadati aggiuntivi. Non promettereWCETdelbus da un minuto. Nessun passaggioa24, modifica delle failure o driverasincrono.
