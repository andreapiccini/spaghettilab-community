> **Esito qualificaPower:** [rapporto finale](I2C_PAIR_URGENT_HOUR_2026-12-24.md):SUPERATA per questo carico,3604.6s/719catture;Power[0, 0],guardiaTrue,rollbackFalse. Owner106porta chiusa; questo esito prevale sullo statoIN CORSO storico sotto.

# Diagnosi fisica delle latenze I²C — 24 dicembre 2026

Stato: **correzione con beneficio fisico verificato nelle prove brevi; nuova qualifica di un’ora IN CORSO, nessun PASS anticipato**. La priorità6 ha già fallito e non è adottata. Queste prove usano priorità4, clock240MHz, limiti3000µs/150ms e tutte le protezioni precedenti. Profilo temporaneo, non release.

## Banco e lettura dei numeri

Una Backbone30962499065124, USB, senza dispositivi/carichi esterni; VM10/20ms e catture alternate ADC1000campioni/digitali15000campioni. RadioREADY indica entrambe inizializzate, non traffico dati simultaneo TCP/GATT. Stop/Delete prima di qualunque osservazione debugger; nessun halt nella finestra funzionale. Le catture senza sorgente esterna non qualificano accuratezza dei segnali.

I contatori sono cumulativi dall’avvio e comprendono inizializzazione/intervalli tra prove: **non sono failure al minuto**. Il debugger dopo il test può perturbare il campione successivo. I timestamp della notifica indicano la consegna dell’eventoISR, non l’istante esatto del fronte sul filo. Il tempo fuoriCPU comprende attesa hardware e preemption; il residuo in esecuzione comprende gliIRQ e non è un conteggio esclusivo delle sole istruzioniI²C. Nessuna nuova misura CPU percentuale percore.

| Immagine | Carico | Risultato breve | Contatori osservati |
|---|---|---|---|
|1b4eaa26, solo timestamp|radioOFF|133catture/60,177s, nessun trip|13failure/13retry|
|1b4eaa26|entrambeREADY|118/60,094s, nessun trip|25/25 cumulativi|
|c70e08e9, normale riesameRTOS alla notifica|radioOFF|133/60,332s, nessun trip|2/2|
|c70e08e9|entrambeREADY|118/60,075s, nessun trip|11/11 cumulativi|
|d3ec5ab8, metadati task all’IRQ|entrambeREADY|**fallisce**,39catture/19,200s, protezionePWR|8failure/7retry dopo finestra; campione successivo al trip|
|344abc74, misura fuoriCPU|entrambeREADY|117/60,193s, nessun trip|10/10|

Un minuto senza trip non dimostra l’eliminazione dei timeout né autorizza il tag. Le versioni diagnostiche differiscono leggermente per overhead: il confronto è indicativo, non una distribuzione statistica controllata.

## Separazione delle due chiamate

Sul campione1b4eaa26 senza radio: coppia4006µs, entrambiSDKOK. Prima chiamata2019µs, seconda1933µs. Attesa fra notifica e ripresa1090+1730=2820µs; nel campione quieto9µs per chiamata. Il normale riesame dello scheduler migliora ma non elimina il fenomeno.

Con radioREADY, un altro campione1b4eaa26 mostra3548µs **prima** dell’attesa evento nella seconda chiamata; il ritardo non è sempre nel solo risveglio finale.

Sul campione344abc74: coppia3542µs, SDKOK. Prima chiamata3100µs, di cui2832µs prima dell’attesa evento e2285µs complessivi fuoriCPU in due intervalli; seconda395µs con112µs fuoriCPU. Le notifiche dopo ingressoattesa arrivano in125/124µs, e la ripresa in12/11µs. Occorre identificare chi causa la pausa, senza aumentare soglie né cambiare significato ai timestamp.

## Ripristino e continuazione

Dopo il tripd3ec5ab8: Stop/Delete, soli metadati con righe in modalitàFREE, radioOFF e recuperoSAF04 ordinario verificato; nessun force unlock. Ultimo profilo in sperimentazione sotto flagdefaultOFF. Nessun main/tag/release/eFuse/erase.

Piani prima del codice in `docs/architecture/I2C_STAGE_TIMING_DIAGNOSIS_2026-12-24.md` e `I2C_COMPLETION_RESCHEDULE_2026-12-24.md`; registro condivisoCODEX-092/093/094. Proseguire con una correzione mirata, screening60s; soltanto dopo beneficio concreto e controlli pertinenti ripetere l’ora.

Dati in `tools/evidence/2026-12-24-i2c-stage-diagnosis/`; non pubblicare private log, credenziali, chiavi o immagini locali.

## Identificazione dell’intervallo più lungo

5fd5db58:117catture/60,135s, nessun trip,9failure/9retry cumulativi. Ultima coppia5041us SDKOK. Prima4033us con3253us fuoriCPU, massimo2407us iniziato dal taskSDKwifi23;seconda970us con652us fuoriCPU iniziato dal sampler4. Il primo task scelto non attribuisce tutto il buco a quel solo task. I metadati dei nomi sono stati letti soltanto dopoStop/Delete, confermando appartenenza alle listeRTOS; campioni non in finestra.

Correzione locale successiva pianificata in `docs/architecture/I2C_PAIR_URGENT_LEASE_2026-12-24.md`: precedenza limitata alla coppia interna, recuperiSDK con ritorno alla priorità normale; soglie e timestamp invariati. In prova, nessun beneficio dichiarato prima dei dati.

## Correzione circoscritta e controlli brevi

La sola coppiaPower interna viene eseguita temporaneamente a24, poi il worker torna a4; durante l’attesa hardware lascia libera laCPU. I cicli di recuperoSDK osservati richiamano il getterRTOS: il guard privato restituisce4 dopo il lease1000us, mantenendo timeoutSDK50ms/errori/reset. Il lease non è una garanziaWCET generale né un timerISR; cortoSDA/guasto fisico delbus resta da provare. Nessuna modifica delle soglie, timestamp, frequenze, stack, buffer, clock o altre priorità. Piano e limiti inI2C_PAIR_URGENT_LEASE_2026-12-24.md.

- feb0a39f con osservazione: prima finestra senza errori,703coppie osservate dall’avvio,0fault/0retry; base4 e owner0 dopo prova. Timer32595attese:48,321usmedio/max467us,zeroearly/oltre+1ms.
- d2419a10 senza observer di code/scheduler e senza normale-yield sperimentale:60s con radioREADY/catture,0failure/0retry. Guardselftestfisico all’avvio PASS:un ciclo privato1500us,senzaIO,verifica deboost del getter; contatore pulito prima dell’uso reale. Non è un sensore guasto simulato né misura elettrica.
- Timer della variante alleggerita:33791attese da1ms,extra41,495usmedio/max582us,zeroearly/oltre+1ms.
- TCP autenticato conBluetoothREADY:60,005s e3×15000campioniADC,completato; successivi metadatiPower ancora0failure/0retry,0expiryreali,owner0,prioritàiniziale4.
- TentativoGATT:setupBLE fallito prima dell’autenticazione, nessun datoGATT trasferito in questa variante. Il Mac risulta bloccato e laUI di abbinamento non accessibile; nessuna modifica alla sicurezza o tentativo di sblocco manuale. Non dimostra una regressione né un PASSBluetoothdati: riprovare al ritorno con Mac sbloccato. DriverBLE READY nelle altre prove.

RAM statica totale rispetto682e:+136B eIRAM+256B; rispetto al riferimento568cf il costo statico aggiuntivo è circa24B. Le altre differenze derivano dai profiliRAM già approvati. Nessuna nuovaCPU percore o misura del margine stackglobale dedotta da questi valori.

Qualificaora su d2419a10 avviata dopo i controlli:stesso carico storico, cattura circa ogni5s, nessun debugger nella finestra. Non confondere le provebrevi intense con la cadenza della durata. Rootlocale work/v1-i2c-pair-urgent-lean-2026-12-24, ownerUSB106, porta già aperta: non lanciare altri client. Controllo finale e ripristino568cf ordinario già predisposti; interrompere con STOP_REQUESTED. Nessun tag/main/release.
