# Timer: preparazione utile in due fasi — 27 dicembre2026

Prototipi di banco, nessuna adozione. Extra rispetto a1ms, non durata totale. Stessa scheda, due radio pronte, timer e programma di calcolo;60s per variante. Nessuna provaGPIO o garanzia worstcase.

| Variante | Campioni | Media extraµs | Maxµs | Oltre10 | Progresso storico |
|---|---:|---:|---:|---:|---:|
| C3 doppia IRQ,quantum16 |33965|6,825438|28|244|2021559|
| C4 quantum128 |33638|6,808193|33|236|2185784|
| C5 loop canonico separato inFlash |34310|7,356631|81|1698|2086434|
| C6 loop separato inIRAM |33639|6,766402|37|240|2258248|

Zero anticipi/crash/oltre100 nelle finestre sopra. I conteggi storici includono tempo di trasferimento successivo al minuto: indice osservato, nonCPU% e non misura esatta di throughput. Non vanno mescolati con la nuova misura seguente.

## Confronto con conteggio congelato dalla MCU

Nuovo identico pacchetto fd32c056 per entrambe le immagini: il programma temporizzato copia il conteggio del peer al termine della campagna e registra il tempoMCU. Nessun campo protocollo né allocazione firmware nuovi. Cambia la classe di operando del contatore rispetto al vecchio fixture: serve nuovo riferimento.

| Immagine | Campioni | Mediaµs | Maxµs | Oltre10 | Iterazioni/s |
|---|---:|---:|---:|---:|---:|
| Riferimento63a |35762|8,193110|91|2801|35070,048599|
| C6 |33623|6,762722|64|203|32099,852876|

C6 conserva91,53% del calcolo, sotto il criterio95%: non adottato. Zero anticipi/crash; soglie e capacità invariate. Massimi di un minuto non sono limiti garantiti; il riferimento ha anche un precedente massimo104. Il target picchi sotto10 resta aperto.

## Meccanismo e risorse

Solo se esiste lavoro puroREADY, anticipo192 invece64; primo allarme apre esecuzione utile e secondo a−20 chiude la finestra. Controllo hardware a ogni istruzione, nessuna VM inISR. Riserva extra128µs per finestra almeno1ms, limite200; fallback originale64. Debug e istruzioni non ammesse usano il percorso ordinario. D10,clock,watchdog,ISA,servizi e capacità conservati.

C3/C4/C5/C6:16B statici aggiuntivi rispetto63a; IRAM selezionata rispettivamente8104/8104/7792/8120 su8192B. C6 finanzia il loopIRAM spostando solo il corpo di nuovo armamento inFlash, mantenendo deduplicazione inIRAM; corpo canonico condiviso. Massimo incremento conservativo della catena stack128B, allocazioni invariate. Non dichiarare qualifica di attese brevi o durante flash senza prove dedicate.

Rischi aperti: completamenti concorrenti/topic prima dei timeout, Stop/debug/epoch durante finestra,8PT/100µs e servizi sotto carico. Lo screening puro non chiude questi contratti.

## Ripristino e continuazione

DopoC6 ripristinato il binario63a96de5, SDKconfermato, guard10sPASS, boot689/crash0, programma vuoto/16FREE/radioOFF. NessunJTAG dopo il normale ripristino. C7 confronta solo quantum128→1024 mantenendo il gate per istruzione: piano separato, non ancora risultato. Tutti i flag nuoviOFF nelle preset normali. Bootloader/QE intatti.

Evidenze: directory [two-stage-preview](evidence/2026-12-27-two-stage-preview/). Nessun main/tag/release; gli altri collaudi non sono automaticamente attestati per i prototipi.

## Esito C7 e ritiro dei prototipi

C7 compilato,8120/8192B selezionati,nessun aumento statico rispettoC6. OTA confermatoSDK,boot690. Il comandoStart del fixture non ha risposto entro12s; Stop ha rifiutato conPRG_STATE_NOT_ALLOWED0x0906. Nessun campione temporale valido. Ispezione successiva: PACKAGE_TRIAL,nessunPT inrunning,16righeFREE,radioOFF,crash0 e archivio invariato. Non è dimostrato che quantum1024 sia la causa; non reiterareStart senza diagnosi.

Un solo reset normale mirato al seriale1C:29:04:C2:15:24 ha ripristinatoStandby/vuoto,boot691; nessuna scrittura o chiamata firmware dal debugger. Una nuova OTA del riferimento63a è obbligatoria prima di altre misure perché il debugger può disabilitare watchdogSDK. Il relativo esito finale sarà registrato dopo il guard.

Sorgenti sperimentali C3–C7 rimossi dal normale albero di lavoro e conservati in cinque patch separate,ciascuna applicabile al checkpoint5dafc52 (`git apply --check` verificato sull’indice), con manifest e hash delle build. Nessuna variante promossa. Prossimo intervento: chiarire l’avvio incompleto prima di riutilizzare la preview; alternativa diClaude085: ammissione dei servizi prima dei passi non interrompibili,con percorso VM ordinario. Nessuna modifica bootloader/QE.

Il primo tentativo di ripristino si è fermato prima dell’upload: il fixture fallito aveva lasciato il solo livello log7 suWARN inveceINFO,perché il rifiutoStop interrompeva il suo cleanup. Ripristinati esplicitamente i32livelli originali dopo verificaStandby/vuoto/righeFREE; nuovo tentativo separato,senza sovrascrivere l’evidenza del fallimento. Nessuna soglia di protezione modificata.

**Ripristino finale verificato:** secondo tentativo OTA63a96de5 completato,confermaSDK osservata;guard10sPASS,boot692/crash0,archivio invariato,Standby/programma vuoto/16FREE/radioOFF/livelliINFO originali. NessunJTAG dopo questa OTA. C3–C7 non restano nel sorgente normale. Il controllo stile finale548fileC/header/frammenti e69Python èPASS.

## Chiarimento successivoCLAUDE086 — D10

La lettura puntuale di `interpreter_run_fragment` e della definizione D10 mostra che il limite reale è1000,non1024. Il quantum1024 diC7 viene rifiutato conSYS_INVALID_VALUE: questo spiega il probabile arresto della transizioneStart,coerente conTRIAL/busy e righeisolate; manca il logERROR della precisa transizione dopo il reset,quindi resta attribuzione da codice e sintomi,non traccia fisica recuperata. C7 non deve essere ripetuto e D10 non viene allargato. I precedenti testi che chiamano1024 «entroD10» erano errati. Nessun errore simile riguarda i quantum16/128. Non considerare il ritardoStart un motivo per modificare l’interprete o allargare i limiti.
