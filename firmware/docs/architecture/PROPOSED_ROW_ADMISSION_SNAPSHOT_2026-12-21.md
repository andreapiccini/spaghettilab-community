# DEC-ROW-ADMISSION-SNAPSHOT-20261221 — proposta da confermare

**Approvata il21dicembre2026:** risposta esplicita «Approvo il piano per le righe». Implementazione da eseguire nel perimetro sotto; variante defaultOFF e confronto fisico prima di adozione. La fase2 della sonda è già approvata ed eseguita; questa proposta funzionale modifica un contratto di lettura traScheduler eRowManager e richiede una nuova conferma. Nessuna delega a cambiare la sicurezza o rimuovereD85.

## Requisiti e prova

TIM-01/TIM-02/TIM-03, VM-05, SCH-04, ROW-02/ROW-04, C1/C3/D85; reference/11_implementazione/contesti_esecuzione.md, macchine_a_stati/interfacce_blocchi/schede_componenti, reference/12_backlog/backlog_e5_righe_sicurezza.md e capitoli di sicurezza/alimentazione pertinenti. Verificare i percorsi effettivi nei ticket portabili prima del codice.

SullaB solaUSB, immaginee8294575,boot222,1000campioniON con calcolo concorrente, invalid0/canceled0. Per la scadenza65935175, campione592: ingresso effettivo65934243(−932µs), armamento completato65934528(−647µs),IRQ65935167(−8µs),Ready65936225(+1050µs),inizioVM65936288(+1113µs),letturadopo65936381(+1206µs). UltimoIRQ fresco/coerente nella finestra, non certificazione formale della generazione. FaseIRQ=scheduler4, faseinizioVM=checkpoint13.

Stessa scadenza e campione:intervallo attorno al mutex dirow_manager_detach_status da65935273(+98µs)a65935823(+648µs),550µs. Include eventuali interruzioni/descheduling/sonda, non550µs esclusivi di contesa e non prova del proprietario bloccante. Restano402µs da fineintervallo aReady,63µsReady→inizioVM e93µsinizioVM→lettura. Il timer in questo campione non è il contributo dominante; nemmeno il solo lock spiega tutto. Gli esiti non qualificano una garanzia generale1ms.

## Modifica proposta, minima e fail-closed

Aggiungere un riepilogo atomico32bit del **medesimo risultato attuale** di detach_status (HAL_BUSY sebarrier oVPORTnonIDLE,altrimentidetach_error) e una query **soloRuntime** perScheduler. Le query generiche da altri contesti continuano a usare il mutex e le strutture esistenti. Non leggere direttamente senza lock tre campi ordinari: Comm scrive anchevport.stage nelcommit, quindi sarebbe una race.

Pubblicare il riepilogo nei percorsi esistenti che cambianobarrier,vport.stage,detach_error, mantenendo mutex e macchine a stati come ora. Stato iniziale non ammette l’esecuzione. PubblicareBUSY prima che una nuova operazione possa diventare osservabile; pubblicareERR_OK soltanto dopo tutte le verifiche di isolamento/commit richieste. Durante le transizioni un eventuale valore conservativoBUSY è ammesso, un vecchioOK che aggira la barriera no. Errori sticky, priorità traBUSY/errore, gestionebarrieridempotente, recovery e invalidazioni restano quelli della funzione attuale.

Prima del codice inventariare tutti gli scrittori:detach_rows/finish, selezioneVPORT/failure/verify/commit, recovery, inizializzazione e callbackComm. Il riepilogo è pubblicato sotto il lock dei dati; la letturaRuntime acquire è coerente come valore singolo, non autorizza accesso senza lock agli altri dati. Nessuna cache periodica, nessun refresh opportunistico inScheduler, nessuna memoria per riga o riduzione delle16righe/32contesti. Se non è dimostrabile la completezza dei punti di pubblicazione, fermarsi e rivedere il piano.

SoloScheduler sostituisce le proprie chiamateD85 con la queryRuntime equivalente, mantenendo tutti i punti e tutte le condizioni di ammissione. Runtime resta proprietario diVM/righe; nessun programma/callback nell’ISR. I comandiFlow restano nel percorso esistente e al confine del turno. Nessun cambiamento a Safety/I2C, isolamento effettivo, readback, alimentazione, cleanup/watchdog, clock240MHz, timer o capacità. Healthatomic resta esperimento separato, tenuto costante nel confronto e non adottato tacitamente: da sola non ha risolto né dimostrato vantaggio di calcolo.

## Scope e alternative

File:row_manager.c/header,Scheduler, CMake conSBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT defaultOFF, relativi test/documenti. API interna nuova Runtime-only, fallback alla query esistente con flagOFF. Nessuna dipendenzaSDK sopraHAL, nessun formatoISA/Flow, protocollo, flash o migrazione. Lasciare mode_manager e gli altri moduli invariati: se emerge un altro blocco, misurarlo e presentare un altro piano, non convertire indiscriminatamente i lock.

Alternative: conservare il lock mantiene il costo osservato; saltare o rallentareD85 indebolisce una condizione funzionale e non è accettato. Allargare tolleranze, alzare priorità, sostituire tutti i mutex, separareRuntime o leggere campi nonatomici daComm non sono inclusi. Il riepilogo atomico è scelto per evitare il blocco soltanto su questa lettura, conservandone l’esito di sicurezza.

## Budget e collaudo

≤16Bstatici nuovi, zero heap/task/code, frame≤+256B e testo totale≤24KiB rispetto25d53. Restare nei512Bstatici totali (fase2attuale464B); mostrareIRAMseparatamente,heapiniziale≤4096B invariato. Usare load/store32bit allineati senzaRMW, verificando codice reale e mantenendo -mdisable-hardware-atomics e ogni protezioneSDK. Nessun ampliamento dei budget per far passare il candidato.

Test mirati normali/ASan e defaultOFF: equivalenza dei risultati nei passaggi reali di detach/VPORT/recovery/errori, nessunOK prematuro, reingresso/idempotenza/barriere multiple, readbacknonconfermato, erroresticky/commitfallito, annullamento/Stop/Swap e rifiuto dell’esecuzione finchéD85nonè soddisfatta. Coprire anche il contributoComm al riepilogo: nessun modello che presumeRuntime unico scrittore di tutti i campi. Questi sono controlli di correttezza, non latenzaMCU.

BuildSDK/config/protezioni/frame/IRAM/checksum/budget prima dell’OTA. BancoB invariato, stesso programma/flag/carico di e8294575 salvo il nuovo esperimento:60s (30sondaOFF+30sON),1000campioni per fase e costo di calcolo dichiarato, riferimento riusato con boot diverso. Nessun debugger durante le finestre; snapshot dopoStop/Delete, invalid/canceled e correlazione verificati. Solo un beneficio fisico con guardie conservate permette di proseguire versoadozione; gli outlier e un peggioramento del lavoro utile non vanno nascosti. Se la prova non migliora, flagOFF e nessuna promozione.

Se si ottiene un risultato valido, qualificaVM07originale600eventi/60s e prove1ms/10ms/100ms/multiscadenza/lifecycle al consolidamento, non chiusura automatica dei256criteri. Ripristino25d53 esatto/SDKconferma/60s+comandi/programma10s/StopDelete,16righe isolate,livelliINFO/USBchiusa. Nessun erase/eFuse/dumpRAMNVS pubblicato, nessun tag/main.
