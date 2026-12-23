# RMT, RAM e CPU — 22 dicembre 2026

Banco: una Spaghetti LAB, sola USB, senza matrice, dispositivi esterni o peer CAN. Screening fisici brevi, non qualifica universale. Nessuna promozione main/tag/release.

## Memoria e timer

Pool RMT per canale, 16 descrittori e capacità invariati: circa 20 KiB interni recuperati. Dopo uso Pulse, con retry Power: 24819 B ordinari contro4483 B del controllo, RTC7788 B separati, PSRAM162748 B liberi su2097132 B. Nessun dato sul massimo blocco contiguo.

Pool senza retry: due prove 60 s, medie extra43,076 e43,015 µs, massimi707 e318 µs, nessun anticipo o oltre+1ms. Andrea accetta circa4 µs medi per il recupero RAM. Pool+retry: una prova media39,277 µs, massimo476 µs; non prova che il retry migliori la latenza normale.

## Esiti conservati

`pool/pulse-rx` conserva la prova fallita: timeout e richieste ripetute troppo ravvicinate, HAL_BUSY e successiva riga bloccata. `pool/rx-fault-metadata`: canali rilasciati, causa Safety PWR_READING_FAILED; causa iniziale non attribuita. `control410` conserva controllo con stesso timeout/busy e prove solo INPUT.

`retry` conserva prova negativa attesa senza correzione, test host della correzione e campagna fisica:10 sessioni,30 RX ammessi con timeout atteso senza segnale, pulizia corretta. Diagnostica fisica Power:3 fallimenti isolati,3 retry rapidi, successiva lettura valida; origine errore ancora da distinguere. Restano invariati 10Hz nominali, soglia150ms, due errori e limite3ms; nessuna deroga a errori persistenti/timeout lunghi.

## CPU strumentata

Finestre complete dei contatori Idle RTOS per core, non percentuali ricavate dalla media Status.

|Profilo|Core0 occupato|Core1 occupato|
|---|---:|---:|
|Riferimento prima Pulse|40,79%|26,68%|
|Riferimento dopo Pulse|44,72%|26,27%|
|Idle wait candidato prima Pulse|42,44%|27,18%|
|Idle wait candidato dopo Pulse|42,07%|26,84%|
|Candidato carico composito|65,75%|96,07%|

Il confronto diretto postPulse migliora Core0 di2,66 punti; differenza a freddo1,65 punti. Incremento post/cold OFF+3,93, ON−0,37 punti: indizio del costo rimosso, non misura esatta di4,30 punti.

Carico composito nuovo: VM periodica1kHz con pubblicazione1Hz, dieci acquisizioniADC DMA1000campioni10kS/s e trasferimento USB;60s,58,929281s validi,61391 incrementi, tutte acquisizioni e cleanup corretti. Non è identico al carico storico, non misura la latenza del timer, non garantisce accuratezza analogica né margine sufficiente diCore1. Nessuna prova CAN o distribuita.

## USB e provenienza

Upload ac055 concluso ma prima riconnessione fallita: risultato originale non sovrascritto. Dopo scollegamento utente, boot394 e identità pubblica ELF7a419fca0910306440fa91f0fe32f7bd36097a27e6347f103f97eebba47d0126 corrispondente aac055, startup completo/guard disarmato, worker non creato. Nessuna conferma SDK forzata; messaggio SDK non osservato in quella installazione. `cpu-candidate/result.json` distingue esplicitamente recupero da ricevuta installazione.

Finale senza osservatori7adc in verifica separata: leggere il checkpoint corrente e i risultati finali, non inferire esito dalle compilazioni.

## Finale7adc, senza osservatori CPU

Installazione confermataSDK; timerpostPulse34747campioni mediaextra43,565µs,max900µs,0early/over1000; VM07 600/600,max497µs;32contesti tuttiavanzati,min8378incrementi;2cattureADC1000campioni. Metadati dopotuttiiservizi:20095Bordinari,7788BRTCseparati,162748BPSRAM;2erroriPower/2retryrecuperati,nessuninterventoSafety,nocanaliRMTtrattenuti. Resetnormaledopometadati395→396. Dettagli e limiti nel checkpoint. Nessuna deduzione della CPU finale senza observer dal profilo strumentato, nessuna adozione automatica o tag.
