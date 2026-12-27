# DEC-TIMER-PAIRED-STAGES — diagnosi prima di altre ottimizzazioni

Andrea richiede di individuare dove nascono i picchi per intervenire in modo mirato. Sonda temporanea autorizzata nella delega sul timing; nessuna correzione funzionale in questa fase. Ticket SB-20/FW-TIM-100US. Riferimento normale63a96de5, sorgente8f257bf.

## Domanda e osservazioni

Le sonde precedenti distinguono stalli e interruzioni ma non localizzano ogni passaggio nello stesso evento. Registrare per ogni attesa: target, ingresso IRQ, fase/istruzione interrotta, confini successivi, programma pronto e primo clock originale della VM. Conservare gli8picchi maggiori con32marcatori ciascuno e aggregati per fase. Usare CCOUNT240MHz per intervalli corti e timestamp µs per coerenza; unsigned subtraction gestisce wrap32. L'originale time_now viene letto PRIMA del collettore. I tempi delle fasi includono stalli, IRQ e sezioni critiche: non sono CPU esclusiva e non provano da soli un cachemiss o un mutex lungo.

## Risorse e contratti

Flag SBB_DIAG_TIMER_PAIRED_STAGES OFF di default e nelle preset. Solo Runtime scrive le tracce; IRQ pubblica parole32allineate con sequenza,senza log,allocazioni,lock,nuovaIRQ o VM. Reset al Load dopo cancellazione vecchi timer; stop al Delete preserva report immutabile. Fasi Entry,checkpoint e singolo opcode prima dell'esecuzione identificato con PT/PC. Nessun programma,servizio,priorità,clock,lead64,soglia,capacità o protezione cambia. Stati diagnostici ≤4096B; IRAM selezionata ≤8192B,codice+literal+padding e callback intera compresi. Per far entrare la sonda è ammesso solo nella diagnosi spostare hal_queue_receive/context_task inFlash; Runtime usa hal_runtime_receive. Dichiarare ogni collocamento diverso e non equiparare questa distribuzione al firmware normale.

## Controllo dell'osservatore

Stessa immagine: loglevel31ERROR0 disabilita la registrazione al Load; INFO2 la abilita. Le impostazioni sono ripristinate. Una finestra60s OFF e una60s ON,stesso pacchettofd32c056,due radioREADY e osservazioneCPU1Hz. Confrontare con63a e conOFF:se il disturbo cambia sensibilmente media/distribuzione,usare il risultato per localizzare intervalli,non come nuova prestazione normale. Conservare overflow,unmatched,incoerenze ed early; non ricostruire o interpolare marcatori persi.

## Lettura e ritorno

Dopo Stop/Delete e radioOFF,leggere soltanto il report congelato via debugUSB mirato all'UID1c2904c21524,senza breakpoint,funzioni firmware,stack,chiavi o payload. Preparare prima il ripristino63a. Nessun test dopoJTAG fino a nuovaOTAprotetta con confermaSDK;guard10s finale. I dati servono a scegliere un intervento successivo sulla fase dominante,con motivazione separata. Nessun bootloader/QE/eFuse,erase o main/tag. SeUSB non risponde,un solo recupero documentato e arresto dei test dipendenti.

Budget stack diagnostico aggiuntivo massimo512B,da verificare sui frameELF prima del caricamento; nessuna dimensione di stack modificata. Sono32marcatori per ciascuno degli8picchi,non16; dati complessivi entro4096B. La sequenzaIRQ è pubblicata per ultima dal soloISR Core1; un campione interrotto durante il marcatore è scartato se non coerente. Non serve un nuovo hook del contextswitch per questa prima localizzazione: gli intervalli includono eventuali sospensioni e non separano ancora costo CPU/stall/IRQ.

R2noncaricato:8333B selezionati oltre8192. Ridurre la sonda,non il limite: prima localizzazione per fase ePT in esecuzione,senza marcatura a ogni opcode oPC. Quest’ultima sarebbe un secondo passo soltanto se la VM risultasse dominante. Conservare ingressocheckpoint,uscitadrain,pre/postack e ready hardware,ma eliminare confini ridondanti postwake/postframmento. Il significato della traccia è coarser dichiarato,non una istruzione esatta. La modalitàOFF mantiene lo stesso codice e collocamenti della modalitàON.

R3noncaricato:8229B. R4 raggruppa soltanto i cinque scalari diagnostici in una struttura di parole32allineate,per ridurre accessi e literal duplicati. Nessun marcatore ulteriore rimosso,stessa RAM e stessa politica. Tutti i fallimenti di budget rimangono salvati,nessun dato hardware ricavato da build non caricate.

Lettura congelata: se il backend richiede halt, leggere blocchi di massimo512B, con guard50ms e ripresa fra blocchi,più i32B dell’hashELF per identità. Il programma è vuoto e il reportFrozen rimane immutabile fra letture. Preparare ripristino normale prima di ogni accesso aldebug; nessuna prova funzionale dopoJTAG fino aOTAprotetta confermata.

R4noncaricato:8201B,9oltrecap. R5 raggruppa anche i cinque scalari diagnostici dell’IRQ in una struttura di parole32; sequenza pubblicata per ultima e stessi controlli. Nessun ulteriore marcatore eliminato,nessun aumento del tetto.

R6 diagnosi mirata dopoR5:5degli8massimi ricadono inMeter,unoDebug,unoRow,unoRegistry; ready→clock circa6µs. Nel picco70µs si osserva un ack che ritorna mentre il target sembra ancora futuro,seguito da altre manutenzioni. Aggiungere solo un bit per evento quando il ramo legge remaining>lead64,senza modificare la decisione,più confini capture/recorder/frequency e queue read nei soli chiamantiRuntime. Nessuna sonda globale del mutex e nessun nuovo lettoreCore0. La coda generica restaFlash nella diagnosi: non attribuire da questi numeri il costo esclusivo originale né promuovere ottimizzazioni prima di confronto normale. Versione report2,bit4 documenta il ramo earlyack,non èerrore di coerenza. Budget4096/8192 invariati.

R6noncaricato8201B. R7 mantiene invariato il confronto64bit del firmware: per il solo bitdiagnostico usa la parte signed32 del restante,nel banco1ms sempre entro±2^31µs, e raggruppa ackSequence con i metadatiIRQ. Non è una modifica della guardia reale. Aggiunto contatore eventi earlyack nel reportFlash dopo il clock,non nel percorsoIRQ. Report2932B,versione2; nessuna struttura di produzione alterata. I marcatori mancanti sono invalidi espliciti.

R7noncaricato8193B,unbyteoltrecap. R8 conserva tutti i punti e sostituisce soltanto gliID diagnostici privati902/903/905 con22/23/25,immediati più corti sul processore. Nessun punto temporale rimosso; versione2 e contatore earlyAckEvents in coda al report.
