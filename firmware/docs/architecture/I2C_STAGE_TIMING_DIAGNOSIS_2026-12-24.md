# Misura delle due transazioni e del ritorno in CPU

Andrea richiede esplicitamente misure separate delle due transazioni e dell'attesaCPU, con diagnosi/correzione autonoma, soglie invariate e prove brevi prima dell'ora. Fase attuale: sola strumentazione privata temporanea, non una nuova politica operativa.

La priorità6 ha fallito l'ora a456,4s; riferimento568cf/priorità4 ripristinato. Claude-061 propone matrice radioOFF/Wi-Fi/BLE/entrambe e nessuna cattura. Concordiamo di non passare a24 e di non modificare retry/doppiafailure. Le durate del wrapperI2C comprendono hardware,driver,IRQ e dispatch: non chiamarle tempo puro sul filo.

Profilo diagnostico opzionaledefaultOFF: timestampinizio/fine per ciascuna chiamataSDK e intercettazione delle sole notifiche di completamentoI2C/ritorno del worker mediante wrapper di link ai percorsiFreeRTOS già esistenti. Nessuna modifica al codiceSDK, ai valori di ritorno o alle funzioni operative. IlwrapperISR usa solo metadati inDRAM e timestampIRAM; nessun payload/chiave/stack utente letto o loggato.

Per chiamata: inizioSDK,ingressoattesa,notificaISR,ritorno alworker,fineSDK. La differenza notifica→ritorno misura ritardo di dispatch più codaISR/overhead di ritorno, **non un tempoCPU puro**; inizio→notifica include preparazione,trasferimento e latenzaIRQ, **non solo tempo sul filo**. Se la prima notifica precede l'identificazione della coda, il campione è marcato non associato e non genera stime inventate. Slotattivo e confermaISR sincronizzati; ultimoerrore conservato prima che lo sovrascriva una coppia buona. Registrare anche esitoSDK prima del rifiuto3ms.

Budget: al massimo192Bstatici interni e1KiBIRAM di sola diagnostica, nessun task/coda/stacktask/pin/periferica/timer nuovo. Profilare e dichiarare l'overhead: il dato diagnostico non è qualifica prestazionale finale. RecuperoSAF-04 eOTA ordinari; no halt durante le catture. Il profilo di prodottoOFF non ha wrapper.

Restano priorità4,SDKconfig,3ms,150ms,100msperiodo,20msretry,duefailure,10msrefresh,clock,watchdog,API/ISA/Flow,ownership e capacità. Nessun recupero forzato. Matrice fisica60s, con esiti negativi conservati; nuova ora soltanto dopo una correzione con beneficio misurato e controlli pertinenti. Una modifica operativa che allarghi questo perimetro richiede un piano distinto: non adottare modifiche non dimostrate o nuovi limiti per far passare il banco.

## Estensione privata: tempo senza CPU

La prova d3ec5ab8 interrompe il carico dopo39catture/19,2s per PWR. Ultima coppia registrata3106us conSDKOK:2606us tra ingresso e attesa evento nella prima chiamata, poi10us di risveglio. Il task interrotto all’IRQ è radio_wifi3, schedulerRUNNING; questo non identifica chi occupava laCPU prima dell’IRQ. Nessuna adozione o qualificaora.

Misurare ora il tempo durante il quale il worker interno non è il task corrente, tramite wrapperIRAM privato di vTaskSwitchContext: chiamare sempre esattamente una volta la funzione originale; osservare soltanto core0 e la coppia attiva. Sommare gli intervalli fuoriCPU per ciascuna chiamata e contare i cambi; nessuna decisione scheduler nuova, nessun accessoTCB o payload. Questa misura comprende sia attesa hardware sia preemption: sottrarre dal tempo totale fornisce una stima del tempo in esecuzione (comprendeIRQ), non un WCET né un tempo sul filo. Il wrapper resta nel solo profilo diagnostico; nessunSDKsource cambiato. Budget privato massimo256B statici, nessun nuovo task/stack/coda; auditIRAM e60s fisici prima di scegliere una correzione. Conservare soglie/priorità/frequenze e recuperoSAF04 ordinario.

La misura344abc74 completa117catture/60,193s senza trip ma registra10failure/10retry cumulativi: ultima coppia3542us, prima chiamata3100us con2285us fuoriCPU, seconda395us con112us fuoriCPU. Si aggiungono massimo intervallo fuoriCPU e identità del primo task scelto in quell’intervallo (non attribuzione completa di tutto l’intervallo). Budget privato totale256B mantenuto. MetadatiTCB letti solo dopoStop/Delete, confermando appartenenza alle listeRTOS prima di leggere nome/priorità; nessun payload o stack. Questa è diagnosi, non nuova correzione.
