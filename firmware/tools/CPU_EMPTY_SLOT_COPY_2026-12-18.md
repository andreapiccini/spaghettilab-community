# Copie degli slot remoti vuoti — verifica locale

Stato iniziale: revisione di compatibilità prima del codice. Non è l'attuazione del piano DEC-CPU-REMOTE-SCAN-20261218 a maschere, che resta in attesa di conferma.

DEV-04/CTX-01: ogni giro legge ciascuno degli8slot entranti e8uscenti sotto registry.lock, copia l'intero descrittore e poi scarta la copia se lo slot è vuoto. La modifica locale legge il flag di occupazione sotto lo stesso lock; se vuoto rilascia quel lock e prosegue, altrimenti effettua esattamente la copia e i controlli attuali.

Classificazione: ottimizzazione compatibile di operazioni interne su struttureC ordinarie, non modifica architetturale. Gli slot e registry.peer non sono volatile o memoria hardware. Nessuno può modificarli mentre il lock è posseduto, quindi saltare la copia inutilizzata non cambia l'occupazione osservata. Ogni indice continua a essere controllato singolarmente, nello stesso ordine e con lo stesso lock; un arrivo concorrente prima della visita del proprio indice rimane osservabile al medesimo giro. Nessuna maschera globale, nuova cache, bitmap persistente o stato condiviso introdotti.

Restano identici acquisizioni/rilasci per indice, chiamate esterne fuori lock, copie degli slot occupati, rivalidazione di generation/epoch/peer/token/deadline, ammissione Runtime, wake e limiti D35/D36. Non vengono modificati contratti temporali, periodi, task/core/priorità, stack, buffer/capacità, SDK/configurazione, boot, ISA o Flow. La sezione vuota svolge meno lavoro; nessuna sezione critica viene allungata o spostata attorno a chiamate esterne. Non si presume approvato il diverso piano a snapshot.

Verifiche richieste: regressioni esistenti dei comandi/dispositivi remoti e chiamanti, native concorrenti e sanitizzate, build MCU e confronto del ramo vuoto nell'assembly. Misurare risorse effettive e CPU/tempi sulla scheda prima di dichiarare beneficio o adozione. Nessun test nuovo che conti una specifica istruzione o replichi banalmente il codice: verificare gli esiti funzionali e i casi già presenti di slot pieni/timeout/identità/riuso/replay.

Criterio CPU sotto5% e tutte le prove fisiche mancanti restano aperti. Non è promesso un risparmio. Se la verifica rivela necessità di cambiare osservazione concorrente, stato o contratti, fermare quella estensione e attendere il relativo piano confermato. Nessuna pubblicazione su main o flash dichiarati in questa nota iniziale.

## Prime verifiche completate

La variante è applicata soltanto nei due punti di copia in remote.c, in un ramo separato. Dieci gruppi CTest selezionati superati:device_registry e remote_commands normali/sanitizzati (22+24casiC per profilo),registry_threads/health_threads/remote_threads normali/sanitizzati. RuntimeASan controllato con esecuzione valida e vero heap-buffer-overflow atteso; nessun controllo disabilitato. Non è ancora l'intera suite né una nuova prova hardware.

Ricompilato il solo modulo con gli effettivi flag/include/response-file della baseline MCU, identici fra i due tentativi. Nell'assembly originale la chiamata memcpy precede il controllo vuoto; nella variante il ramo vuoto va direttamente a hal_unlock e all'indice successivo. Stack frame incoming_round144B e registry_remote_round224B identici prima/dopo. DescriptorTx56B/Rx72B:con16slot vuoti e due chiamate per giro Runtime si evitano32copie/2048B per giro. Questi sono conteggi statici di operazioni evitate, non una percentuale CPU misurata o un risparmio di RAM permanente.

Sorgente remote.c varianteSHA2568123d8a2450bbd1fb284f214f9dc397bdde88eac637b2bff7324ffcf083dcb06. Build completa MCU, risorse/tempi e confronto fisico ancora da svolgere; main e la scheda restano sulla baseline. La proposta a maschere con osservazione anticipata degli slot rimane non applicata e non approvata.

## Build, CI e riferimento fisico prima del confronto

Quattro profili ESP32-S3 (board, bench, demo, usb_echo) compilati con tutte le opzioni SDK, comprese quelle disabilitate, identiche ai rispettivi riferimenti Debug/Og. Nessuna opzione sperimentale Size/Performance applicata. Immagini valide e dimensioni compatibili con lo slot; guardie IRAM superate per board/demo; wrapper task presente. Memoria permanente interna invariata: board344968B, bench173100B, demo345408B, usb_echo82336B. Sono risorse statiche, non nuovi valori di heap/stack misurati sulla scheda.

Candidato privato board0.8.0,1439792byte,SHA256c2c0555ee57cbc79183380ad6bc8409f4c2b97331518480d3656d934534a77f2. Tag locale di banco, non release pubblica. Superati anche sei trasferimenti del payload reale su host normale/sanitizzato; ciò non attesta un boot fisico.

[CI50210662100](https://github.com/andreapiccini/spaghettilab-community/actions/runs/50210662100) sul commit7b4385abfe897809f559ce2416a30a53ed4846e0 conclusa con successo:153gruppiSIM,38nativi e1demo watchdog, oltre a build board e verifica del suo payload. I dieci gruppi locali normali/sanitizzati restano verifiche selezionate distinte.

Nuovo riferimento fisico con baseline343/0.0.0 in Idle1, programma vuoto, righe libere, nessuna matrice/peerCAN/radio:600,277s e60,006s senzaFlow,301campioni, CPU media73,4950%, minimo68%, massimo74%, mediana/p9574%. Segmento continuo superato, nessuna riconnessione automatica, archivio515 invariato. Il criterio sotto5% resta non superato. Non sovrapporre questi numeri al precedente confronto Safe4 o ai contatori per core del candidato0.6.0.

[Manifest dei gate e del riferimento](evidence/2026-12-18-empty-slot-copy/pre-trial-gates.json). Il confronto della0.8.0 sulla scheda è stato avviato dopo questi gate; esito, beneficio CPU, risorse dinamiche e qualificazione restano da documentare. Nessuna adozione su main. La diversa proposta a maschere resta in attesa di conferma; non implementarla per deduzione.

## Primo avvio fisico della candidata

OTA iniziale0.0.0→0.8.0 completata senza debugger:2813ACK,Begin38,951s/limite60s,End25,735s/limite30s, trasferimento totale626,873s. Mantenuta la stessa connessione USB attraverso il boot; osservata la notifica positiva e60,109s inIdle1, programma vuoto, righe libere e archivio515 invariato. Nessun testo watchdog nel preambolo di questo avvio. Non equivale alla correzione o spiegazione del distinto errore osservato sulla0.7.0/SDKSize.

Journal SDK letto:slot0/seq9/VALID, fallbackslot1/seq8/VALID. Immagine selezionata riletta dalla flash eSHA256identico al payloadc2c0555e. Eseguito normale reset SDK dopo la lettura; quindi avviato il confronto continuo della candidata con lo stessoIdle1, sottoscrizioni e programma vuoto del riferimento. [Manifest dell'avvio e readback](evidence/2026-12-18-empty-slot-copy/initial-healthy-ota.json).

La misura candidata600s+60s senzaFlow è ancora in corso al momento di questa nota. Non estrapolare i primi campioni né chiamareSDKVALID «qualificazione completa». CPU per core, RAM/stack e prova contatore/recorder rimangono passi successivi distinti. Nessun criterio originale o intero ticket chiuso; nessuna adozione su main.

## Esito successivo: candidata non adottata

Confronto completato:600,317s+60,005s senzaFlow sulla0.8.0,CPUmedia74,0399% contro73,4950% del riferimentoIdle1. Nessun beneficio dimostrato; non promuovere questo ramo su main come ottimizzazione riuscita. PrimoOTA sano,SDKVALID/readback e continuità non sostituiscono il requisito CPU, che resta fallito.

Diagnosi separata:core0medio99,03%,core1medio45,36%; snapshotRAMinterna23531B liberi(inclusoRTC7788B, sottoinsiemeDMA/8bit15743B),PSRAM105412B. La somma delle dimensioni dei pool registrati comprende una riserva annidata e non equivale a memoria fisica disgiunta. Prefissi intatti delle16pile conservati nel manifest; picchi/leak/frammentazione non qualificati.

Stessa fixturecontatore:100valori consecutivi nel recorder,61osservati nello streamFlow;373..2684µs di ritardo,61/100oltre1ms. Nessuna qualifica del requisito originale. Sensori interniGOOD/timestamp avanzanti osservati,Stop/Delete e cleanup passati,archivio515invariato. Dopo debugger eseguiti normali resetSDK/readbackesatto e60s stabili della0.8.0.

[Manifest completo](evidence/2026-12-18-empty-slot-copy/physical-trial-summary.json). Il [rapporto finale su main](https://github.com/andreapiccini/spaghettilab-community/blob/main/firmware/tools/CPU_EMPTY_SLOT_COPY_2026-12-18.md) contiene limiti e campagne aggiornate. Ripristino della baseline343avviato, ancora da confermare al momento della nota. Nessun nuovo criterio originale chiuso. L'ottimizzazione a maschere rimane in attesa di conferma; questo esito non la autorizza.
