# Sonda Take0 / attesa successiva separati, solo Runtime

Raffina la sola sonda privata precedente: timestampintermedio immediatamente dopo iltentativozero, per separare quelcosto dall'attesa fallback(portMAX_DELAY). Proprietà e comportamento normaleHALinvariati: sempreun solo Take riuscito e un Give successivo, nessunserviziodisabilitato. NessunaAPI/stato/contratto normale cambiato.

Scrive solo iltaskRuntime giàidentificato da hal_runtime_trace_owner, nessunaltrotask.8recordda36B+massimo36B+contatori8B=332Bstaticidiagnostici,nessunheap/nuovatask/coda. Prima sonda332vs296+36B, cumulativoentro2KiB soprarnormale. Finestre60s, stessiasset/due radioREADY. Correlaredeadline ePC concriticaltrace; registrocircolare sovrascritto dichiarato. Il tempo fallback include descheduling, non CPUesclusiva. JTAGsolo dopoStop/Delete/radioOFF, normaleR19+SDKbootguarddopodump. Ripristinarequattrofilesorgente dopo congelamento.

Obiettivo ridurre l'incertezza prima delpianoarchitetturale try-publish, NON implementarlo. Il piano di retryVM rimane daapprovare secondoAGENTS.md.
