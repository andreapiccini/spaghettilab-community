> **Screening completato:** [119catture/60s, timer e trasferimentiTCP/GATT positivi](../../tools/INTERNAL_I2C_PRIORITY_2026-12-24.md). Miglioramento parziale:11timeout recuperati, nessuntrip nel minuto, non eliminati tutti gli errori. Ora di qualifica avviata, nessunPASS anticipato.

> **APPROVATO daAndrea:** «Sì approvo, procedi con la priorità I2C da4 a6 senza cambiare le soglie. Prima prova breve e se migliora senza penalizzare gli altri servizi ripeti la qualifica di un’ora». Implementazione sperimentale in corso, nessun beneficio ancora attestato. Il testo proposto sotto resta cronologia.

# DEC-INTERNAL-I2C-PRIORITY — prova mirata del dispatch delle letture

Stato: **PROPOSTO, NON IMPLEMENTATO; conferma richiesta daAGENTS.md per priorità/task**. Collegato aPower/Safety, HAL-05 e qualificaT24. Richiestautente: risolverePWR_READING_FAILED senza allargare soglie, poi un'ora di qualifica.

## Evidenza fisica

Immagine4b09:76failure/75retry, ultima failure8759470734us, Safety_trip8759472ms. Diagnostica privata+16B nell'immagine568cf4f08e0b86a371bf10f624f1ef33b4d2548e732542bd96c63c7af9dfff05, boot448: riproduzione intensaUSB/VM10-20ms/ADC1k-digitale15k con entrambe radioREADY,67catture/33,492s prima deltrip. Metadati dopoStop:14failure/13retry, faseVOLTAGE, **HAL_TIMEOUT0x0f04**, coppia **3373us**, età della lettura precedente **141254us**, **1failure precedente**. Ultima failure68800388us, Safety_trip68801ms. Cores ripresi, nessun debugger nel benchmark. Power tornaOK, riga restaLOCKED fino al normaleSAF-04.

È documentato il superamento del limite3ms e la seconda failure, non un esaurimentoRAM o una soglia di corrente superata. Il bus può aver restituito un timeout SDK o il wrapper può aver rifiutato la coppia oltre3ms; il codiceSDK originale non è conservato. Non è ancora dimostrata l'esatta ripartizione tra tempo fisicoI2C, interrupt e attesaCPU. WorkerI2C interno è oggi priorità4, sottoSafety5 e taskradioSDK. Le due chiamateSDK sincrone e i risvegli intermedi sono inclusi nella finestra. Ipotesi da verificare: dispatch ritardato delworker, non soglia troppo stretta.

## Esperimento richiesto

Una variante alla volta, parametroCMake sperimentaledefaultOFF, solo worker **BUS_I2C_INTERNAL**, core0: prima **priorità4→6**, invariati altri bus e tutti gli altri task. Se non migliora, ripristino4; eventuale confronto24 richiede revisione concreta ulteriore, non è incluso nella presente proposta. Non scrivere registri direttamente e non sostituire il driverSDK. Se necessario, sola diagnostica privata di quale chiamata ha fallito e delle durate, massimo16Bstatici aggiuntivi, nessun messaggio/hook condiviso o funzioneISR nuova.

Non si cambiano periodo100ms, primo retry20ms, limite coppia3000us, freschezza150ms, duefailure, errori/refusal, watchdog, clock240MHz, stack4096B, coda4, pin/clockI2C, refresh dopoVPORT e verifica10ms. Nessuna lettura tardiva resa artificiosamente fresca. Priorità più alta durante il lavoroCPU delbus non implica busywait: le chiamateSDK rimangono bloccanti per il solo worker, lasciando eseguire gli altri task mentre l'hardware opera. Altri bus restano4.

Costo della variante: **0nuovi task/code,0Bstacktask e0Bstatici**, più eventuali16Bdi metadati sopra. Il cambiamento è nel parametro di creazione delworker (`platform/esp32s3/hal_bus_esp32s3.c`) e opzioneCMake. API/ISA/Flow, pacchetti e capacità invariati; nessuna migrazione persistente.

## Confronto e rischi

Stesso carico fisico intenso, almeno60s, stessi pacchetti e radio, conteggio failure/retry e timestamp reali; leggere metadati solo dopoStop. Non proclamare causa risolta da un soloPASS. Sorvegliare latenzaSafety e servizi/radio: ilworker superaSafety5 soltanto nel proprio lavoroCPU e si sospende nell'attesaI2C. Non togliere heartbeat/watchdog o altri servizi. Misurare regressioni pertinenti e timer; rollback4 se beneficio non verificato oservizi peggiorati. Soltanto dopo beneficio confermato ripetere l'ora originaria (catture ogni5s) e verificareStop/Delete,16righe isolate, radioOFF, boot/crash/archivio e margineRAM.

Alternativa più ampia: accodare le due transazioni e concatenarle con il driverSDK/IRQ. Cambia ownership/completamenti e RAMdelbus, quindi non implementata né implicitamente approvata. Il sequencerdefined_operations delS3 ammette8comandi, insufficienti per dueletture complete con normale indirizzamento/ACK: non sopprimereACK/STOP richiesti o simulare dati per aggirarlo. OpzioneIRAMsafe deldriverI2C separata, non attivata in questa proposta.

## Limite dei testhost rilevato

La diagnostica nuova passa13testPower conboundedretryOFF. ConPAIR_JOB+BOUNDED_RETRYON:18test,4falliscono anche ricompilando e collegando **Poweroriginaleefe5f86** contro lo stesso testbinario. I casi iniettano ritardo di consegna come se fosse durata fisica della precedente coppia separata, mentrePAIR_JOB conserva tempi fisici. Conservare il baselinefallito; non dichiarare tutti i gruppiONsuperati o modificare soglie per soddisfarli. Aggiornamento pertinente dell'iniezione da fare nel consolidamento; la prova fisica rimane la decisione sul dispatch.
