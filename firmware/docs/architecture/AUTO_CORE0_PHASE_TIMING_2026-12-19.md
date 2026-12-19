# DEC-CORE0-PHASE-TIMING-20261219

Diagnostica temporanea nella delega CPU/RAM confermata dall’utente. CTX-01/CAN-01/LOG-01. Dopo quattro candidati recenti non selezionati, prima di altre modifiche funzionali individuare dove passa il tempo. Riferimento mantenuto d02116b, diagnostico CPU ON0aa08206, ultima misura56,7537/37,5886%. Nessuna deroga a protezioni o limiti operativi.

## Sonda e significato dei dati

Sotto il flag diagnostico CPU già esistente, default OFF, campionare un giro ogni32 con la base monotona `hal_time_us`. Un gruppo locale a Entry misura `can_bridge_round`, `topology_discovery_round`, `power_can_round`, dopo l’attesa della coda. Un secondo gruppo privato al bridge misura clock, ricezione, segnali, identità, pending e TX, senza spostare i blocchi originali o i loro lock. Nessun puntatore attraversa i moduli; nessuna nuova API. Due contatori per i giri totali e campionati e le somme dei tempi; nessuna scansione aggiuntiva delle tabelle.

Sono **tempi trascorsi campionati**, inclusivi di eventuali attese di mutex, interruzioni e preemption: non percentuali CPU pure delle funzioni. I valori esterni/interni sono annidati e non vanno sommati. La CPU reale per core/task rimane misurata con gli osservatori FreeRTOS già qualificati. Il confronto serve a scegliere il prossimo percorso da esaminare, senza attribuire tutto il suo tempo a calcolo CPU. Il tempo di dispatch dei frame e l’attesa della coda restano fuori dai tre span esterni e vanno esplicitati, non assegnati ad altri moduli.

## Risorse e record

Strutture solo CAN-owned, senza nuovi lock: gruppo3span massimo48B e gruppo6span massimo72B, oggetti per120B, sezione statica con allineamento al massimo144B, soltanto con CPU profile ON. Zero nuovo heap, task, coda o stato persistente. Con OFF entrambi esclusi; verificare oggetti e sezioni, non aumentare stack allocati. Frame esistenti al massimo+32B, nuovi helper al massimo96B e incremento annidato massimo160B, senza compromessi su watchdog/assertion/SDK.

Aggiungere in definitions/system.yaml tre messaggi sistema non usati0xF07D–F07F e rigenerare l’enum, senza modificare prodotti generati a mano. Nessun cambiamento ai16byte dei record o al protocolloFlow. F07D: arg0=sequence*2+group (0Entry,1Bridge), arg1=elapsed_us. F07E: giri totali e campionati per la finestra; segue il relativo header, prodotto nello stesso contesto CAN. F07F: arg0=sequence*16+group*8+phase, arg1=somma wall_us campionati. Sequenza27bit con rollover, span e somme limitati agli int32; in caso overflow span0 o payload negativo invalida la finestra, mai interpolare.

Ogni gruppo riporta circa ogni2s, soltanto dopo un giro campionato; la temporizzazione dei servizi non cambia. Totale13record/2s, circa104B/s di record, oltre al profilo CPU corrente. Dati di avvio e riscaldamento separati da60s attivi; parser controlla sequenze, gruppo, numero di payload, conteggi, boot e perdite. LivelloINFO del sorgenteCAN deve essere già abilitato: non cambiarlo silenziosamente.

File: app/entry/contexts.c, middleware/can_bridge/can_bridge.c, definitions/system.yaml e relativo enum generato; tools/can_phase_decode.py per leggere i record. Rispettare i moduli e i confini esistenti, nessun framework pubblico. Le chiamate di log avvengono fuori dai lock originali. Il campionamento aggiunge pochi timestamp ogni32giri, non timer o ISR.

## Qualificazione del costo e ripristino

Questa è una sonda di banco, **non un’ottimizzazione da far entrare nel prodotto senza risparmio**. DefaultOFF e zeroRAM aggiuntiva con OFF; il limite120B ON è un’eccezione diagnostica esplicitamente registrata prima del codice, nel perimetro di test autorizzato. Prima del flash: audit SDKconfig identico, statiche/stack, immagine/ISR e compilazione degli oggetti OFF a confronto del riferimento. Dopo caricamento protetto, stessa B/USB sola/240MHz/EMPTY/nopeer e60s fisici con gli osservatori precedenti attivi. Confrontare CPU percore e integrità; sonda utilizzabile soltanto se l’aumento non supera1punto per ciascun core, i dati sono completi e nessuna nuova anomalia/perdita/reset compare. Non interpretare un eventuale calo da layout come ottimizzazione funzionale della sonda.

Se costo/dati non passano: ripristinare0aa sulla stessa connessione, conservare l’esito e rimuovere i soli cambi diagnostici non qualificati. Nessun secondo flash cieco dopo timeout. Se passa: mantenere ON soltanto nella sessione, estrarre tempi per decidere il prossimo candidato e usare questa stessa sonda/riferimento per confrontarlo; ogni ottimizzazione funzionale entra soltanto se migliora il consumo misurato e passa i controlli pertinenti. OFF e consolidamento al termine della sessione.

La rete fisica, pieno carico, tutte le funzioni del firmware, nuovaCI e riletturaSDK/journal restano aperti. Non dichiarare nuovi slot/seq o immagine esatta riletta fisicamente. Decoder e controlli host verificano integrità dei dati e regressioni, non simulano un risparmioCPU. Fonti: contesti_esecuzione, interno_4_ponte_can, interno_14_salute_diagnostica, dati_9_tabelle_sistema e schema dei record/diagnostics esistenti.

## Esito R1

Dati completi ma sonda respinta per costoCore1 +2,7302punti (Core0 +0,8825). Ripristinato0aa, confermaOTA osservata. Non mantenuta come strumento qualificato; proseguire con [R2 più leggera](AUTO_CORE0_PHASE_TIMING_R2_2026-12-19.md), conservando log e fallimento.
