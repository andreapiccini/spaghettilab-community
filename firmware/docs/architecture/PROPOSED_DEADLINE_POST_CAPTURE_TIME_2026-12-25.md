# DEC-DEADLINE-POST-CAPTURE-TIME-20261225 — abbinare i due orologi

Autorizzazione utente: diagnosticare/correggere gli extra oltre100us,60s fisici,
nessuna soglia/funzione peggiorata. Riferimento1bb4, nessuna adozione Registry-first.

## Dati e ipotesi

LIGHT R2:32754campioni,1891oltre100, contatori identici al bytecode e nessun dato
non attribuito/cancellato/anticipato/saturato. Il tempo READY→resume è circa6us,
resume→time_now circa2us nei gruppi principali. Restano tratti prima diREADY,
prevalentemente ProgramManager/Meter; non attribuirli tutti a una sola funzione.
IRQ lag medio nei gruppi principali è -9/-14us rispetto al target, benché la lead
richiesta sia32us. La differenza può includere conversione fra contatori e
consegnaIRQ: il normale A/B distinguerà il beneficio reale della correzione.

La routine legge esp_timer PRIMA di gptimer_get_raw_count e usa quel timestamp
per convertire il contatore letto successivamente. Il tempo trascorso nella
lettura SDK può quindi spostare l'allarme in avanti. Una seconda lettura di
esp_timer è GIA' presente per verificare che l'allarme non sia passato.

## Esperimento

Usare quella seconda lettura già presente come riferimento della conversione.
Non aggiungere clock-read, non cambiare32us di lead, frequenza1MHz, prioritàIRQ,
Task/core, budget, stack o buffer. Il contatore può essere catturato leggermente
prima del timestamp: l'IRQ può risultare anticipato, ma NON il programma.
Restano tutti i controlli originali: pending immediato per alarm già trascorso,
ack/settle bounded32us e wake_waits che non riprende mai un'attesa futura. Se l'IRQ
è troppo presto per settle, il percorso originale riaggiorna l'allarme; non
estendere finestre o consentire resume anticipati per promuovere la prova.

Flag defaultOFF, richiede R2,clock-bracket e lead32. Correzione SOLO ESP32-S3,
SIM non dimostra l'abbinamento hardware. Zero RAM/heap/PSRAM/task/queue aggiunti;
deltaIRAM entro64B e budget complessivo8192B invariato, da verificare prima del
flash. Nessuna ISA/protocollo/formato persistente/chiave/eFuse modificata.

## Verifica

Normale con TUTTE le sondeOFF, Registry-first e nuovi checkpointOFF per isolare
questa correzione. SDK invariato; normale OTA/confermaSDK dopo JTAG, stessa
fixture/radioREADY e60s MCU. Contare media/max/sforamenti/anticipi e peer. Nessun
anticipo accettato. Conservare solo un beneficio concreto e verificato; dopo
beneficio provare timer/VM/lifecycle/debug e radio+ADC/digitale pertinenti. Nessuna
nuova ora/CI/qualifica generale o garanzia hard-real-time implicita. Se fallisce,
archiviare patch e ripristinare1bb4. CAN resta in pausa.

## Esito selezionato

Correzione mantenuta nella presetv1-candidate dopo due finestre normali e un
consolidamento ripulito. Immagine28669d0e:35107attese,media27,565µs,max299µs,
753oltre100µs,0anticipi/oltre500µs/crash. VM/debug/sessione e3ADC+3digitali
con due radioREADY PASS. RAMstatica/IRAM0B aggiunte, SDKconfig identico,
budgetR2conservativo6659Bentro8192B. Criterio tutte≤100µs ancora aperto.
Dettagli e limiti: tools/TIMER_CLOCK_CAUSE_2026-12-25.md.
